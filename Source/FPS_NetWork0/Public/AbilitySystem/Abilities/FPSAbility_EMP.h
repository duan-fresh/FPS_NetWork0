#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/FPSGameplayAbility.h"
#include "FPSAbility_EMP.generated.h"

class AFPSEMPGrenade;

/**
 * 脉冲震荡雷技能（C）。
 * 在服务端沿准星抛物线投掷可弹跳的脉冲震荡雷，落地短暂延迟后引爆造成范围破盾伤害与移速减速。
 */
UCLASS()
class FPS_NETWORK0_API UFPSAbility_EMP : public UFPSGameplayAbility
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 注册 Ability.EMP 标签、冷却阻断标签及原生 14 秒冷却效果。 */
	UFPSAbility_EMP();

protected:
	// --- 核心业务逻辑 ---

	/** 提交冷却后沿玩家视线方向生成并投掷脉冲震荡雷 Actor，随后立即结束能力。 */
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

protected:
	// --- 配置与调试参数 ---

	/** 要生成的脉冲震荡雷 Actor 类（指向 BP_EMPGrenade）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP")
	TSubclassOf<AFPSEMPGrenade> EMPGrenadeClass;

	/** 抛射出手的初始线速度（单位：cm/s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP", meta = (ClampMin = "300.0"))
	float ThrowSpeed = 1350.f;

	/** 在准星基础上抬升的抛射仰角（单位：deg）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP")
	float ThrowPitchOffset = 18.f;

	/** 沿视线前移的安全生成偏移距离（单位：cm），避免与投掷者碰撞重叠。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP")
	float SpawnForwardOffset = 100.f;
};
