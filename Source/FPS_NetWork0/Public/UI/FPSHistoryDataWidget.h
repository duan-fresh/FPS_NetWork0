#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FPSHistoryDataWidget.generated.h"

class UFPSPlayerSaveGame;
class UTextBlock;

/**
 * 大厅战绩与账号信息面板基类（对应蓝图 GetHistoryData）。
 * 在构造阶段自动从 UFPSGameInstance 拉取当前登录档案并订阅 OnProfileUpdated，实现 Steam 登录状态显示与呼号/战绩实时同步。
 */
UCLASS()
class FPS_NETWORK0_API UFPSHistoryDataWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 绑定 GameInstance 档案刷新事件并立即填充当前玩家账号与历史战绩。 */
	virtual void NativeConstruct() override;

	/** 销毁前解除档案刷新事件订阅，避免悬空回调。 */
	virtual void NativeDestruct() override;

public:
	// --- 对外接口 ---

	/** 主动从 UFPSGameInstance 读取最新档案并刷新全部文本控件。 */
	UFUNCTION(BlueprintCallable, Category = "FPS|UI")
	void RefreshProfileDisplay();

protected:
	// --- 事件回调 ---

	/** 响应 GameInstance 广播的档案更新事件并刷新界面。 */
	UFUNCTION()
	void HandleProfileUpdated(UFPSPlayerSaveGame* UpdatedProfile);

protected:
	// --- 蓝图控件绑定 ---

	/** 玩家当前呼号文本（与 GetHistoryData 蓝图变量同名绑定）。 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PlayerName;

	/** 单场最高击杀数文本。 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HighestKills;

	/** 单场最高连杀数文本。 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HighestStreaks;

	/** 累计胜场数文本。 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Wins;

	/** 账号登录来源与同步状态标签（显示 Steam 登录或本地持久档案状态）。 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LoginStatusText;
};
