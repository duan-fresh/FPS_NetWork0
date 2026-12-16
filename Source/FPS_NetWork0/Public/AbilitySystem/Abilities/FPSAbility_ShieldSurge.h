#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/FPSGameplayAbility.h"
#include "FPSAbility_ShieldSurge.generated.h"

/**
 * 纳米护盾超充技能（F）。
 * 施放时立即恢复 25 点护盾，随后 4 秒内每 0.5 秒回复 5 点护盾，同时净化目标身上激活的步枪燃烧持续伤害效果。
 */
UCLASS()
class FPS_NETWORK0_API UFPSAbility_ShieldSurge : public UFPSGameplayAbility
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 注册 Ability.ShieldSurge 标签、冷却阻断标签及原生 16 秒冷却效果。 */
	UFPSAbility_ShieldSurge();

protected:
	// --- 核心业务逻辑 ---

	/** 提交冷却后施加瞬间回盾与持续回盾效果、清除燃烧 DoT 并触发多播护盾音画表现。 */
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;
};
