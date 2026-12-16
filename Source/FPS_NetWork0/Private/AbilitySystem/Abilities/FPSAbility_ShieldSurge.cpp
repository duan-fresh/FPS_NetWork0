#include "AbilitySystem/Abilities/FPSAbility_ShieldSurge.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/Effects/FPSAbilityCooldownEffects.h"
#include "AbilitySystem/Effects/FPSShieldSurgeEffects.h"
#include "Character/FPSCharacter.h"
#include "Tags/ShooterGameplayTags.h"

#pragma region Lifecycle

UFPSAbility_ShieldSurge::UFPSAbility_ShieldSurge()
{
	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(FPSTags::TAG_Ability_ShieldSurge.GetTag());
	SetAssetTags(AssetTags);

	ActivationBlockedTags.AddTag(FPSTags::TAG_Cooldown_ShieldSurge.GetTag());
	ActivationBlockedTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	CooldownGameplayEffectClass = UFPSCooldown_ShieldSurge::StaticClass();
}

#pragma endregion Lifecycle

#pragma region CoreLogic

void UFPSAbility_ShieldSurge::ActivateAbility(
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

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	AFPSCharacter* FPSCharacter = Cast<AFPSCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(ASC) || !IsValid(FPSCharacter))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 净化步枪燃烧 DoT，建立护盾超充与灼烧间的反制博弈
	FGameplayTagContainer BurnTagQuery;
	BurnTagQuery.AddTag(FPSTags::TAG_Effect_DamageOverTime_Burn.GetTag());
	ASC->RemoveActiveEffectsWithTags(BurnTagQuery);

	FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
	Context.AddInstigator(FPSCharacter, FPSCharacter);

	if (const FGameplayEffectSpecHandle InstantSpec = ASC->MakeOutgoingSpec(UFPSShieldInstantEffect::StaticClass(), 1.f, Context); InstantSpec.IsValid())
	{
		ASC->ApplyGameplayEffectSpecToSelf(*InstantSpec.Data.Get());
	}

	if (const FGameplayEffectSpecHandle SurgeSpec = ASC->MakeOutgoingSpec(UFPSShieldSurgeEffect::StaticClass(), 1.f, Context); SurgeSpec.IsValid())
	{
		ASC->ApplyGameplayEffectSpecToSelf(*SurgeSpec.Data.Get());
	}

	FGameplayCueParameters CueParams;
	CueParams.Location = FPSCharacter->GetActorLocation();
	CueParams.Instigator = FPSCharacter;
	ASC->ExecuteGameplayCue(FPSTags::TAG_GameplayCue_ShieldSurge.GetTag(), CueParams);

	FPSCharacter->NetMulticast_PlayShieldSurgeFeedback();

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

#pragma endregion CoreLogic
