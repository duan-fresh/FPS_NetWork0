#include "AbilitySystem/EMP/FPSEMPGrenade.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/Effects/FPSShieldSurgeEffects.h"
#include "Character/FPSCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Game/FPSGameMode.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameplayEffectTypes.h"
#include "Interfaces/PlayerInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Tags/ShooterGameplayTags.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#pragma region InternalHelpers

namespace
{
	/** 触发弹跳接触音效的最小法向碰撞速度阈值（单位：cm/s）。 */
	constexpr float MinEMPBounceSpeed = 120.f;
}

#pragma endregion InternalHelpers

#pragma region Lifecycle

AFPSEMPGrenade::AFPSEMPGrenade()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	bReplicates = true;
	SetReplicateMovement(true);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrenadeMesh"));
	SetRootComponent(MeshComponent);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MeshComponent->SetCollisionObjectType(ECC_WorldDynamic);
	MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	MeshComponent->SetGenerateOverlapEvents(false);
	MeshComponent->SetCastShadow(true);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->SetUpdatedComponent(MeshComponent);
	ProjectileMovement->InitialSpeed = 0.f;
	ProjectileMovement->MaxSpeed = 0.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = true;
	ProjectileMovement->Bounciness = 0.36f;
	ProjectileMovement->Friction = 0.45f;
	ProjectileMovement->BounceVelocityStopSimulatingThreshold = 95.f;

	ShockwaveMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShockwaveMesh"));
	ShockwaveMesh->SetupAttachment(MeshComponent);
	ShockwaveMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShockwaveMesh->SetGenerateOverlapEvents(false);
	ShockwaveMesh->SetCastShadow(false);
	ShockwaveMesh->SetHiddenInGame(true);
	ShockwaveMesh->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		ShockwaveMesh->SetStaticMesh(SphereFinder.Object);
	}

	ExplodeCueTag = FPSTags::TAG_GameplayCue_EMP_Explode.GetTag();
}

void AFPSEMPGrenade::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFPSEMPGrenade, bDetonated);
}

void AFPSEMPGrenade::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(MeshComponent) && IsValid(GrenadeMesh))
	{
		MeshComponent->SetStaticMesh(GrenadeMesh);
	}

	if (HasAuthority())
	{
		SetLifeSpan(MaxFuseSeconds + ShockwaveDuration + 2.0f);
		ProjectileMovement->OnProjectileStop.AddDynamic(this, &AFPSEMPGrenade::OnProjectileStopped);
		ProjectileMovement->OnProjectileBounce.AddDynamic(this, &AFPSEMPGrenade::OnProjectileBounced);
	}
	else
	{
		ProjectileMovement->StopMovementImmediately();
		ProjectileMovement->SetComponentTickEnabled(false);
	}
}

void AFPSEMPGrenade::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bDetonated || GetNetMode() == NM_DedicatedServer)
	{
		SetActorTickEnabled(false);
		return;
	}

	DetonateElapsedSeconds += DeltaTime;
	const float Progress = FMath::Clamp(DetonateElapsedSeconds / FMath::Max(0.05f, ShockwaveDuration), 0.f, 1.f);

	// 球体原始半径 50cm，按 ExplosionRadius / 50 放大形成冲击波外壳
	const float MaxScale = ExplosionRadius / 50.f;
	const float CurScale = FMath::Lerp(0.35f, MaxScale, FMath::InterpEaseOut(0.f, 1.f, Progress, 2.2f));
	if (IsValid(ShockwaveMesh))
	{
		ShockwaveMesh->SetRelativeScale3D(FVector(CurScale));
	}

	if (IsValid(ShockwaveMID))
	{
		ShockwaveMID->SetScalarParameterValue(TEXT("ShockAlpha"), 1.0f - Progress);
	}

	if (Progress >= 1.0f)
	{
		if (IsValid(ShockwaveMesh))
		{
			ShockwaveMesh->SetVisibility(false);
		}
		SetActorTickEnabled(false);
	}
}

#pragma endregion Lifecycle

#pragma region PublicInterface

void AFPSEMPGrenade::Launch(const FVector& InitialVelocity)
{
	if (!HasAuthority() || !IsValid(ProjectileMovement))
	{
		return;
	}

	ProjectileMovement->Velocity = InitialVelocity;
	ProjectileMovement->UpdateComponentVelocity();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(MaxFuseHandle, this, &AFPSEMPGrenade::DetonateEMP, MaxFuseSeconds, false);
	}
}

#pragma endregion PublicInterface

#pragma region CoreLogic

void AFPSEMPGrenade::OnProjectileStopped(const FHitResult& ImpactResult)
{
	if (!HasAuthority() || bDetonated)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (!World->GetTimerManager().IsTimerActive(PostStopFuseHandle))
		{
			World->GetTimerManager().SetTimer(
				PostStopFuseHandle,
				this,
				&AFPSEMPGrenade::DetonateEMP,
				PostStopDelaySeconds,
				false);
		}
	}
}

void AFPSEMPGrenade::OnProjectileBounced(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	const float Speed = ImpactVelocity.Size();
	if (Speed >= MinEMPBounceSpeed)
	{
		NetMulticast_PlayBounceFeedback(ImpactResult.ImpactPoint, Speed);
	}
}

void AFPSEMPGrenade::DetonateEMP()
{
	if (!HasAuthority() || bDetonated)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PostStopFuseHandle);
		World->GetTimerManager().ClearTimer(MaxFuseHandle);
	}

	if (IsValid(ProjectileMovement))
	{
		ProjectileMovement->StopMovementImmediately();
		ProjectileMovement->SetComponentTickEnabled(false);
	}

	bDetonated = true;
	SetLifeSpan(ShockwaveDuration + 0.6f);

	UWorld* World = GetWorld();
	AFPSGameMode* FPSGameMode = World ? World->GetAuthGameMode<AFPSGameMode>() : nullptr;
	const bool bMatchOver = IsValid(FPSGameMode) && FPSGameMode->HasMatchEnded();

	if (World && !bMatchOver)
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(this);
		FCollisionObjectQueryParams ObjParams(ECC_Pawn);

		World->OverlapMultiByObjectType(
			Overlaps,
			GetActorLocation(),
			FQuat::Identity,
			ObjParams,
			FCollisionShape::MakeSphere(ExplosionRadius),
			QueryParams);

		TSet<AActor*> ProcessedActors;
		AActor* InstigatorActor = GetInstigator();

		for (const FOverlapResult& Result : Overlaps)
		{
			AFPSCharacter* TargetChar = Cast<AFPSCharacter>(Result.GetActor());
			if (!IsValid(TargetChar) || TargetChar == InstigatorActor || ProcessedActors.Contains(TargetChar))
			{
				continue;
			}
			ProcessedActors.Add(TargetChar);

			UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent();
			if (IsValid(TargetASC) && TargetASC->HasMatchingGameplayTag(FPSTags::TAG_State_Dead.GetTag()))
			{
				continue;
			}

			// 走统一 DoDamage 通道让伤害优先击穿护盾，并附加 2.5s EMP 减速状态
			if (TargetChar->Implements<UPlayerInterface>())
			{
				IPlayerInterface::Execute_DoDamage(TargetChar, EMPDamage, InstigatorActor);
			}

			if (IsValid(TargetASC))
			{
				FGameplayEffectContextHandle Context = TargetASC->MakeEffectContext();
				Context.AddInstigator(InstigatorActor, this);
				FGameplayEffectSpecHandle SlowSpec =
					TargetASC->MakeOutgoingSpec(UFPSEMPSlowEffect::StaticClass(), 1.f, Context);
				if (SlowSpec.IsValid())
				{
					TargetASC->ApplyGameplayEffectSpecToSelf(*SlowSpec.Data.Get());
				}
			}
		}
	}

	ApplyDetonateVisuals();
	ExecuteExplodeCue();
}

void AFPSEMPGrenade::ApplyDetonateVisuals()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	DetonateElapsedSeconds = 0.f;
	SetActorRotation(FRotator::ZeroRotator);

	if (IsValid(MeshComponent))
	{
		MeshComponent->SetVisibility(false);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (IsValid(ShockwaveMesh))
	{
		if (IsValid(ShockwaveMaterial))
		{
			ShockwaveMID = ShockwaveMesh->CreateDynamicMaterialInstance(0, ShockwaveMaterial);
			if (IsValid(ShockwaveMID))
			{
				ShockwaveMID->SetScalarParameterValue(TEXT("ShockAlpha"), 1.0f);
			}
		}
		ShockwaveMesh->SetRelativeScale3D(FVector(0.35f));
		ShockwaveMesh->SetHiddenInGame(false);
		ShockwaveMesh->SetVisibility(true);
	}

	if (IsValid(DetonateSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DetonateSound, GetActorLocation());
	}

	SetActorTickEnabled(true);
}

void AFPSEMPGrenade::OnRep_Detonated()
{
	if (bDetonated)
	{
		ApplyDetonateVisuals();
	}
}

void AFPSEMPGrenade::ExecuteExplodeCue()
{
	if (!ExplodeCueTag.IsValid())
	{
		return;
	}

	AActor* InstigatorActor = Cast<AActor>(GetInstigator());
	UAbilitySystemComponent* InstigatorASC =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InstigatorActor);
	if (!IsValid(InstigatorASC))
	{
		return;
	}

	FGameplayCueParameters CueParams;
	CueParams.Location = GetActorLocation();
	CueParams.Normal = FVector::UpVector;
	CueParams.Instigator = InstigatorActor;
	CueParams.EffectCauser = this;
	InstigatorASC->ExecuteGameplayCue(ExplodeCueTag, CueParams);
}

#pragma endregion CoreLogic

#pragma region Presentation

void AFPSEMPGrenade::NetMulticast_PlayBounceFeedback_Implementation(FVector_NetQuantize ImpactLocation, float ImpactSpeed)
{
	if (GetNetMode() == NM_DedicatedServer || !IsValid(BounceSound))
	{
		return;
	}

	const float Volume = FMath::GetMappedRangeValueClamped(FVector2D(MinEMPBounceSpeed, 1000.f), FVector2D(0.35f, 1.0f), ImpactSpeed);
	const float Pitch = FMath::FRandRange(0.95f, 1.07f);
	UGameplayStatics::PlaySoundAtLocation(this, BounceSound, ImpactLocation, Volume, Pitch);
}

#pragma endregion Presentation
