#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/FPSGameplayAbility.h"
#include "FPSAbility_TacticalScan.generated.h"

class AFPSTacticalScanPulse;

/**
 * 战术声呐扫描技能（X）。
 * 在服务端生成向四周扩散的全息扫描球波，探测半径范围内的敌方玩家并仅向施放者客户端下发透视轮廓高亮（用于反制烟雾与掩体卡点）。
 */
UCLASS()
class FPS_NETWORK0_API UFPSAbility_TacticalScan : public UFPSGameplayAbility
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 注册 Ability.TacticalScan 标签、冷却阻断标签及原生 18 秒冷却效果。 */
	UFPSAbility_TacticalScan();

protected:
	// --- 核心业务逻辑 ---

	/** 提交冷却后生成全息声呐脉冲 Actor，检索存活敌方角色并通知施放者控制器高亮显示。 */
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

protected:
	// --- 配置与调试参数 ---

	/** 全息扫描脉冲表现 Actor 类（指向 BP_TacticalScanPulse）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Scan")
	TSubclassOf<AFPSTacticalScanPulse> ScanPulseClass;

	/** 声呐有效探测半径（单位：cm，默认 2000 即 20 米）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Scan", meta = (ClampMin = "300.0"))
	float ScanRadius = 2000.f;

	/** 扫描透视高亮持续时间（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Scan", meta = (ClampMin = "0.5"))
	float HighlightDuration = 4.0f;
};
