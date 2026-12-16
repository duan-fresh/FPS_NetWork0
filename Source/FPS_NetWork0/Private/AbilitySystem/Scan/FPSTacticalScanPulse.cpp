#include "AbilitySystem/Scan/FPSTacticalScanPulse.h"

#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

#pragma region Lifecycle

AFPSTacticalScanPulse::AFPSTacticalScanPulse()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	PulseSphereMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PulseSphereMesh"));
	SetRootComponent(PulseSphereMesh);
	PulseSphereMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PulseSphereMesh->SetGenerateOverlapEvents(false);
	PulseSphereMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		PulseSphereMesh->SetStaticMesh(SphereFinder.Object);
	}
}

void AFPSTacticalScanPulse::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		SetLifeSpan(ExpandDuration + 0.3f);
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		if (IsValid(PulseSphereMesh) && IsValid(PulseMaterial))
		{
			PulseMID = PulseSphereMesh->CreateDynamicMaterialInstance(0, PulseMaterial);
			if (IsValid(PulseMID))
			{
				PulseMID->SetScalarParameterValue(TEXT("PulseAlpha"), 1.0f);
			}
		}

		if (IsValid(ScanPulseSound))
		{
			UGameplayStatics::PlaySoundAtLocation(this, ScanPulseSound, GetActorLocation());
		}
	}
}

void AFPSTacticalScanPulse::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetNetMode() == NM_DedicatedServer)
	{
		SetActorTickEnabled(false);
		return;
	}

	ElapsedSeconds += DeltaTime;
	const float Progress = FMath::Clamp(ElapsedSeconds / FMath::Max(0.1f, ExpandDuration), 0.f, 1.f);
	const float MaxScale = MaxScanRadius / 50.f;
	const float CurScale = FMath::Lerp(0.8f, MaxScale, FMath::InterpEaseOut(0.f, 1.f, Progress, 1.6f));

	if (IsValid(PulseSphereMesh))
	{
		PulseSphereMesh->SetRelativeScale3D(FVector(CurScale));
	}

	if (IsValid(PulseMID))
	{
		PulseMID->SetScalarParameterValue(TEXT("PulseAlpha"), 1.0f - Progress);
	}

	if (Progress >= 1.0f)
	{
		if (IsValid(PulseSphereMesh))
		{
			PulseSphereMesh->SetVisibility(false);
		}
		SetActorTickEnabled(false);
	}
}

#pragma endregion Lifecycle
