#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "FPSGameInstance.generated.h"

class UFPSAccountIndexSaveGame;
class UFPSPlayerSaveGame;

/** 当玩家档案完成登录、切换或战绩刷新时触发的通知委托。 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFPSProfileUpdatedSignature, UFPSPlayerSaveGame*, UpdatedProfile);

/**
 * 全局跨关卡游戏实例，负责 Steam 自动登录、本地多账号回退以及玩家持久化战绩存档读写。
 * 启动时优先通过 OnlineSubsystemSteam 读取 SteamID64 与昵称并绑定独立存档槽；未运行 Steam 时自动回退为按账号名隔离的本地持久化档案。
 */
UCLASS()
class FPS_NETWORK0_API UFPSGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	// --- 生命周期与初始化 ---

	/** 在游戏实例初始化阶段自动执行 Steam/本地账号登录并加载对应持久化档案。 */
	virtual void Init() override;

	/** 在退出游戏前执行兜底写盘，防止异常退出或快捷关闭时丢失最近战绩与名称修改。 */
	virtual void Shutdown() override;

public:
	// --- 账号登录与玩家信息接口 ---

	/**
	 * 更新本机玩家呼号并立即写盘保存。
	 * 自动忽略空白字符串与默认占位符 "Name"；在本地离线模式下若名称变更会自动切换至对应本地账号存档槽。
	 */
	UFUNCTION(BlueprintCallable, Category = "FPS|Player")
	void SetLocalPlayerName(const FString& InName);

	/** 返回当前已登录档案的玩家呼号；若档案尚未初始化则返回空字符串。 */
	UFUNCTION(BlueprintPure, Category = "FPS|Player")
	FString GetLocalPlayerName() const;

	/**
	 * 切换或登录指定名称的本地账号档案并立即持久化索引与存档。
	 * 若当前已处于 Steam 登录态，则保留 SteamID 槽位仅更新局内显示呼号。
	 */
	UFUNCTION(BlueprintCallable, Category = "FPS|Player")
	bool LoginOrSwitchProfile(const FString& InAccountName);

	/** 返回当前是否已成功从 Steam 平台读取到有效登录身份。 */
	UFUNCTION(BlueprintPure, Category = "FPS|Player")
	bool IsSteamLoggedIn() const { return bIsSteamLoggedIn; }

	/** 返回当前登录账号的唯一标识（SteamID64 或 LOCAL_<Name>）。 */
	UFUNCTION(BlueprintPure, Category = "FPS|Player")
	FString GetAccountId() const;

	/** 返回从 Steam 平台获取的原始昵称（离线模式为空）。 */
	UFUNCTION(BlueprintPure, Category = "FPS|Player")
	FString GetSteamDisplayName() const;

	/** 返回供大厅 UI 直接展示的账号登录状态文案（区分 Steam 登录与本地持久化档案）。 */
	UFUNCTION(BlueprintPure, Category = "FPS|Player")
	FString GetLoginProviderLabel() const;

	/** 返回当前正在读写的 SaveGame 槽位名。 */
	UFUNCTION(BlueprintPure, Category = "FPS|Save")
	FString GetActiveProfileSlotName() const { return ActiveProfileSlotName; }

public:
	// --- 持久化档案读写 ---

	/**
	 * 执行账号探测与档案加载。
	 * 优先尝试 Steam 身份接口；若 Steam 未就绪则读取本地账号索引，并在首次切换分槽存档时自动迁移旧版 PlayerProfile 战绩。
	 */
	void LoadProfile();

	/**
	 * 实时合并对局进度到内存档案；若刷新最高击杀或最高连杀记录则立即落盘并广播刷新事件。
	 */
	UFUNCTION(BlueprintCallable, Category = "FPS|Save")
	void UpdateProfileProgress(const FString& InPlayerName, int32 KillsInMatch, int32 BestStreak);

	/** 将当前内存档案与本地账号索引立即写入磁盘。 */
	UFUNCTION(BlueprintCallable, Category = "FPS|Save")
	void SaveProfileNow();

	/**
	 * 对局正常结算时调用：合并单局最高纪录、累加总击杀与对局数，获胜时递增胜场并立即写盘。
	 */
	UFUNCTION(BlueprintCallable, Category = "FPS|Save")
	void SaveMatchResult(const FString& InPlayerName, int32 KillsInMatch, int32 BestStreak, bool bWon);

	/** 获取当前活跃的玩家档案对象指针（可能为空）。 */
	UFUNCTION(BlueprintPure, Category = "FPS|Save")
	UFPSPlayerSaveGame* GetProfile() const { return Profile; }

public:
	// --- 事件委托 ---

	/** 当档案完成登录、名称变更或战绩写入时向 UI 广播最新档案指针。 */
	UPROPERTY(BlueprintAssignable, Category = "FPS|Save")
	FFPSProfileUpdatedSignature OnProfileUpdated;

private:
	// --- 内部辅助方法 ---

	/** 尝试从当前 OnlineSubsystem 读取 SteamID64 与 Steam 昵称。 */
	bool TryResolveSteamIdentity(FString& OutSteamId, FString& OutSteamNickname) const;

	/** 加载或创建本机账号索引存档，用于离线/编辑器自动记忆上次玩家。 */
	void LoadAccountIndex();

	/** 将当前账号与槽位信息同步写入本机账号索引存档。 */
	void SaveAccountIndex();

	/** 按指定槽位加载档案对象；若目标槽位为空则创建新档案并在允许时迁移旧版单槽战绩。 */
	void LoadOrCreateProfileForSlot(
		const FString& InSlotName,
		const FString& InAccountId,
		const FString& InProvider,
		const FString& InDefaultName,
		const FString& InSteamDisplayName);

	/** 判断传入的玩家名是否为有效名称（排除空字符串与默认占位词 "Name"）。 */
	static bool IsValidCustomPlayerName(const FString& InName);

	/** 将账号标识规范化为安全的 SaveGame 文件名片段。 */
	static FString SanitizeSlotKey(const FString& InRawKey);

private:
	// --- 运行时状态与存档缓存 ---

	/** 当前登录账号对应的玩家战绩档案实例。 */
	UPROPERTY()
	TObjectPtr<UFPSPlayerSaveGame> Profile;

	/** 本机多账号索引缓存实例。 */
	UPROPERTY()
	TObjectPtr<UFPSAccountIndexSaveGame> AccountIndex;

	/** 当前是否已通过 Steam 在线子系统完成身份识别。 */
	bool bIsSteamLoggedIn = false;

	/** 当前活跃档案对应的磁盘槽位名。 */
	FString ActiveProfileSlotName = TEXT("PlayerProfile");

	/** 历史旧版单槽存档名，用于首次登录新分槽系统时无损迁移旧数据。 */
	inline static const FString LegacyProfileSlotName = TEXT("PlayerProfile");

	/** 本机账号索引的固定磁盘槽位名。 */
	inline static const FString AccountIndexSlotName = TEXT("FPSAccountIndex");
};
