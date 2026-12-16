#include "AbilitySystem/Abilities/FPSAbility_TacticalScan.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/Effects/FPSAbilityCooldownEffects.h"
#include "AbilitySystem/Scan/FPSTacticalScanPulse.h"
#include "Character/FPSCharacter.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Player/FPS_Controller.h"
#include "Tags/ShooterGameplayTags.h"

#pragma region Lifecycle

UFPSAbility_TacticalScan::UFPSAbility_TacticalScan()
{
	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(FPSTags::TAG_Ability_TacticalScan.GetTag());
	SetAssetTags(AssetTags);

	ActivationBlockedTags.AddTag(FPSTags::TAG_Cooldown_TacticalScan.GetTag());
	ActivationBlockedTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	CooldownGameplayEffectClass = UFPSCooldown_TacticalScan::StaticClass();
}

#pragma endregion Lifecycle

#pragma region CoreLogic

void UFPSAbility_TacticalScan::ActivateAbility(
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

	AFPSCharacter* Caster = Cast<AFPSCharacter>(GetAvatarActorFromActorInfo());
	UWorld* World = GetWorld();
	if (!IsValid(Caster) || !IsValid(World))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (IsValid(ScanPulseClass))
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = Caster;
		SpawnParams.Instigator = Caster;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		World->SpawnActor<AFPSTacticalScanPulse>(ScanPulseClass, Caster->GetActorLocation(), FRotator::ZeroRotator, SpawnParams);
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Caster);
	FCollisionObjectQueryParams ObjParams(ECC_Pawn);
	World->OverlapMultiByObjectType(
		Overlaps,
		Caster->GetActorLocation(),
		FQuat::Identity,
		ObjParams,
		FCollisionShape::MakeSphere(ScanRadius),
		QueryParams);

	TArray<AFPSCharacter*> ScannedTargets;
	for (const FOverlapResult& Result : Overlaps)
	{
		AFPSCharacter* TargetChar = Cast<AFPSCharacter>(Result.GetActor());
		if (!IsValid(TargetChar) || TargetChar == Caster || ScannedTargets.Contains(TargetChar))
		{
			continue;
		}
		if (UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent())
		{
			if (TargetASC->HasMatchingGameplayTag(FPSTags::TAG_State_Dead.GetTag()))
			{
				continue;
			}
		}
		ScannedTargets.Add(TargetChar);
	}

	// 仅把透视目标下发给施放者本地控制器，避免泄露信息给其他玩家
	if (AFPS_Controller* CasterController = Cast<AFPS_Controller>(Caster->GetController()))
	{
		CasterController->Client_RevealScannedTargets(ScannedTargets, HighlightDuration);
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		FGameplayCueParameters CueParams;
		CueParams.Location = Caster->GetActorLocation();
		CueParams.Instigator = Caster;
		ASC->ExecuteGameplayCue(FPSTags::TAG_GameplayCue_TacticalScan.GetTag(), CueParams);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

#pragma endregion CoreLogic
