#include "AbilitySystem/Effects/FPSAbilityCooldownEffects.h"

#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "Tags/ShooterGameplayTags.h"

#pragma region Lifecycle

UFPSCooldown_Dash::UFPSCooldown_Dash()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(8.0f));

	UTargetTagsGameplayEffectComponent* TargetTagsComponent =
		CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("DashCooldownTags"));
	FInheritedTagContainer TagContainer;
	TagContainer.Added.AddTag(FPSTags::TAG_Cooldown_Dash.GetTag());
	TargetTagsComponent->SetAndApplyTargetTagChanges(TagContainer);
	GEComponents.Add(TargetTagsComponent);
}

UFPSCooldown_ShieldSurge::UFPSCooldown_ShieldSurge()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(16.0f));

	UTargetTagsGameplayEffectComponent* TargetTagsComponent =
		CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("ShieldSurgeCooldownTags"));
	FInheritedTagContainer TagContainer;
	TagContainer.Added.AddTag(FPSTags::TAG_Cooldown_ShieldSurge.GetTag());
	TargetTagsComponent->SetAndApplyTargetTagChanges(TagContainer);
	GEComponents.Add(TargetTagsComponent);
}

UFPSCooldown_EMP::UFPSCooldown_EMP()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(14.0f));

	UTargetTagsGameplayEffectComponent* TargetTagsComponent =
		CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("EMPCooldownTags"));
	FInheritedTagContainer TagContainer;
	TagContainer.Added.AddTag(FPSTags::TAG_Cooldown_EMP.GetTag());
	TargetTagsComponent->SetAndApplyTargetTagChanges(TagContainer);
	GEComponents.Add(TargetTagsComponent);
}

UFPSCooldown_TacticalScan::UFPSCooldown_TacticalScan()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(18.0f));

	UTargetTagsGameplayEffectComponent* TargetTagsComponent =
		CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TacticalScanCooldownTags"));
	FInheritedTagContainer TagContainer;
	TagContainer.Added.AddTag(FPSTags::TAG_Cooldown_TacticalScan.GetTag());
	TargetTagsComponent->SetAndApplyTargetTagChanges(TagContainer);
	GEComponents.Add(TargetTagsComponent);
}

#pragma endregion Lifecycle
