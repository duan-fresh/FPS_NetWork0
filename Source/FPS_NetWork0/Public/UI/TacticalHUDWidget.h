#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "TacticalHUDWidget.generated.h"

class UAbilitySystemComponent;
class UBorder;
class UCanvasPanel;
class UCombatComponent;
class UFont;
class UHorizontalBox;
class UImage;
class UProgressBar;
class USoundBase;
class UTextBlock;
class UTexture2D;

/**
 * 单个技能冷却槽位的运行时视图绑定引用。
 */
struct FAbilitySlotView
{
	/** 快捷键显示文本（如 Q / F / G / C / X）。 */
	FString KeyLabel;

	/** 技能英文短名（如 DASH / SURGE / SMOKE / EMP / SCAN）。 */
	FString NameLabel;

	/** 该技能对应的冷却状态标签（如 Cooldown.Dash）。 */
	FGameplayTag CooldownTag;

	/** 技能主强调色。 */
	FLinearColor AccentColor = FLinearColor(0.18f, 0.90f, 1.0f, 1.0f);

	/** 槽位背景容器（用于切换就绪态、冷却态与就绪闪光表现）。 */
	TWeakObjectPtr<UBorder> SlotBorder;

	/** 槽位顶部发光强调条（冷却时自动压暗）。 */
	TWeakObjectPtr<UBorder> TopAccentBar;

	/** 技能矢量图标控件引用。 */
	TWeakObjectPtr<UImage> IconImage;

	/** 冷却进度填充条（1.0 表示就绪，0..1 表示冷却恢复进度）。 */
	TWeakObjectPtr<UProgressBar> CooldownProgress;

	/** 剩余冷却秒数或 READY 状态文本。 */
	TWeakObjectPtr<UTextBlock> StatusText;

	/** 上一帧是否处于冷却中（用于检测冷却转就绪瞬间的提示音与闪光）。 */
	bool bWasOnCooldown = false;

	/** 冷却结束瞬间触发的本地闪光剩余时长（单位：s）。 */
	float ReadyFlashTimer = 0.f;
};

/**
 * 科幻战术 HUD 覆盖层基类。
 * 程序化构建零遮挡布局：底部居中 5 槽位玻璃拟态技能冷却栏（带矢量图标与快捷键徽章）、屏幕中央动态命中反馈准星、状态胶囊条、低血量径向红边渐变遮罩以及位于排行榜正下方的赛事通知横幅。
 */
UCLASS()
class FPS_NETWORK0_API UFPSTacticalHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 构造并预加载默认的科幻技能图标、玻璃边框纹理、低血量渐晕贴图与 Orbitron 字体资源。 */
	UFPSTacticalHUDWidget(const FObjectInitializer& ObjectInitializer);

	/** 初始化本地控制器 Pawn 变更监听并绑定当前角色的战斗反馈委托。 */
	virtual void NativeOnInitialized() override;

	/** 逐帧轮询 GAS 冷却、状态标签、低血量径向脉冲与命中准星标记淡出动画。 */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

public:
	// --- 对外接口 ---

	/** 触发屏幕中央动态命中、破盾、爆头或击杀反馈动画。 */
	UFUNCTION(BlueprintCallable, Category = "FPS|HUD")
	void TriggerHitmarker(bool bHeadShot, bool bShieldHit, bool bShieldBroken, bool bLethal);

	/** 在顶部排行榜正下方横幅区显示一条短暂渐变提示文本。 */
	UFUNCTION(BlueprintCallable, Category = "FPS|HUD")
	void ShowNotificationBanner(const FString& Message, float DurationSeconds = 3.5f);

	/** 刷新当前声呐透视探测到的敌方目标数量与剩余秒数。 */
	UFUNCTION(BlueprintCallable, Category = "FPS|HUD")
	void NotifyScanTargets(int32 TargetCount, float DurationSeconds);

protected:
	// --- 生命周期与初始化 ---

	/** 在构建底层 Slate 树前程序化拼装整套科幻战术 HUD 控件树。 */
	virtual TSharedRef<SWidget> RebuildWidget() override;

protected:
	// --- 核心业务逻辑 ---

	/** 构建根 CanvasPanel 与全部无遮挡子 HUD 模块。 */
	void BuildTacticalLayout();

	/** 创建单个 82×78 px 玻璃拟态技能冷却卡片并追加至底部横向容器。 */
	void CreateAbilitySlot(
		UHorizontalBox* ParentBox,
		const FString& KeyLabel,
		const FString& NameLabel,
		const FGameplayTag& CooldownTag,
		const FLinearColor& AccentColor,
		UTexture2D* IconTexture);

	/** 当本地控制角色更换（含死亡重生）时重新绑定 CombatComponent 命中委托。 */
	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	/** 接收 CombatComponent 广播的命中反馈事件并驱动中心准星标记。 */
	UFUNCTION()
	void HandleLocalHitFeedback(bool bHeadShot, bool bShieldHit, bool bShieldBroken, bool bLethal);

	/** 刷新 5 个技能槽位的实时冷却倒计时、图标染色、进度条与就绪提示音。 */
	void UpdateAbilitySlots(float DeltaTime, UAbilitySystemComponent* ASC);

	/** 刷新技能栏正上方的激活状态胶囊提示（护盾超充、EMP 减速、燃烧、声呐侦察计数）。 */
	void UpdateStatusPills(float DeltaTime, UAbilitySystemComponent* ASC);

	/** 刷新全屏低血量径向红边渐晕呼吸脉冲效果。 */
	void UpdateLowHealthVignette(float DeltaTime, APawn* LocalPawn);

	/** 根据是否需要支持中文构建对应的 HUD 字体配置（纯英文/数字优先使用 Orbitron，中文混排回退 Roboto）。 */
	FSlateFontInfo BuildFont(int32 Size, bool bUseSciFiLatin, bool bBold = true) const;

protected:
	// --- 配置与调试参数 ---

	/** 任意技能冷却结束就绪时播放的 2D 提示音效。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Audio")
	TObjectPtr<USoundBase> AbilityReadySound;

	/** 推进冲刺（Q）技能矢量图标。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UTexture2D> IconDash;

	/** 纳米护盾超充（F）技能矢量图标。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UTexture2D> IconShieldSurge;

	/** 战术烟雾弹（G）技能矢量图标。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UTexture2D> IconSmoke;

	/** 脉冲震荡雷（C）技能矢量图标。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UTexture2D> IconEMP;

	/** 战术声呐扫描（X）技能矢量图标。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UTexture2D> IconScan;

	/** 通用切角毛玻璃面板九宫格贴图（用于横幅与状态胶囊）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UTexture2D> PanelFrameTexture;

	/** 技能槽位专用切角边框九宫格贴图。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UTexture2D> SlotFrameTexture;

	/** 低血量全屏径向红边渐晕贴图。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UTexture2D> LowHealthVignetteTexture;

	/** 科幻英文数字专用字体资产（默认指向 Orbitron）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS|HUD|Visual")
	TObjectPtr<UFont> HUDFontAsset;

private:
	// --- 纯本地缓存与临时资源引用 ---

	/** 5 个技能槽位运行时视图列表。 */
	TArray<FAbilitySlotView> AbilitySlots;

	/** 当前已绑定的战斗组件弱引用（用于换 Pawn 时安全解绑）。 */
	TWeakObjectPtr<UCombatComponent> BoundCombatComponent;

	/** 中心命中反馈十字四条斜线块缓存。 */
	TArray<TWeakObjectPtr<UBorder>> HitmarkerTicks;

	/** 中心命中提示标签（如 SHIELD BROKEN / CRIT / ELIMINATED）。 */
	TWeakObjectPtr<UTextBlock> HitmarkerSubText;

	/** 激活状态标签文本块。 */
	TWeakObjectPtr<UTextBlock> ActiveStatusText;

	/** 激活状态容器外框。 */
	TWeakObjectPtr<UBorder> ActiveStatusBorder;

	/** 顶部赛事通知外框引用。 */
	TWeakObjectPtr<UBorder> NotificationBorder;

	/** 顶部赛事通知文本块引用。 */
	TWeakObjectPtr<UTextBlock> NotificationText;

	/** 全屏低血量径向红边渐晕图像控件。 */
	TWeakObjectPtr<UImage> LowHealthVignetteImage;

	/** 命中反馈动画剩余时长（单位：s）。 */
	float HitmarkerTimer = 0.f;

	/** 命中反馈动画总时长（单位：s）。 */
	float HitmarkerTotalDuration = 0.18f;

	/** 当前命中反馈主色。 */
	FLinearColor HitmarkerColor = FLinearColor::White;

	/** 顶部通知剩余显示时间（单位：s）。 */
	float NotificationTimer = 0.f;

	/** 声呐扫描高亮本地倒计时（单位：s）。 */
	float ScanIndicatorTimer = 0.f;

	/** 最近一次声呐扫描命中的敌方目标数量。 */
	int32 LastScannedTargetCount = 0;

	/** 低血量呼吸脉冲相位时间（单位：rad）。 */
	float LowHealthPulseTime = 0.f;
};
