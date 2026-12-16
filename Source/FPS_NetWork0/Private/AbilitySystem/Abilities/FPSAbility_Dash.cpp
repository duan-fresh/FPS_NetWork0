#include "AbilitySystem/Abilities/FPSAbility_Dash.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/Effects/FPSAbilityCooldownEffects.h"
#include "Character/FPSCharacter.h"
#include "GameFramework/Controller.h"
#include "Tags/ShooterGameplayTags.h"

#pragma region Lifecycle

UFPSAbility_Dash::UFPSAbility_Dash()
{
	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(FPSTags::TAG_Ability_Dash.GetTag());
	SetAssetTags(AssetTags);

	ActivationBlockedTags.AddTag(FPSTags::TAG_Cooldown_Dash.GetTag());
	ActivationBlockedTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	CooldownGameplayEffectClass = UFPSCooldown_Dash::StaticClass();
}

#pragma endregion Lifecycle

#pragma region CoreLogic

void UFPSAbility_Dash::ActivateAbility(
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

	AFPSCharacter* FPSCharacter = Cast<AFPSCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(FPSCharacter))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 优先沿玩家当前移动输入方向冲刺；静止时回退至控制器水平面朝向
	FVector DashDirection = FPSCharacter->GetLastMovementInputVector();
	DashDirection.Z = 0.f;
	if (!DashDirection.Normalize())
	{
		if (AController* Controller = FPSCharacter->GetController())
		{
			const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
			DashDirection = YawRotation.Vector();
		}
		else
		{
			DashDirection = FPSCharacter->GetActorForwardVector();
			DashDirection.Z = 0.f;
			DashDirection.Normalize();
		}
	}

	FPSCharacter->ExecuteTacticalDash(DashDirection, DashSpeed, DashDuration);

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		FGameplayCueParameters CueParams;
		CueParams.Location = FPSCharacter->GetActorLocation();
		CueParams.Normal = DashDirection;
		CueParams.Instigator = FPSCharacter;
		ASC->ExecuteGameplayCue(FPSTags::TAG_GameplayCue_Dash.GetTag(), CueParams);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

#pragma endregion CoreLogic
