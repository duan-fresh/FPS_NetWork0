#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "FPSmokeCube.generated.h"

class UAudioComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;
class UPostProcessComponent;
class UProjectileMovementComponent;
class USoundBase;
class USphereComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * 战术烟雾弹本体 Actor。
 * 负责服务端权威抛射物理与弹跳引信、落地展开后挂载 Niagara 烟雾云、空间雾效后处理及接触音效，并通过属性复制驱动所有客户端同步表现。
 */
UCLASS()
class FPS_NETWORK0_API AFPSmokeCube : public AActor
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 初始化烟雾弹网格、弹跳投射体组件、Niagara 特效、烟内后处理体积与音频组件。 */
	AFPSmokeCube();

	/** 注册网络复制属性。 */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 根据当前 NetMode 初始化权威弹跳/引信监听，或在客户端禁用本地积分以避免轨迹分叉。 */
	virtual void BeginPlay() override;

	/** 平滑驱动烟雾展开后的空间后处理淡入淡出权重，并在进入消散期时关闭烟雾粒子发射。 */
	virtual void Tick(float DeltaTime) override;

public:
	// --- 对外接口 ---

	/**
	 * 由技能在服务端生成后立即调用，赋予烟雾弹初始抛射速度并启动最大引信兜底计时器。
	 * 仅在服务端生效，客户端忽略调用。
	 */
	void Launch(const FVector& InitialVelocity);

protected:
	// --- 核心业务逻辑 ---

	/**
	 * 服务端触发烟雾展开的幂等核心流程。
	 * 停止投射体运动、标记已部署状态、设置从展开时刻起算的存活时间并执行落地 Cue 与本地表现。
	 */
	void DeploySmoke();

	/**
	 * 投射体停止回调，直接转入烟雾展开流程。
	 * 仅在权威端绑定并触发。
	 */
	UFUNCTION()
	void OnProjectileStopped(const FHitResult& ImpactResult);

	/**
	 * 投射体弹跳回调，计算碰撞速度并多播弹跳接触反馈。
	 * 仅在权威端绑定并触发。
	 */
	UFUNCTION()
	void OnProjectileBounced(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

	/** 应用烟雾展开后的视觉、体积碰撞、Niagara 粒子与空间后处理状态。 */
	void ApplyDeployedVisuals();

	/** 客户端接收部署状态复制后的回调，同步切换至烟雾展开表现。 */
	UFUNCTION()
	void OnRep_Deployed();

	/** 通过投掷者 PlayerState 上的 ASC 触发一次落地 GameplayCue 爆发表现。 */
	void ExecuteLandingCue();

protected:
	// --- 表现层与音画反馈 ---

	/** 多播弹跳瞬间的接触音效与蓝图通知（非可靠 RPC，专用于瞬态音频视觉反馈）。 */
	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayBounceFeedback(FVector_NetQuantize ImpactLocation, float ImpactSpeed);

	/** 蓝图钩子：烟雾正式展开瞬间触发，可用于补充额外本地粒子或音效。 */
	UFUNCTION(BlueprintImplementableEvent, Category = "FPS|Smoke")
	void OnSmokeDeployed();

	/** 蓝图钩子：烟雾弹在空中发生弹跳碰撞时触发。 */
	UFUNCTION(BlueprintImplementableEvent, Category = "FPS|Smoke")
	void OnSmokeBounced(FVector ImpactLocation, float ImpactSpeed);

protected:
	// --- 组件引用 ---

	/** 烟雾弹弹体静态网格组件。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	/** 投射体运动组件，负责抛物线飞行与阻尼弹跳。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	/** 飞行过程中的弹体尾迹 Niagara 组件。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UNiagaraComponent> TrailVfxComponent;

	/** 展开后的多层体积烟雾 Niagara 组件。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UNiagaraComponent> SmokeCloudVfxComponent;

	/** 烟雾有效遮蔽范围球体（用于承载烟内空间后处理边界与重叠检测）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<USphereComponent> SmokeVolumeSphere;

	/** 烟雾内部局部空间后处理组件，玩家进入烟雾半径后触发屏幕雾效遮蔽。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UPostProcessComponent> InsideSmokePostProcess;

	/** 烟雾持续泄压嘶鸣循环音效组件。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UAudioComponent> SmokeLoopAudioComponent;

	/** 三维光线步进体积烟雾球体网格组件（承载真 3D 体积烟雾着色器）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UStaticMeshComponent> SmokeVolumeMesh;

protected:
	// --- 配置与调试参数 ---

	/** 弹体外观网格（默认占位为引擎立方体，蓝图中应替换为战术烟雾弹罐模型）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UStaticMesh> CubeMesh;

	/** 弹体或占位烟雾的基础材质（当蓝图替换真实弹体网格自身材质时可留空复用网格原材质）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UMaterialInterface> SmokeMaterial;

	/** 飞行途中的弹体相对缩放（1.0 表示按网格原始尺寸渲染）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	float FlyingScale = 1.0f;

	/** 保留字段：历史占位逻辑的展开倍率（现由 Niagara 与 SmokeRadius 控制真实烟雾体积，不再放大弹体网格）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	float DeployedScale = 5.0f;

	/** 展开后烟雾持续存活总时长（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke", meta = (ClampMin = "1.0"))
	float LifeSeconds = 12.0f;

	/** 落地展开瞬间执行的 GameplayCue 标签（例如 GameplayCue.Smoke）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	FGameplayTag LandingCueTag;

	/** 飞行尾迹 Niagara 资产。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UNiagaraSystem> TrailVfxSystem;

	/** 展开后持续释放的战术烟雾云 Niagara 资产（若已使用 3D 体积烟雾球体材质可留空）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UNiagaraSystem> SmokeCloudVfxSystem;

	/** 3D 光线步进体积烟雾球体材质（例如 M_VolumetricSmoke_Raymarch）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UMaterialInterface> SmokeVolumeMaterial;

	/** 玩家步入烟雾内部时混入的空间后处理材质。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke")
	TObjectPtr<UMaterialInterface> InsideSmokePostProcessMaterial;

	/** 弹体撞击地面或墙体弹跳时的金属接触音效。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke|Audio")
	TObjectPtr<USoundBase> BounceSound;

	/** 烟雾弹引爆泄压展开瞬间的一次性音效。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke|Audio")
	TObjectPtr<USoundBase> DeploySound;

	/** 烟雾持续释放期间的循环嘶鸣音效。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke|Audio")
	TObjectPtr<USoundBase> SmokeLoopSound;

	/** 烟雾遮蔽与后处理有效球体半径（单位：cm，260 约合 5.2 米直径）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke", meta = (ClampMin = "50.0"))
	float SmokeRadius = 260.f;

	/** 展开后空间后处理权重淡入至最大值的时长（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke", meta = (ClampMin = "0.05"))
	float DeployFadeInSeconds = 0.8f;

	/** 销毁前提前关闭粒子发射并淡出后处理与循环音效的时长（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke", meta = (ClampMin = "0.1"))
	float SmokeFadeOutSeconds = 2.0f;

	/** 投掷后最长引信时间兜底（单位：s，避免在斜坡或角落持续弹跳导致迟迟不展开）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|Smoke", meta = (ClampMin = "0.2"))
	float MaxFuseSeconds = 2.2f;

private:
	// --- 运行时核心状态与网络复制属性 ---

	/** 是否已展开烟雾（复制至客户端触发 OnRep_Deployed）。 */
	UPROPERTY(ReplicatedUsing = OnRep_Deployed)
	bool bDeployed = false;

private:
	// --- 纯本地缓存与临时资源引用 ---

	/** 最大引信时间兜底定时器句柄（仅服务端有效）。 */
	FTimerHandle MaxFuseTimerHandle;

	/** 本端记录的烟雾展开后已流逝时长（单位：s，仅非专用服务器驱动淡入淡出使用）。 */
	float DeployedElapsedSeconds = 0.f;

	/** 是否已触发过消散期清理（防止重复停用粒子与淡出音频）。 */
	bool bFadeOutTriggered = false;

	/** 3D 体积烟雾动态材质实例（纯本地缓存，用于驱动 DeployAlpha 膨胀与消散曲线）。 */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SmokeVolumeMID;
};
