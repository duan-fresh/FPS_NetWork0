#include "AbilitySystem/Effects/FPSShieldSurgeEffects.h"

#include "AbilitySystem/FPSAttributeSet.h"
#include "GameplayEffectComponents/TargetTagRequirementsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "Tags/ShooterGameplayTags.h"

#pragma region Lifecycle

UFPSShieldInstantEffect::UFPSShieldInstantEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayModifierInfo ShieldModifier;
	ShieldModifier.Attribute = UFPSAttributeSet::GetShieldAttribute();
	ShieldModifier.ModifierOp = EGameplayModOp::Additive;
	ShieldModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(25.0f));
	Modifiers.Add(ShieldModifier);

	UTargetTagRequirementsGameplayEffectComponent* TagRequirements =
		CreateDefaultSubobject<UTargetTagRequirementsGameplayEffectComponent>(TEXT("InstantShieldTagReq"));
	TagRequirements->ApplicationTagRequirements.IgnoreTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	GEComponents.Add(TagRequirements);
}

UFPSShieldSurgeEffect::UFPSShieldSurgeEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(4.0f));
	Period = FScalableFloat(0.5f);
	bExecutePeriodicEffectOnApplication = false;

	FGameplayModifierInfo TickShieldModifier;
	TickShieldModifier.Attribute = UFPSAttributeSet::GetShieldAttribute();
	TickShieldModifier.ModifierOp = EGameplayModOp::Additive;
	TickShieldModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(5.0f));
	Modifiers.Add(TickShieldModifier);

	UTargetTagsGameplayEffectComponent* TargetTags =
		CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("ShieldSurgeTargetTags"));
	FInheritedTagContainer TagContainer;
	TagContainer.Added.AddTag(FPSTags::TAG_State_ShieldSurging.GetTag());
	TargetTags->SetAndApplyTargetTagChanges(TagContainer);
	GEComponents.Add(TargetTags);

	UTargetTagRequirementsGameplayEffectComponent* TagRequirements =
		CreateDefaultSubobject<UTargetTagRequirementsGameplayEffectComponent>(TEXT("ShieldSurgeTagReq"));
	TagRequirements->ApplicationTagRequirements.IgnoreTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	TagRequirements->OngoingTagRequirements.IgnoreTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	GEComponents.Add(TagRequirements);
}

UFPSEMPSlowEffect::UFPSEMPSlowEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(2.5f));

	UTargetTagsGameplayEffectComponent* TargetTags =
		CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("EMPSlowTargetTags"));
	FInheritedTagContainer TagContainer;
	TagContainer.Added.AddTag(FPSTags::TAG_State_EMP_Slowed.GetTag());
	TargetTags->SetAndApplyTargetTagChanges(TagContainer);
	GEComponents.Add(TargetTags);

	UTargetTagRequirementsGameplayEffectComponent* TagRequirements =
		CreateDefaultSubobject<UTargetTagRequirementsGameplayEffectComponent>(TEXT("EMPSlowTagReq"));
	TagRequirements->ApplicationTagRequirements.IgnoreTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	TagRequirements->OngoingTagRequirements.IgnoreTags.AddTag(FPSTags::TAG_State_Dead.GetTag());
	GEComponents.Add(TagRequirements);
}

#pragma endregion Lifecycle
