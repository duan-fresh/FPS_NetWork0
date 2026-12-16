#include "AbilitySystem/Abilities/FPSAbility_EMP.h"

#include "AbilitySystem/EMP/FPSEMPGrenade.h"
#include "AbilitySystem/Effects/FPSAbilityCooldownEffects.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Tags/ShooterGameplayTags.h"

#pragma region Lifecycle

UFPSAbility_EMP::UFPSAbility_EMP()
{
	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(FPSTags::TAG_Ability_EMP.GetTag());
	SetAssetTags(AssetTags);

	ActivationBlockedTags.AddTag(FPSTags::TAG_Cooldown_EMP.GetTag());
	ActivationBlockedTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	CooldownGameplayEffectClass = UFPSCooldown_EMP::StaticClass();
}

#pragma endregion Lifecycle

#pragma region CoreLogic

void UFPSAbility_EMP::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!IsValid(AvatarActor) || !IsValid(World) || !IsValid(EMPGrenadeClass))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FVector ViewLocation = AvatarActor->GetActorLocation();
	FRotator ViewRotation = AvatarActor->GetActorRotation();
	if (const APawn* AvatarPawn = Cast<APawn>(AvatarActor))
	{
		if (AController* Controller = AvatarPawn->GetController())
		{
			Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
		}
	}

	ViewRotation.Pitch += ThrowPitchOffset;
	const FVector ThrowDirection = ViewRotation.Vector();
	const FVector SpawnLocation = ViewLocation + ThrowDirection * SpawnForwardOffset;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = AvatarActor;
	SpawnParams.Instigator = Cast<APawn>(AvatarActor);
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AFPSEMPGrenade* Grenade = World->SpawnActor<AFPSEMPGrenade>(EMPGrenadeClass, SpawnLocation, ViewRotation, SpawnParams))
	{
		Grenade->Launch(ThrowDirection * ThrowSpeed);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

#pragma endregion CoreLogic
