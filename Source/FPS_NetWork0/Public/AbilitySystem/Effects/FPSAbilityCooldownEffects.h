#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "FPSAbilityCooldownEffects.generated.h"

/**
 * 推进冲刺技能冷却效果（持续 8 秒并授予 Cooldown.Dash 标签）。
 */
UCLASS()
class FPS_NETWORK0_API UFPSCooldown_Dash : public UGameplayEffect
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 配置 8 秒冷却时长与 Cooldown.Dash 目标标签组件。 */
	UFPSCooldown_Dash();
};

/**
 * 纳米护盾超充技能冷却效果（持续 16 秒并授予 Cooldown.ShieldSurge 标签）。
 */
UCLASS()
class FPS_NETWORK0_API UFPSCooldown_ShieldSurge : public UGameplayEffect
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 配置 16 秒冷却时长与 Cooldown.ShieldSurge 目标标签组件。 */
	UFPSCooldown_ShieldSurge();
};

/**
 * 脉冲震荡雷技能冷却效果（持续 14 秒并授予 Cooldown.EMP 标签）。
 */
UCLASS()
class FPS_NETWORK0_API UFPSCooldown_EMP : public UGameplayEffect
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 配置 14 秒冷却时长与 Cooldown.EMP 目标标签组件。 */
	UFPSCooldown_EMP();
};

/**
 * 战术声呐扫描技能冷却效果（持续 18 秒并授予 Cooldown.TacticalScan 标签）。
 */
UCLASS()
class FPS_NETWORK0_API UFPSCooldown_TacticalScan : public UGameplayEffect
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 配置 18 秒冷却时长与 Cooldown.TacticalScan 目标标签组件。 */
	UFPSCooldown_TacticalScan();
};
