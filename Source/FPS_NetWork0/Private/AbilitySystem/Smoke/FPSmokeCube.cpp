#include "AbilitySystem/Smoke/FPSmokeCube.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameplayEffectTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#pragma region InternalHelpers

namespace
{
	/** 触发弹跳接触反馈的最小法向碰撞速度阈值（单位：cm/s），防止贴地微滑抖动高频刷音。 */
	constexpr float MinBounceFeedbackSpeed = 120.f;
}

#pragma endregion InternalHelpers

#pragma region Lifecycle

AFPSmokeCube::AFPSmokeCube()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	bReplicates = true;
	SetReplicateMovement(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		CubeMesh = CubeMeshFinder.Object;
	}

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SmokeMesh"));
	SetRootComponent(MeshComponent);
	MeshComponent->SetStaticMesh(CubeMesh);
	if (IsValid(SmokeMaterial))
	{
		MeshComponent->SetMaterial(0, SmokeMaterial);
	}

	// 仅阻挡静态场景以执行真实弹跳，忽略 Pawn 与自定义 Weapon 通道以免卡人或挡子弹
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MeshComponent->SetCollisionObjectType(ECC_WorldDynamic);
	MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	MeshComponent->SetGenerateOverlapEvents(false);
	MeshComponent->SetCastShadow(false);
	MeshComponent->SetRelativeScale3D(FVector(FlyingScale));

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->SetUpdatedComponent(MeshComponent);
	ProjectileMovement->InitialSpeed = 0.f;
	ProjectileMovement->MaxSpeed = 0.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = true;
	ProjectileMovement->Bounciness = 0.32f;
	ProjectileMovement->Friction = 0.48f;
	ProjectileMovement->BounceVelocityStopSimulatingThreshold = 90.f;
	ProjectileMovement->ProjectileGravityScale = 1.f;

	TrailVfxComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrailVfx"));
	TrailVfxComponent->SetupAttachment(MeshComponent);
	TrailVfxComponent->bAutoActivate = false;

	SmokeCloudVfxComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SmokeCloudVfx"));
	SmokeCloudVfxComponent->SetupAttachment(MeshComponent);
	SmokeCloudVfxComponent->bAutoActivate = false;

	SmokeVolumeSphere = CreateDefaultSubobject<USphereComponent>(TEXT("SmokeVolumeSphere"));
	SmokeVolumeSphere->SetupAttachment(MeshComponent);
	SmokeVolumeSphere->SetSphereRadius(SmokeRadius);
	SmokeVolumeSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SmokeVolumeSphere->SetCollisionObjectType(ECC_WorldDynamic);
	SmokeVolumeSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	SmokeVolumeSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	SmokeVolumeSphere->SetGenerateOverlapEvents(false);

	InsideSmokePostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("InsideSmokePostProcess"));
	InsideSmokePostProcess->SetupAttachment(SmokeVolumeSphere);
	InsideSmokePostProcess->bUnbound = false;
	InsideSmokePostProcess->BlendRadius = 80.f;
	InsideSmokePostProcess->Priority = 10.f;
	InsideSmokePostProcess->BlendWeight = 0.f;
	InsideSmokePostProcess->bEnabled = false;

	SmokeLoopAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("SmokeLoopAudio"));
	SmokeLoopAudioComponent->SetupAttachment(MeshComponent);
	SmokeLoopAudioComponent->bAutoActivate = false;

	SmokeVolumeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SmokeVolumeMesh"));
	SmokeVolumeMesh->SetupAttachment(MeshComponent);
	SmokeVolumeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SmokeVolumeMesh->SetGenerateOverlapEvents(false);
	SmokeVolumeMesh->SetCastShadow(false);
	SmokeVolumeMesh->SetHiddenInGame(true);
	SmokeVolumeMesh->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMeshFinder.Succeeded())
	{
		SmokeVolumeMesh->SetStaticMesh(SphereMeshFinder.Object);
	}
}

void AFPSmokeCube::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFPSmokeCube, bDeployed);
}

void AFPSmokeCube::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(MeshComponent))
	{
		if (IsValid(CubeMesh) && MeshComponent->GetStaticMesh() != CubeMesh)
		{
			MeshComponent->SetStaticMesh(CubeMesh);
		}
		if (IsValid(SmokeMaterial))
		{
			MeshComponent->SetMaterial(0, SmokeMaterial);
		}
		MeshComponent->SetRelativeScale3D(FVector(FlyingScale));
	}

	if (GetNetMode() != NM_DedicatedServer && IsValid(TrailVfxComponent) && IsValid(TrailVfxSystem) && !bDeployed)
	{
		TrailVfxComponent->SetAsset(TrailVfxSystem);
		TrailVfxComponent->Activate(true);
	}

	if (HasAuthority())
	{
		// 投掷途中给一个宽裕的飞行上限，正式展开后会把生命周期重置为 LifeSeconds
		SetLifeSpan(LifeSeconds + MaxFuseSeconds + 2.0f);
		ProjectileMovement->OnProjectileStop.AddDynamic(this, &AFPSmokeCube::OnProjectileStopped);
		ProjectileMovement->OnProjectileBounce.AddDynamic(this, &AFPSmokeCube::OnProjectileBounced);
	}
	else
	{
		// 客户端禁止本地弹道积分，完全跟随服务端移动复制以避免落点分叉
		ProjectileMovement->StopMovementImmediately();
		ProjectileMovement->SetComponentTickEnabled(false);
	}
}

void AFPSmokeCube::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bDeployed || GetNetMode() == NM_DedicatedServer)
	{
		SetActorTickEnabled(false);
		return;
	}

	DeployedElapsedSeconds += DeltaTime;

	// 在销毁前 SmokeFadeOutSeconds 进入消散阶段，提前停止粒子发射并淡出循环音效
	const float FadeOutStartSeconds = FMath::Max(0.1f, LifeSeconds - SmokeFadeOutSeconds);
	if (!bFadeOutTriggered && DeployedElapsedSeconds >= FadeOutStartSeconds)
	{
		bFadeOutTriggered = true;
		if (IsValid(SmokeCloudVfxComponent))
		{
			SmokeCloudVfxComponent->Deactivate();
		}
		if (IsValid(SmokeLoopAudioComponent) && SmokeLoopAudioComponent->IsPlaying())
		{
			SmokeLoopAudioComponent->FadeOut(SmokeFadeOutSeconds * 0.8f, 0.f);
		}
	}

	if (IsValid(InsideSmokePostProcess) && InsideSmokePostProcess->bEnabled)
	{
		float TargetWeight = 1.0f;
		if (DeployedElapsedSeconds < DeployFadeInSeconds)
		{
			TargetWeight = FMath::Clamp(DeployedElapsedSeconds / FMath::Max(0.05f, DeployFadeInSeconds), 0.f, 1.f);
		}
		else if (DeployedElapsedSeconds >= FadeOutStartSeconds)
		{
			const float FadeProgress = (DeployedElapsedSeconds - FadeOutStartSeconds) / FMath::Max(0.1f, SmokeFadeOutSeconds);
			TargetWeight = FMath::Clamp(1.0f - FadeProgress, 0.f, 1.f);
		}

		InsideSmokePostProcess->BlendWeight = TargetWeight;
	}

	if (IsValid(SmokeVolumeMID))
	{
		float VolumeAlpha = 1.0f;
		if (DeployedElapsedSeconds < DeployFadeInSeconds)
		{
			VolumeAlpha = FMath::Clamp(DeployedElapsedSeconds / FMath::Max(0.05f, DeployFadeInSeconds), 0.f, 1.f);
		}
		else if (DeployedElapsedSeconds >= FadeOutStartSeconds)
		{
			const float FadeProgress = (DeployedElapsedSeconds - FadeOutStartSeconds) / FMath::Max(0.1f, SmokeFadeOutSeconds);
			VolumeAlpha = FMath::Clamp(1.0f - FadeProgress, 0.f, 1.f);
		}
		SmokeVolumeMID->SetScalarParameterValue(TEXT("DeployAlpha"), VolumeAlpha);
	}
}

#pragma endregion Lifecycle

#pragma region PublicInterface

void AFPSmokeCube::Launch(const FVector& InitialVelocity)
{
	if (!HasAuthority() || !IsValid(ProjectileMovement))
	{
		return;
	}

	ProjectileMovement->Velocity = InitialVelocity;
	ProjectileMovement->UpdateComponentVelocity();

	// 启动最大引信兜底定时器，确保弹体在陡坡持续反弹时也能准时爆烟
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			MaxFuseTimerHandle,
			this,
			&AFPSmokeCube::DeploySmoke,
			MaxFuseSeconds,
			false);
	}
}

#pragma endregion PublicInterface

#pragma region CoreLogic

void AFPSmokeCube::DeploySmoke()
{
	if (!HasAuthority() || bDeployed)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MaxFuseTimerHandle);
	}

	if (IsValid(ProjectileMovement))
	{
		ProjectileMovement->StopMovementImmediately();
		ProjectileMovement->SetComponentTickEnabled(false);
	}

	bDeployed = true;
	SetLifeSpan(LifeSeconds);
	ApplyDeployedVisuals();
	ExecuteLandingCue();
}

void AFPSmokeCube::OnProjectileStopped(const FHitResult& ImpactResult)
{
	DeploySmoke();
}

void AFPSmokeCube::OnProjectileBounced(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	const float ImpactSpeed = ImpactVelocity.Size();
	if (ImpactSpeed < MinBounceFeedbackSpeed)
	{
		return;
	}

	NetMulticast_PlayBounceFeedback(ImpactResult.ImpactPoint, ImpactSpeed);
}

void AFPSmokeCube::ApplyDeployedVisuals()
{
	if (IsValid(TrailVfxComponent))
	{
		TrailVfxComponent->DeactivateImmediate();
	}

	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	DeployedElapsedSeconds = 0.f;
	bFadeOutTriggered = false;

	// 展开后固定向上对齐朝向，确保烟雾云喷射口与半径朝世界正向展开
	SetActorRotation(FRotator::ZeroRotator);

	if (IsValid(SmokeVolumeSphere))
	{
		SmokeVolumeSphere->SetSphereRadius(SmokeRadius);
		SmokeVolumeSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		SmokeVolumeSphere->SetGenerateOverlapEvents(true);
	}

	if (IsValid(SmokeCloudVfxComponent) && IsValid(SmokeCloudVfxSystem))
	{
		SmokeCloudVfxComponent->SetAsset(SmokeCloudVfxSystem);
		SmokeCloudVfxComponent->Activate(true);
	}

	if (IsValid(SmokeVolumeMesh) && IsValid(SmokeVolumeMaterial))
	{
		// BasicShapes/Sphere 半径为 50cm，按 SmokeRadius / 50 放大并略微上抬以形成饱满的落地烟云
		const float SphereScale = FMath::Max(1.0f, SmokeRadius / 50.f);
		SmokeVolumeMesh->SetRelativeLocation(FVector(0.f, 0.f, SmokeRadius * 0.35f));
		SmokeVolumeMesh->SetRelativeScale3D(FVector(SphereScale));
		SmokeVolumeMID = SmokeVolumeMesh->CreateDynamicMaterialInstance(0, SmokeVolumeMaterial);
		if (IsValid(SmokeVolumeMID))
		{
			SmokeVolumeMID->SetScalarParameterValue(TEXT("Radius"), SmokeRadius);
			SmokeVolumeMID->SetScalarParameterValue(TEXT("DeployAlpha"), 0.0f);
		}
		SmokeVolumeMesh->SetHiddenInGame(false);
		SmokeVolumeMesh->SetVisibility(true);
	}

	if (IsValid(InsideSmokePostProcess) && IsValid(InsideSmokePostProcessMaterial))
	{
		InsideSmokePostProcess->Settings.WeightedBlendables.Array.Reset();
		InsideSmokePostProcess->Settings.AddBlendable(InsideSmokePostProcessMaterial, 1.0f);
		InsideSmokePostProcess->BlendWeight = 0.f;
		InsideSmokePostProcess->bEnabled = true;
	}

	if (IsValid(DeploySound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeploySound, GetActorLocation());
	}

	if (IsValid(SmokeLoopAudioComponent) && IsValid(SmokeLoopSound))
	{
		SmokeLoopAudioComponent->SetSound(SmokeLoopSound);
		SmokeLoopAudioComponent->FadeIn(0.35f, 1.0f);
	}

	SetActorTickEnabled(true);
	OnSmokeDeployed();
}

void AFPSmokeCube::OnRep_Deployed()
{
	if (bDeployed)
	{
		ApplyDeployedVisuals();
	}
}

void AFPSmokeCube::ExecuteLandingCue()
{
	if (!LandingCueTag.IsValid())
	{
		return;
	}

	// 借用投掷者 PlayerState 上的 ASC 发送 Cue，保证全图网络相关性内的客户端都能收到爆发表现
	AActor* InstigatorActor = Cast<AActor>(GetInstigator());
	UAbilitySystemComponent* InstigatorASC =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InstigatorActor);
	if (!IsValid(InstigatorASC))
	{
		return;
	}

	FGameplayCueParameters CueParameters;
	CueParameters.Location = GetActorLocation();
	CueParameters.Normal = FVector::UpVector;
	CueParameters.Instigator = InstigatorActor;
	CueParameters.EffectCauser = this;
	InstigatorASC->ExecuteGameplayCue(LandingCueTag, CueParameters);
}

#pragma endregion CoreLogic

#pragma region Presentation

void AFPSmokeCube::NetMulticast_PlayBounceFeedback_Implementation(FVector_NetQuantize ImpactLocation, float ImpactSpeed)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (IsValid(BounceSound))
	{
		// 按碰撞速度轻微调制音量与音高，让连续二次弹跳听感更自然
		const float VolumeMultiplier = FMath::GetMappedRangeValueClamped(
			FVector2D(MinBounceFeedbackSpeed, 1000.f),
			FVector2D(0.35f, 1.0f),
			ImpactSpeed);
		const float PitchMultiplier = FMath::FRandRange(0.94f, 1.06f);
		UGameplayStatics::PlaySoundAtLocation(
			this,
			BounceSound,
			ImpactLocation,
			VolumeMultiplier,
			PitchMultiplier);
	}

	OnSmokeBounced(ImpactLocation, ImpactSpeed);
}

#pragma endregion Presentation
