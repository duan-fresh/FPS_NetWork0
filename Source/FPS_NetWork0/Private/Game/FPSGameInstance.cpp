#include "Game/FPSGameInstance.h"

#include "Data/FPSPlayerSaveGame.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "OnlineSubsystem.h"

#pragma region InternalHelpers

namespace
{
	/** 玩家呼号允许保留的最大字符长度。 */
	constexpr int32 MaxPlayerNameLength = 20;

	/** 过滤首尾空白并裁剪呼号长度。 */
	FString NormalizePlayerName(const FString& InRawName)
	{
		FString Normalized = InRawName;
		Normalized.TrimStartAndEndInline();
		return Normalized.Left(MaxPlayerNameLength);
	}
}

#pragma endregion InternalHelpers

#pragma region Lifecycle

void UFPSGameInstance::Init()
{
	Super::Init();
	// 必须早于任何 PlayerState 与大厅菜单的构造，确保首帧即可读取 Steam/本地持久化档案
	LoadProfile();
}

void UFPSGameInstance::Shutdown()
{
	SaveProfileNow();
	Super::Shutdown();
}

#pragma endregion Lifecycle

#pragma region PublicInterface

void UFPSGameInstance::SetLocalPlayerName(const FString& InName)
{
	const FString CleanName = NormalizePlayerName(InName);
	if (!IsValidCustomPlayerName(CleanName))
	{
		return;
	}

	if (!Profile)
	{
		LoadProfile();
	}
	if (!Profile)
	{
		return;
	}

	// 离线本地模式下，修改呼号等价于登录或切换至对应本地账号存档槽，保证不同玩家各自记忆战绩
	if (!bIsSteamLoggedIn && !Profile->PlayerName.Equals(CleanName, ESearchCase::CaseSensitive))
	{
		LoginOrSwitchProfile(CleanName);
		return;
	}

	Profile->PlayerName = CleanName;
	Profile->LastLoginUtc = FDateTime::UtcNow().ToIso8601();
	SaveProfileNow();
	OnProfileUpdated.Broadcast(Profile);
}

FString UFPSGameInstance::GetLocalPlayerName() const
{
	return Profile ? Profile->PlayerName : FString();
}

bool UFPSGameInstance::LoginOrSwitchProfile(const FString& InAccountName)
{
	const FString CleanName = NormalizePlayerName(InAccountName);
	if (!IsValidCustomPlayerName(CleanName))
	{
		return false;
	}

	// Steam 登录态下以 SteamID64 为权威槽位键，仅更新局内呼号而不拆分存档槽
	if (bIsSteamLoggedIn && Profile)
	{
		Profile->PlayerName = CleanName;
		Profile->LastLoginUtc = FDateTime::UtcNow().ToIso8601();
		SaveProfileNow();
		OnProfileUpdated.Broadcast(Profile);
		return true;
	}

	// 切走前先将旧账号内存战绩安全写盘
	if (Profile)
	{
		SaveProfileNow();
	}

	LoadAccountIndex();
	const FString SlotKey = SanitizeSlotKey(CleanName);
	const FString NewSlotName = FString::Printf(TEXT("FPSProfile_Local_%s"), *SlotKey);
	const FString NewAccountId = FString::Printf(TEXT("LOCAL_%s"), *SlotKey);

	LoadOrCreateProfileForSlot(NewSlotName, NewAccountId, TEXT("LOCAL"), CleanName, FString());
	if (!Profile)
	{
		return false;
	}

	Profile->PlayerName = CleanName;
	Profile->LastLoginUtc = FDateTime::UtcNow().ToIso8601();
	SaveProfileNow();
	OnProfileUpdated.Broadcast(Profile);
	return true;
}

FString UFPSGameInstance::GetAccountId() const
{
	return Profile ? Profile->AccountId : FString();
}

FString UFPSGameInstance::GetSteamDisplayName() const
{
	return Profile ? Profile->SteamDisplayName : FString();
}

FString UFPSGameInstance::GetLoginProviderLabel() const
{
	if (!Profile)
	{
		return TEXT("账号未初始化");
	}

	if (bIsSteamLoggedIn)
	{
		const FString DisplaySteam = !Profile->SteamDisplayName.IsEmpty()
			? Profile->SteamDisplayName
			: Profile->PlayerName;
		return FString::Printf(TEXT("Steam 已登录 · %s"), *DisplaySteam);
	}

	return FString::Printf(TEXT("本地持久档案 · %s"), *Profile->PlayerName);
}

#pragma endregion PublicInterface

#pragma region HandleProfile

void UFPSGameInstance::LoadProfile()
{
	LoadAccountIndex();

	FString SteamId;
	FString SteamNickname;
	if (TryResolveSteamIdentity(SteamId, SteamNickname))
	{
		bIsSteamLoggedIn = true;
		const FString SlotKey = SanitizeSlotKey(SteamId);
		const FString SteamSlotName = FString::Printf(TEXT("FPSProfile_Steam_%s"), *SlotKey);
		const FString FallbackName = IsValidCustomPlayerName(SteamNickname) ? NormalizePlayerName(SteamNickname) : TEXT("SteamPlayer");

		LoadOrCreateProfileForSlot(SteamSlotName, SteamId, TEXT("STEAM"), FallbackName, SteamNickname);
	}
	else
	{
		bIsSteamLoggedIn = false;

		// 离线/PIE 回退优先级：上次记忆的本地账号 > 在线子系统昵称 > 系统用户名 > 默认呼号
		FString LocalName;
		if (AccountIndex && IsValidCustomPlayerName(AccountIndex->LastLocalPlayerName))
		{
			LocalName = NormalizePlayerName(AccountIndex->LastLocalPlayerName);
		}
		if (LocalName.IsEmpty())
		{
			if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
			{
				if (IOnlineIdentityPtr Identity = OSS->GetIdentityInterface(); Identity.IsValid())
				{
					const FString OssNick = NormalizePlayerName(Identity->GetPlayerNickname(0));
					if (IsValidCustomPlayerName(OssNick) && !OssNick.Equals(TEXT("Player"), ESearchCase::IgnoreCase))
					{
						LocalName = OssNick;
					}
				}
			}
		}
		if (LocalName.IsEmpty())
		{
			const FString OsUser = NormalizePlayerName(FPlatformProcess::UserName());
			LocalName = IsValidCustomPlayerName(OsUser) ? OsUser : TEXT("Operator");
		}

		const FString SlotKey = SanitizeSlotKey(LocalName);
		const FString LocalSlotName = FString::Printf(TEXT("FPSProfile_Local_%s"), *SlotKey);
		const FString LocalAccountId = FString::Printf(TEXT("LOCAL_%s"), *SlotKey);

		LoadOrCreateProfileForSlot(LocalSlotName, LocalAccountId, TEXT("LOCAL"), LocalName, FString());
	}

	if (Profile)
	{
		Profile->LastLoginUtc = FDateTime::UtcNow().ToIso8601();
		SaveProfileNow();
		OnProfileUpdated.Broadcast(Profile);
	}
}

void UFPSGameInstance::UpdateProfileProgress(const FString& InPlayerName, int32 KillsInMatch, int32 BestStreak)
{
	if (!Profile)
	{
		LoadProfile();
	}
	if (!Profile)
	{
		return;
	}

	bool bChanged = false;
	const FString CleanName = NormalizePlayerName(InPlayerName);
	if (IsValidCustomPlayerName(CleanName) && Profile->PlayerName != CleanName)
	{
		Profile->PlayerName = CleanName;
		bChanged = true;
	}

	if (KillsInMatch > Profile->HighestKillsInMatch)
	{
		Profile->HighestKillsInMatch = KillsInMatch;
		bChanged = true;
	}
	if (BestStreak > Profile->HighestKillStreak)
	{
		Profile->HighestKillStreak = BestStreak;
		bChanged = true;
	}

	// 新纪录诞生或名字刷新时立即落盘，避免编辑器直接 Stop PIE 导致数据丢失
	if (bChanged)
	{
		SaveProfileNow();
		OnProfileUpdated.Broadcast(Profile);
	}
}

void UFPSGameInstance::SaveProfileNow()
{
	if (!Profile)
	{
		return;
	}

	if (ActiveProfileSlotName.IsEmpty())
	{
		ActiveProfileSlotName = LegacyProfileSlotName;
	}

	UGameplayStatics::SaveGameToSlot(Profile, ActiveProfileSlotName, 0);
	SaveAccountIndex();
}

void UFPSGameInstance::SaveMatchResult(const FString& InPlayerName, int32 KillsInMatch, int32 BestStreak, bool bWon)
{
	UpdateProfileProgress(InPlayerName, KillsInMatch, BestStreak);

	if (!Profile)
	{
		return;
	}

	Profile->TotalKills += FMath::Max(0, KillsInMatch);
	++Profile->MatchesPlayed;
	if (bWon)
	{
		++Profile->Wins;
	}
	Profile->LastLoginUtc = FDateTime::UtcNow().ToIso8601();
	SaveProfileNow();
	OnProfileUpdated.Broadcast(Profile);
}

#pragma endregion HandleProfile

#pragma region Utilities

bool UFPSGameInstance::TryResolveSteamIdentity(FString& OutSteamId, FString& OutSteamNickname) const
{
	IOnlineSubsystem* OSS = IOnlineSubsystem::Get(STEAM_SUBSYSTEM);
	if (!OSS)
	{
		OSS = IOnlineSubsystem::Get();
	}
	if (!OSS || OSS->GetSubsystemName() != STEAM_SUBSYSTEM)
	{
		return false;
	}

	IOnlineIdentityPtr Identity = OSS->GetIdentityInterface();
	if (!Identity.IsValid())
	{
		return false;
	}

	const TSharedPtr<const FUniqueNetId> UniqueId = Identity->GetUniquePlayerId(0);
	if (!UniqueId.IsValid() || !UniqueId->IsValid())
	{
		return false;
	}

	const FString RawId = UniqueId->ToString();
	if (RawId.IsEmpty())
	{
		return false;
	}

	OutSteamId = RawId;
	OutSteamNickname = Identity->GetPlayerNickname(0);
	return true;
}

void UFPSGameInstance::LoadAccountIndex()
{
	if (UGameplayStatics::DoesSaveGameExist(AccountIndexSlotName, 0))
	{
		AccountIndex = Cast<UFPSAccountIndexSaveGame>(UGameplayStatics::LoadGameFromSlot(AccountIndexSlotName, 0));
	}

	if (!AccountIndex)
	{
		AccountIndex = Cast<UFPSAccountIndexSaveGame>(UGameplayStatics::CreateSaveGameObject(UFPSAccountIndexSaveGame::StaticClass()));
	}
}

void UFPSGameInstance::SaveAccountIndex()
{
	if (!AccountIndex || !Profile)
	{
		return;
	}

	AccountIndex->LastAccountId = Profile->AccountId;
	AccountIndex->LastSlotName = ActiveProfileSlotName;

	if (!bIsSteamLoggedIn && IsValidCustomPlayerName(Profile->PlayerName))
	{
		AccountIndex->LastLocalPlayerName = Profile->PlayerName;
		AccountIndex->KnownLocalAccounts.AddUnique(Profile->PlayerName);
	}

	UGameplayStatics::SaveGameToSlot(AccountIndex, AccountIndexSlotName, 0);
}

void UFPSGameInstance::LoadOrCreateProfileForSlot(
	const FString& InSlotName,
	const FString& InAccountId,
	const FString& InProvider,
	const FString& InDefaultName,
	const FString& InSteamDisplayName)
{
	ActiveProfileSlotName = InSlotName;
	Profile = nullptr;

	if (UGameplayStatics::DoesSaveGameExist(ActiveProfileSlotName, 0))
	{
		Profile = Cast<UFPSPlayerSaveGame>(UGameplayStatics::LoadGameFromSlot(ActiveProfileSlotName, 0));
	}

	if (!Profile)
	{
		Profile = Cast<UFPSPlayerSaveGame>(UGameplayStatics::CreateSaveGameObject(UFPSPlayerSaveGame::StaticClass()));

		// 首次为该账号创建分槽档案时，若磁盘仍存在旧版单槽 PlayerProfile 存档则自动继承历史战绩
		if (Profile && ActiveProfileSlotName != LegacyProfileSlotName && UGameplayStatics::DoesSaveGameExist(LegacyProfileSlotName, 0))
		{
			if (const UFPSPlayerSaveGame* LegacyProfile = Cast<UFPSPlayerSaveGame>(UGameplayStatics::LoadGameFromSlot(LegacyProfileSlotName, 0)))
			{
				Profile->HighestKillsInMatch = LegacyProfile->HighestKillsInMatch;
				Profile->HighestKillStreak = LegacyProfile->HighestKillStreak;
				Profile->Wins = LegacyProfile->Wins;
				Profile->TotalKills = LegacyProfile->TotalKills;
				Profile->MatchesPlayed = LegacyProfile->MatchesPlayed;
				if (!bIsSteamLoggedIn && IsValidCustomPlayerName(LegacyProfile->PlayerName))
				{
					Profile->PlayerName = NormalizePlayerName(LegacyProfile->PlayerName);
				}
			}
		}
	}

	if (!Profile)
	{
		return;
	}

	Profile->AccountId = InAccountId;
	Profile->LoginProvider = InProvider;
	if (!InSteamDisplayName.IsEmpty())
	{
		Profile->SteamDisplayName = InSteamDisplayName;
	}

	if (!IsValidCustomPlayerName(Profile->PlayerName))
	{
		Profile->PlayerName = InDefaultName;
	}
}

bool UFPSGameInstance::IsValidCustomPlayerName(const FString& InName)
{
	FString Trimmed = InName;
	Trimmed.TrimStartAndEndInline();
	if (Trimmed.IsEmpty())
	{
		return false;
	}

	// 过滤旧大厅输入框遗留的硬编码占位字样 "Name"
	return !Trimmed.Equals(TEXT("Name"), ESearchCase::IgnoreCase);
}

FString UFPSGameInstance::SanitizeSlotKey(const FString& InRawKey)
{
	FString Result;
	Result.Reserve(InRawKey.Len());

	for (const TCHAR Ch : InRawKey)
	{
		if (FChar::IsAlnum(Ch) || Ch == TEXT('_') || Ch == TEXT('-'))
		{
			Result.AppendChar(Ch);
		}
		else
		{
			// 对中文或特殊符号做确定性十六进制编码，避免 Windows 文件名非法字符或不同中文名冲突
			Result.Append(FString::Printf(TEXT("_%04X"), static_cast<uint32>(Ch)));
		}
	}

	if (Result.IsEmpty())
	{
		return TEXT("Default");
	}
	return Result.Left(48);
}

#pragma endregion Utilities
