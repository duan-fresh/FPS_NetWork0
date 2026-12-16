#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "FPSEMPGrenade.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProjectileMovementComponent;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * 脉冲震荡雷实体 Actor。
 * 负责抛物线投掷与阻尼弹跳，落地后按短引信倒计时引爆：对半径范围内的敌方角色造成破盾伤害并施加减速状态，同时向所有客户端同步扩散电磁冲击波球体与爆炸音效。
 */
UCLASS()
class FPS_NETWORK0_API AFPSEMPGrenade : public AActor
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 初始化手雷网格、弹跳投射体组件与电磁冲击波扩散球体组件。 */
	AFPSEMPGrenade();

	/** 注册网络复制属性。 */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 在服务端绑定弹跳与停止回调并设置保底寿命，在客户端关闭本地积分以跟随服务端轨迹。 */
	virtual void BeginPlay() override;

	/** 引爆后在非专用服务器上平滑插值冲击波球体半径与淡出透明度。 */
	virtual void Tick(float DeltaTime) override;

public:
	// --- 对外接口 ---

	/** 由技能在服务端生成后立即调用，赋予初始抛射速度并启动最长引信兜底计时器。 */
	void Launch(const FVector& InitialVelocity);

protected:
	// --- 核心业务逻辑 ---

	/** 投射体停止移动时启动 PostStopDelaySeconds 短引信倒计时。 */
	UFUNCTION()
	void OnProjectileStopped(const FHitResult& ImpactResult);

	/** 投射体发生弹跳时计算碰撞速度并多播金属接触反馈。 */
	UFUNCTION()
	void OnProjectileBounced(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

	/** 服务端幂等引爆流程：球形检索范围敌人结算 EMPDamage、施加减速并触发全局表现与 Cue。 */
	void DetonateEMP();

	/** 应用引爆瞬间的本地电磁波球体展开、隐去弹体并播放引爆音效。 */
	void ApplyDetonateVisuals();

	/** 客户端接收 bDetonated 复制后同步触发电磁波爆发表现。 */
	UFUNCTION()
	void OnRep_Detonated();

	/** 借用投掷者 ASC 执行 GameplayCue.EMP.Explode 爆发提示。 */
	void ExecuteExplodeCue();

protected:
	// --- 表现层与音画反馈 ---

	/** 多播弹跳瞬间的接触音效（非可靠 RPC）。 */
	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayBounceFeedback(FVector_NetQuantize ImpactLocation, float ImpactSpeed);

protected:
	// --- 组件引用 ---

	/** 手雷静态网格组件。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|EMP")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	/** 投射体运动组件，负责抛射与阻尼弹跳。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|EMP")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	/** 引爆后迅速扩散淡出的电磁冲击波球体组件。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|EMP")
	TObjectPtr<UStaticMeshComponent> ShockwaveMesh;

protected:
	// --- 配置与调试参数 ---

	/** 手雷外观网格。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP")
	TObjectPtr<UStaticMesh> GrenadeMesh;

	/** 电磁冲击波扩散材质（半透明自发光菲涅尔球波，需含 ShockAlpha 标量参数）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP")
	TObjectPtr<UMaterialInterface> ShockwaveMaterial;

	/** 弹体碰撞弹跳音效。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP|Audio")
	TObjectPtr<USoundBase> BounceSound;

	/** 电磁引爆音效。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP|Audio")
	TObjectPtr<USoundBase> DetonateSound;

	/** 引爆时触发的 GameplayCue 标签（GameplayCue.EMP.Explode）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP")
	FGameplayTag ExplodeCueTag;

	/** 爆炸杀伤与减速有效半径（单位：cm，默认 600 即 6 米）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP", meta = (ClampMin = "100.0"))
	float ExplosionRadius = 600.f;

	/** 对命中敌人造成的总伤害（默认 50，优先击穿护盾）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP", meta = (ClampMin = "0.0"))
	float EMPDamage = 50.f;

	/** 停止滚动后延迟引爆的短引信时长（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP", meta = (ClampMin = "0.05"))
	float PostStopDelaySeconds = 0.65f;

	/** 投掷后最长引信时间兜底（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP", meta = (ClampMin = "0.3"))
	float MaxFuseSeconds = 1.9f;

	/** 冲击波球体扩张动画持续时长（单位：s）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|EMP", meta = (ClampMin = "0.1"))
	float ShockwaveDuration = 0.45f;

private:
	// --- 运行时核心状态与网络复制属性 ---

	/** 是否已引爆（复制至客户端触发冲击波表现）。 */
	UPROPERTY(ReplicatedUsing = OnRep_Detonated)
	bool bDetonated = false;

private:
	// --- 纯本地缓存与临时资源引用 ---

	/** 停止后短引信定时器句柄（仅服务端有效）。 */
	FTimerHandle PostStopFuseHandle;

	/** 最大引信兜底定时器句柄（仅服务端有效）。 */
	FTimerHandle MaxFuseHandle;

	/** 引爆后本地已流逝时间（单位：s）。 */
	float DetonateElapsedSeconds = 0.f;

	/** 冲击波球体动态材质实例。 */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ShockwaveMID;
};
