#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "FPSPlayerSaveGame.generated.h"

/**
 * 单个账号的持久化玩家档案。
 * Steam 登录时按 SteamID64 分槽保存，离线/编辑器模式按本地账号名分槽保存，确保跨会话稳定记忆玩家呼号与历史战绩。
 */
UCLASS(BlueprintType)
class FPS_NETWORK0_API UFPSPlayerSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	// --- 账号身份信息 ---

	/** 账号唯一标识（Steam 模式下为 SteamID64，本地模式下为 LOCAL_<规范化名称>）。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	FString AccountId;

	/** 登录来源标识（"STEAM" 或 "LOCAL"）。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	FString LoginProvider = TEXT("LOCAL");

	/** 最近一次从 Steam 平台读取到的原始昵称缓存。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	FString SteamDisplayName;

	/** 玩家在局内与大厅中显示的当前呼号。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	FString PlayerName;

	/** 最近一次登录或存档时的 UTC 时间戳（ISO-8601 格式）。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	FString LastLoginUtc;

public:
	// --- 历史战绩统计 ---

	/** 单局最高击杀数记录。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	int32 HighestKillsInMatch = 0;

	/** 单局最高连杀数记录。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	int32 HighestKillStreak = 0;

	/** 历史累计获胜场次。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	int32 Wins = 0;

	/** 历史累计总击杀数。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	int32 TotalKills = 0;

	/** 历史累计完成对局场次。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	int32 MatchesPlayed = 0;
};

/**
 * 本机账号索引存档。
 * 用于在未登录 Steam（如离线或编辑器 PIE）时记住最近登录的本地玩家名称与存档槽位，实现开机自动续登。
 */
UCLASS(BlueprintType)
class FPS_NETWORK0_API UFPSAccountIndexSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	// --- 最近会话缓存 ---

	/** 最近一次成功加载的账号唯一标识。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	FString LastAccountId;

	/** 最近一次使用的本地玩家呼号。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	FString LastLocalPlayerName;

	/** 最近一次使用的 SaveGame 槽位名。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	FString LastSlotName;

	/** 历史在本机登录过的本地账号名列表（用于后续扩展多账号切换）。 */
	UPROPERTY(BlueprintReadWrite, Category = "FPS|Save")
	TArray<FString> KnownLocalAccounts;
};
