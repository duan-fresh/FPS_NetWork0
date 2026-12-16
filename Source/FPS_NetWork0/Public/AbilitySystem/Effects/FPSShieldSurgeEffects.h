#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "FPSShieldSurgeEffects.generated.h"

/**
 * 纳米护盾超充瞬间回盾效果（立刻增加 25 点护盾，受 MaxShield 钳位且不对死亡目标生效）。
 */
UCLASS()
class FPS_NETWORK0_API UFPSShieldInstantEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 配置瞬间 Additive +25 Shield 修饰器与死亡状态免疫需求。 */
	UFPSShieldInstantEffect();
};

/**
 * 纳米护盾超充持续回盾效果（4 秒内每 0.5 秒回复 5 点护盾，并授予 State.ShieldSurging 状态标签）。
 */
UCLASS()
class FPS_NETWORK0_API UFPSShieldSurgeEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 配置持续时间、周期性回盾修饰器及 State.ShieldSurging 状态标签。 */
	UFPSShieldSurgeEffect();
};

/**
 * 脉冲震荡雷减速效果（持续 2.5 秒并授予 State.EMP.Slowed 标签以降低移速）。
 */
UCLASS()
class FPS_NETWORK0_API UFPSEMPSlowEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 配置 2.5 秒减速持续时间、State.EMP.Slowed 标签与死亡状态过滤。 */
	UFPSEMPSlowEffect();
};
