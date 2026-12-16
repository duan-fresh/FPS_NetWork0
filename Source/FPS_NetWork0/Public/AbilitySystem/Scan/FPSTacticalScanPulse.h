#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FPSTacticalScanPulse.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class USoundBase;
class UStaticMeshComponent;

/**
 * 战术声呐扫描扩散波表现 Actor。
 * 生成后自动复制至所有客户端并从施放点向四周快速扩张全息声呐球体，同时播放声呐探测脉冲音效并在结束后自动销毁。
 */
UCLASS()
class FPS_NETWORK0_API AFPSTacticalScanPulse : public AActor
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 初始化全息声呐球体网格并配置网络复制与生命周期。 */
	AFPSTacticalScanPulse();

	/** 在非专用服务器上启动全息波动态材质与声呐音效。 */
	virtual void BeginPlay() override;

	/** 平滑驱动全息声呐球体半径扩张与透明度淡出。 */
	virtual void Tick(float DeltaTime) override;

protected:
	// --- 组件引用 ---

	/** 全息扫描球体网格组件（使用引擎 Sphere 放大模拟扩散球波）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Scan")
	TObjectPtr<UStaticMeshComponent> PulseSphereMesh;

protected:
	// --- 配置与调试参数 ---

	/** 声呐脉冲材质（半透明青蓝网格/菲涅尔球波，需含 PulseAlpha 标量参数）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Scan")
	TObjectPtr<UMaterialInterface> PulseMaterial;

	/** 声呐释放脉冲音效。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Scan|Audio")
	TObjectPtr<USoundBase> ScanPulseSound;

	/** 扫描脉冲最终扩张半径（单位：cm，默认 2000 即 20 米）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Scan", meta = (ClampMin = "200.0"))
	float MaxScanRadius = 2000.f;

	/** 扫描脉冲扩张总耗时（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Scan", meta = (ClampMin = "0.2"))
	float ExpandDuration = 1.35f;

private:
	// --- 纯本地缓存与临时资源引用 ---

	/** 脉冲已持续时间（单位：s）。 */
	float ElapsedSeconds = 0.f;

	/** 全息波动态材质实例。 */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PulseMID;
};
