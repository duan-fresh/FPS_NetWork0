// Fill out your copyright notice in the Description page of Project Settings.


#include "Menu.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "MultiplayerSessionsSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "UObject/UnrealType.h"

void UMenu::MenuSetup(int32 NumberOfPublicConnections, FString TypeOfMatch, FString LobbyPath)
{
	PathToLobby = FString::Printf(TEXT("%s?listen"), *LobbyPath);
	NumPublicConnections = NumberOfPublicConnections;
	MatchType = TypeOfMatch;
	AddToViewport();
	SetVisibility(ESlateVisibility::Visible);
	SetIsFocusable(true);

	UWorld* World = GetWorld();
	if (World)
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if (PlayerController)
		{
			FInputModeUIOnly InputModeData;
			InputModeData.SetWidgetToFocus(TakeWidget());
			InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(true);
		}
	}

	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance)
	{
		MultiplayerSessionsSubsystem = GameInstance->GetSubsystem<UMultiplayerSessionsSubsystem>();
	}

	if (MultiplayerSessionsSubsystem)
	{
		MultiplayerSessionsSubsystem->MultiplayerOnCreateSessionComplete.AddDynamic(this, &ThisClass::OnCreateSession);
		MultiplayerSessionsSubsystem->MultiplayerOnFindSessionsComplete.AddUObject(this, &ThisClass::OnFindSessions);
		MultiplayerSessionsSubsystem->MultiplayerOnJoinSessionComplete.AddUObject(this, &ThisClass::OnJoinSession);
		MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.AddDynamic(this, &ThisClass::OnDestroySession);
		MultiplayerSessionsSubsystem->MultiplayerOnStartSessionComplete.AddDynamic(this, &ThisClass::OnStartSession);
	}

	SyncPlayerNameFromProfile();
}

bool UMenu::Initialize()
{
	if (!Super::Initialize())
	{
		return false;
	}

	if (HostButton)
	{
		HostButton->OnClicked.AddDynamic(this, &ThisClass::HostButtonClicked);
	}
	if (JoinButton)
	{
		JoinButton->OnClicked.AddDynamic(this, &ThisClass::JoinButtonClicked);
	}
	if (PlayerName)
	{
		PlayerName->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandlePlayerNameCommitted);
	}

	return true;
}

void UMenu::NativeConstruct()
{
	Super::NativeConstruct();
	SyncPlayerNameFromProfile();
}

void UMenu::SyncPlayerNameFromProfile()
{
	if (!IsValid(PlayerName))
	{
		return;
	}

	FString ResolvedName;
	if (UGameInstance* GI = GetGameInstance())
	{
		// 通过反射读取主模块 UFPSGameInstance::GetLocalPlayerName，保持插件零模块反向依赖
		if (UFunction* GetNameFn = GI->FindFunction(TEXT("GetLocalPlayerName")))
		{
			struct FGetLocalNameParams
			{
				FString ReturnValue;
			};
			FGetLocalNameParams Params;
			GI->ProcessEvent(GetNameFn, &Params);
			ResolvedName = Params.ReturnValue;
		}
	}

	if (ResolvedName.IsEmpty())
	{
		if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
		{
			if (IOnlineIdentityPtr Identity = OSS->GetIdentityInterface(); Identity.IsValid())
			{
				ResolvedName = Identity->GetPlayerNickname(0);
			}
		}
	}

	ResolvedName.TrimStartAndEndInline();
	if (!ResolvedName.IsEmpty() && !ResolvedName.Equals(TEXT("Name"), ESearchCase::IgnoreCase))
	{
		PlayerName->SetText(FText::FromString(ResolvedName));
	}
}

void UMenu::CommitPlayerNameToProfile(const FString& InName)
{
	FString Trimmed = InName;
	Trimmed.TrimStartAndEndInline();
	if (Trimmed.IsEmpty() || Trimmed.Equals(TEXT("Name"), ESearchCase::IgnoreCase))
	{
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UFunction* SetNameFn = GI->FindFunction(TEXT("SetLocalPlayerName")))
		{
			struct FSetLocalNameParams
			{
				FString InName;
			};
			FSetLocalNameParams Params;
			Params.InName = Trimmed;
			GI->ProcessEvent(SetNameFn, &Params);
		}
	}
}

void UMenu::HandlePlayerNameCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter || CommitMethod == ETextCommit::OnUserMovedFocus)
	{
		CommitPlayerNameToProfile(Text.ToString());
	}
}

void UMenu::NativeDestruct()
{
	MenuTearDown();
	Super::NativeDestruct();
}

void UMenu::OnCreateSession(bool bWasSuccessful)
{
	if (bWasSuccessful)
	{
		UWorld* World = GetWorld();
		if (World)
		{
			World->ServerTravel(PathToLobby);
		}
	}
	else
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				15.f,
				FColor::Red,
				FString(TEXT("Failed to create session!"))
			);
		}
		HostButton->SetIsEnabled(true);
	}
}

void UMenu::OnFindSessions(const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful)
{
	if (MultiplayerSessionsSubsystem == nullptr)
	{
		return;
	}

	for (auto Result : SessionResults)
	{
		FString SettingsValue;
		Result.Session.SessionSettings.Get(FName("MatchType"), SettingsValue);
		if (SettingsValue == MatchType)
		{
			MultiplayerSessionsSubsystem->JoinSession(Result);
			return;
		}
	}
	if (!bWasSuccessful || SessionResults.Num() == 0)
	{
		JoinButton->SetIsEnabled(true);
	}
}

void UMenu::OnJoinSession(EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
	if (Subsystem)
	{
		IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
		if (SessionInterface.IsValid())
		{
			FString Address;
			SessionInterface->GetResolvedConnectString(NAME_GameSession, Address);

			APlayerController* PlayerController = GetGameInstance()->GetFirstLocalPlayerController();
			if (PlayerController)
			{
				PlayerController->ClientTravel(Address, ETravelType::TRAVEL_Absolute);
			}
		}
	}
}

void UMenu::OnDestroySession(bool bWasSuccessful)
{
	/**
	* 如果 DestroySession 失败，bCreateSessionOnDestroy 不会被重置，重试也不会发生，而
	UMenu::OnDestroySession（Menu.cpp:144-146）是空实现 —— 于是 Host
	按钮会永久禁用、屏幕上什么都不显示。这是同一段代码的另一个死胡同。
	 */
	if (!bWasSuccessful && HostButton)
	{
		HostButton->SetIsEnabled(true);
	}
}

void UMenu::OnStartSession(bool bWasSuccessful)
{
}

void UMenu::HostButtonClicked()
{
	if (IsValid(PlayerName))
	{
		CommitPlayerNameToProfile(PlayerName->GetText().ToString());
	}

	HostButton->SetIsEnabled(false);
	if (MultiplayerSessionsSubsystem)
	{
		MultiplayerSessionsSubsystem->CreateSession(NumPublicConnections, MatchType);
	}
}

void UMenu::JoinButtonClicked()
{
	if (IsValid(PlayerName))
	{
		CommitPlayerNameToProfile(PlayerName->GetText().ToString());
	}

	JoinButton->SetIsEnabled(false);
	if (MultiplayerSessionsSubsystem)
	{
		MultiplayerSessionsSubsystem->FindSessions(10000, MatchType);
	}
}

void UMenu::MenuTearDown()
{
	RemoveFromParent();
	UWorld* World = GetWorld();
	if (World)
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if (PlayerController)
		{
			FInputModeGameOnly InputModeData;
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(false);
		}
	}
}
