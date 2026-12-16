#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/FPSGameplayAbility.h"
#include "FPSAbility_Dash.generated.h"

/**
 * 推进冲刺技能（Q）。
 * 沿当前水平移动方向（无输入时取视角前向）赋予角色高速瞬时冲刺，并触发客户端 FOV 冲击、喷射音效与尾迹表现。
 */
UCLASS()
class FPS_NETWORK0_API UFPSAbility_Dash : public UFPSGameplayAbility
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 注册 Ability.Dash 标签、冷却阻断标签及原生 8 秒冷却效果。 */
	UFPSAbility_Dash();

protected:
	// --- 核心业务逻辑 ---

	/** 提交冷却后计算水平冲刺方向并驱动角色执行推进冲刺，随后立即结束能力。 */
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

protected:
	// --- 配置与调试参数 ---

	/** 水平推进瞬时速度（单位：cm/s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Dash", meta = (ClampMin = "400.0"))
	float DashSpeed = 1650.f;

	/** 推进低摩擦持续窗口（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Dash", meta = (ClampMin = "0.05"))
	float DashDuration = 0.22f;
};
