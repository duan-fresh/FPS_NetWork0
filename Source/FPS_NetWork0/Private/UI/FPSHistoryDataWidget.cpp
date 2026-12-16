#include "UI/FPSHistoryDataWidget.h"

#include "Components/TextBlock.h"
#include "Data/FPSPlayerSaveGame.h"
#include "Game/FPSGameInstance.h"

#pragma region Lifecycle

void UFPSHistoryDataWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UFPSGameInstance* GI = GetGameInstance<UFPSGameInstance>())
	{
		GI->OnProfileUpdated.AddUniqueDynamic(this, &ThisClass::HandleProfileUpdated);
	}

	RefreshProfileDisplay();
}

void UFPSHistoryDataWidget::NativeDestruct()
{
	if (UFPSGameInstance* GI = GetGameInstance<UFPSGameInstance>())
	{
		GI->OnProfileUpdated.RemoveDynamic(this, &ThisClass::HandleProfileUpdated);
	}

	Super::NativeDestruct();
}

#pragma endregion Lifecycle

#pragma region PublicInterface

void UFPSHistoryDataWidget::RefreshProfileDisplay()
{
	UFPSGameInstance* GI = GetGameInstance<UFPSGameInstance>();
	if (!IsValid(GI))
	{
		return;
	}

	const UFPSPlayerSaveGame* Profile = GI->GetProfile();
	if (!IsValid(Profile))
	{
		return;
	}

	if (IsValid(LoginStatusText))
	{
		LoginStatusText->SetText(FText::FromString(GI->GetLoginProviderLabel()));
		const FLinearColor BadgeColor = GI->IsSteamLoggedIn()
			? FLinearColor(0.28f, 0.96f, 0.62f, 1.0f)
			: FLinearColor(0.35f, 0.88f, 1.0f, 0.95f);
		LoginStatusText->SetColorAndOpacity(FSlateColor(BadgeColor));
	}

	if (IsValid(PlayerName))
	{
		PlayerName->SetText(FText::FromString(Profile->PlayerName));
	}

	if (IsValid(HighestKills))
	{
		HighestKills->SetText(FText::AsNumber(Profile->HighestKillsInMatch));
	}

	if (IsValid(HighestStreaks))
	{
		HighestStreaks->SetText(FText::AsNumber(Profile->HighestKillStreak));
	}

	if (IsValid(Wins))
	{
		Wins->SetText(FText::AsNumber(Profile->Wins));
	}
}

#pragma endregion PublicInterface

#pragma region InputAndEvents

void UFPSHistoryDataWidget::HandleProfileUpdated(UFPSPlayerSaveGame* UpdatedProfile)
{
	RefreshProfileDisplay();
}

#pragma endregion InputAndEvents
