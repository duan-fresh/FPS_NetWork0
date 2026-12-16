#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/PlayerInterface.h"
//Modify//
#include "AbilitySystemInterface.h"
//Modify//
#include "FPSCharacter.generated.h"

struct FGameplayTag;
class UEliminationComponent;
class UHealthComponent;
class UCombatComponent;
class UInputAction;
class UCameraComponent;
class UNiagaraSystem;
class USoundBase;
class USpringArmComponent;
//Modify//
class UAbilitySystemComponent;
class UGameplayAbility;
class UGameplayEffect;
//Modify//
enum class ETurning: uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponFirstReplicated, AWeapon*,Weapon, bool, bTargetingPlayer);

/*
//original code
UCLASS()
class FPS_NETWORK0_API AFPSCharacter : public ACharacter,public IPlayerInterface
{
	GENERATED_BODY()
*/
//Modify//
// 额外实现 IAbilitySystemInterface。
// ASC 实际挂在 AFPSPlayerState 上（跨死亡重生保留），这里只做转发：
//   - 蓝图里对角色调 GetAbilitySystemComponent 就能直接拿到；
//   - UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(角色) 也能识别，
//     UCombatComponent 施加 DoT 时依赖这一点。
UCLASS()
class FPS_NETWORK0_API AFPSCharacter : public ACharacter, public IPlayerInterface, public IAbilitySystemInterface
{
	GENERATED_BODY()
//Modify//
public:
	AFPSCharacter();
	
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnPlayerStateChanged(APlayerState* NewPlayerState, APlayerState* OldPlayerState) override;
	/*Interface*/
	virtual FName GetWeaponGripPoint_Implementation(const FGameplayTag& WeaponType) const override;
	virtual USkeletalMeshComponent* GetMesh3P_Implementation() const override;
	virtual USkeletalMeshComponent* GetMesh1P_Implementation() const override;
	virtual void WeaponReplicated_Implementation()override;
	virtual AWeapon* GetCurrentWeapon_Implementation() override;
	virtual int32 GetReserveAmmo_Implementation() const override;
	virtual void Notify_CycleWeapon_Implementation() override;
	virtual void Notify_ReloadWeapon_Implementation() override;
	virtual void AddAmmo_Implementation(const FGameplayTag& WeaponType, int32 AmmoAmount) override;
	virtual bool DoDamage_Implementation(float DamageAmount, AActor* DamageInstigator) override;
	/*Interface*/

	//Modify//
	/*IAbilitySystemInterface*/
	// 转发到 AFPSPlayerState，见 Player/FPSPlayerState.cpp
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	/*IAbilitySystemInterface*/

	// ---------------- GAS ----------------
	/** 开局授予的能力列表，把 BP_GA_Smoke 填进来。服务器授予一次，之后跨重生保留。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|GAS")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	/** 子弹直击用的伤害 GE，指向 BP_GE_BulletDamage。留空 = 打不掉血。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|GAS")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	/**
	 * 初始化 ASC：绑定 Owner(PlayerState)/Avatar(本角色)、服务器授予能力并初始化属性、
	 * 把属性同步给本角色的 UHealthComponent。
	 * 服务器在 PossessedBy、客户端在 OnPlayerStateChanged 里各调用一次。
	 */
	void InitializeAbilitySystem();

	/**
	 * 服务端触发推进冲刺：临时降低地面摩擦并沿指定水平方向高速 LaunchCharacter，随后多播冲刺音画反馈。
	 */
	void ExecuteTacticalDash(const FVector& DashDirection, float DashSpeed, float DashDuration);

	/** 多播推进冲刺的音效、第一人称 FOV 冲击与尾迹粒子反馈。 */
	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayDashFeedback(FVector_NetQuantizeNormal DashDirection);

	/** 多播纳米护盾超充的施放音效反馈。 */
	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayShieldSurgeFeedback();

	/** 多播投掷烟雾弹动作蒙太奇（本机玩家在第一人称手臂 Mesh1P 播放，其余视角在第三人称全身骨架播放）。 */
	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayThrowSmokeMontage();

	/** 监听着陆事件以播放基于下落速度调制的脚部接触音效。 */
	virtual void Landed(const FHitResult& Hit) override;
	//Modify//

	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="FPS|Combat")
	TObjectPtr<UCombatComponent> CombatComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Elimination")
	TObjectPtr<UEliminationComponent> Elimination;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Health")
	TObjectPtr<UHealthComponent> Health;
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="FPS|Camera")
	float DefaultFieldOfView;
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="FPS|Camera")
	TObjectPtr<UCameraComponent> Camera1P;
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnAim(bool PressedAim);
	
	UFUNCTION(BlueprintCallable)
	FRotator GetFixedAimRotation() const;

	UPROPERTY(BlueprintReadOnly,Category="FPS|FABRIK")
	FTransform FABRIK_SocketTransform;
	
	UFUNCTION(BlueprintCallable)
	bool HasCurrentWeapon()const;
	
	UFUNCTION(BlueprintCallable)
	bool HasWeaponFirstReplicated() const; 
	
	UPROPERTY(BlueprintAssignable)
	FWeaponFirstReplicated OnWeaponFirstReplicated;
	
#pragma region TurnAim
	UPROPERTY(BlueprintReadOnly)
	FRotator StartingAimRotation;
	
	UPROPERTY(BlueprintReadOnly)
	float AO_Yaw;//相对于Movement的朝向Yaw
	
	UPROPERTY(BlueprintReadOnly)
	float InterpAO_Yaw;
	
	UPROPERTY(BlueprintReadOnly)
	float MovementOffsetYaw;
	
	UPROPERTY(BlueprintReadOnly)
	ETurning TurningState;

#pragma endregion
	
#pragma region Death
	UFUNCTION()
	void OnDeathStarted();
	
	UFUNCTION(BlueprintImplementableEvent)
	void DeathEffects();
	
	UPROPERTY(EditDefaultsOnly, Category = "FPS|Respawn")
	float RespawnTime;
#pragma endregion Death
	
protected:
	virtual void BeginPlay() override;
	
	virtual void BeginDestroy() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS|Mesh")
	TObjectPtr<USkeletalMeshComponent> Mesh1P;
	
	FTimerHandle DeathTimer;
	
	void DeathTimerFinished();
	
private:
	UPROPERTY(EditAnywhere)
	TObjectPtr<USpringArmComponent> SpringArm1P;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<UInputAction> IA_FireWeapon;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<UInputAction> IA_ReloadWeapon;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<UInputAction> IA_CycleWeapon;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<UInputAction> IA_AimWeapon;

	//Modify//
	/** 烟雾弹按键。填 Content/FPS_NetWork0/Input/InputAction/IA_Smoke。 */
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> IA_Smoke;

	/** 推进冲刺按键（Q）。 */
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> IA_Dash;

	/** 纳米护盾超充按键（F）。 */
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> IA_ShieldSurge;

	/** 脉冲震荡雷按键（C）。 */
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> IA_EMP;

	/** 战术声呐扫描按键（X）。 */
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> IA_TacticalScan;

	/** 推进冲刺触发时的空气爆鸣音效。 */
	UPROPERTY(EditDefaultsOnly, Category = "FPS|Audio")
	TObjectPtr<USoundBase> DashSound;

	/** 推进冲刺释放时在角色身上生成的尾迹 Niagara 特效。 */
	UPROPERTY(EditDefaultsOnly, Category = "FPS|VFX")
	TObjectPtr<UNiagaraSystem> DashTrailVfx;

	/** 纳米护盾超充施放时的充能音效。 */
	UPROPERTY(EditDefaultsOnly, Category = "FPS|Audio")
	TObjectPtr<USoundBase> ShieldSurgeSound;

	/** 跳跃落地接触地面时的脚步着陆音效。 */
	UPROPERTY(EditDefaultsOnly, Category = "FPS|Audio")
	TObjectPtr<USoundBase> LandContactSound;

	/** 投掷烟雾弹时本机第一人称手臂播放的动作蒙太奇（使用 DefaultSlot）。 */
	UPROPERTY(EditDefaultsOnly, Category = "FPS|Animation")
	TObjectPtr<UAnimMontage> ThrowSmokeMontage1P;

	/** 投掷烟雾弹时第三人称全身骨架播放的动作蒙太奇（使用 DefaultSlot）。 */
	UPROPERTY(EditDefaultsOnly, Category = "FPS|Animation")
	TObjectPtr<UAnimMontage> ThrowSmokeMontage3P;

	/** 投掷烟雾弹蒙太奇的播放倍率，用于对齐出手帧与手雷释放延迟。 */
	UPROPERTY(EditDefaultsOnly, Category = "FPS|Animation", meta = (ClampMin = "0.5", ClampMax = "2.5"))
	float ThrowSmokePlayRate = 1.35f;
	//Modify//

	UFUNCTION()
	void Input_FireWeapon_Pressed();
	UFUNCTION()
	void Input_FireWeapon_Released();
	UFUNCTION()
	void Input_AimWeapon_Pressed();
	UFUNCTION()
	void Input_AimWeapon_Released();
	UFUNCTION()
	void Input_CycleWeapon();
	UFUNCTION()
	void Input_ReloadWeapon();

	//Modify//
	UFUNCTION()
	void Input_Smoke();

	/** 按下推进冲刺键后尝试通过 Ability.Dash 标签激活冲刺技能。 */
	UFUNCTION()
	void Input_Dash();

	/** 按下纳米护盾超充键后尝试通过 Ability.ShieldSurge 标签激活技能。 */
	UFUNCTION()
	void Input_ShieldSurge();

	/** 按下脉冲震荡雷键后尝试通过 Ability.EMP 标签激活技能。 */
	UFUNCTION()
	void Input_EMP();

	/** 按下战术声呐扫描键后尝试通过 Ability.TacticalScan 标签激活技能。 */
	UFUNCTION()
	void Input_TacticalScan();

	/** 响应 State.EMP.Slowed 标签增减，按 0.65 倍率切换地面最大行走速度。 */
	void OnEMPSlowTagChanged(const FGameplayTag Tag, int32 NewCount);

	/** 冲刺窗口结束时恢复默认地面摩擦系数。 */
	void RestoreDashMovementParams();

	/** 根据指定技能标签激活对应的 GAS 能力。 */
	void TryActivateAbilityByTag(const FGameplayTag& AbilityTag);

	/** 角色初始最大地面行走速度缓存（单位：cm/s，用于 EMP 减速结束后恢复）。 */
	float BaseMaxWalkSpeed = 600.f;

	/** 角色初始地面摩擦系数缓存（用于冲刺结束恢复）。 */
	float BaseGroundFriction = 8.f;

	/** 冲刺结束恢复移动参数的定时器句柄。 */
	FTimerHandle DashRestoreTimerHandle;

	/** 冲刺期间短暂拉宽视角后的当前附加 FOV 偏移（单位：deg）。 */
	float DashFovOffset = 0.f;

	/** 标记是否已绑定 EMP 减速标签监听，避免重复订阅。 */
	bool bSlowTagBound = false;
	//Modify//

	UFUNCTION()
	void CalculateFABRIK_SocketTransform();
	
	UFUNCTION()
	void CalculateTurnParameters(float DeltaTime);
	
	UFUNCTION()
	void TurnToMovement(float DeltaTime);
	
	bool bWeaponFirstReplicated;
	
#pragma region HitReact
	UPROPERTY(EditDefaultsOnly, Category = "FPS|HitReact")
	TArray<TObjectPtr<UAnimMontage>> HitReacts;
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_HitReact(int32 MontageIndex);
#pragma endregion HitReact
	
};
