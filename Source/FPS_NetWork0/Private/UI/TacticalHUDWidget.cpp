#include "UI/TacticalHUDWidget.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Combat/CombatComponent.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Health/HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Tags/ShooterGameplayTags.h"
#include "UObject/ConstructorHelpers.h"

#pragma region InternalHelpers

namespace
{
	/** 单个技能卡片固定宽度（单位：px），5 槽位总宽约 434 px，在 720p 下与左下血条及右下弹药卡留足安全间距。 */
	constexpr float AbilitySlotWidth = 82.f;

	/** 单个技能卡片固定高度（单位：px）。 */
	constexpr float AbilitySlotHeight = 78.f;

	/** 构造九宫格贴图画刷；若贴图缺失则自动退化为切角暗色半透明圆角底板。 */
	FSlateBrush MakePanelBrush(UTexture2D* InTexture, const FLinearColor& FallbackTint, float CornerRadius = 6.f)
	{
		FSlateBrush Brush;
		if (IsValid(InTexture))
		{
			Brush.SetResourceObject(InTexture);
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.Margin = FMargin(0.22f);
			Brush.ImageSize = FVector2D(64.f, 64.f);
			Brush.TintColor = FSlateColor(FLinearColor::White);
		}
		else
		{
			Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
			Brush.TintColor = FSlateColor(FallbackTint);
			Brush.OutlineSettings.CornerRadii = FVector4(CornerRadius, CornerRadius, CornerRadius, CornerRadius);
			Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
			Brush.OutlineSettings.Color = FSlateColor(FLinearColor(0.20f, 0.84f, 1.0f, 0.55f));
			Brush.OutlineSettings.Width = 1.f;
		}
		return Brush;
	}

	/** 构造简洁的圆角纯色画刷，用于进度条轨道、强调条与快捷键胶囊。 */
	FSlateBrush MakeRoundedSolidBrush(const FLinearColor& FillColor, float CornerRadius = 2.f)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(FillColor);
		Brush.OutlineSettings.CornerRadii = FVector4(CornerRadius, CornerRadius, CornerRadius, CornerRadius);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		return Brush;
	}
}

#pragma endregion InternalHelpers

#pragma region Lifecycle

UFPSTacticalHUDWidget::UFPSTacticalHUDWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> DashFinder(TEXT("/Game/FPS_NetWork0/UI/Textures/T_UI_Icon_Dash.T_UI_Icon_Dash"));
	if (DashFinder.Succeeded())
	{
		IconDash = DashFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> SurgeFinder(TEXT("/Game/FPS_NetWork0/UI/Textures/T_UI_Icon_ShieldSurge.T_UI_Icon_ShieldSurge"));
	if (SurgeFinder.Succeeded())
	{
		IconShieldSurge = SurgeFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> SmokeFinder(TEXT("/Game/FPS_NetWork0/UI/Textures/T_UI_Icon_Smoke.T_UI_Icon_Smoke"));
	if (SmokeFinder.Succeeded())
	{
		IconSmoke = SmokeFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> EmpFinder(TEXT("/Game/FPS_NetWork0/UI/Textures/T_UI_Icon_EMP.T_UI_Icon_EMP"));
	if (EmpFinder.Succeeded())
	{
		IconEMP = EmpFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> ScanFinder(TEXT("/Game/FPS_NetWork0/UI/Textures/T_UI_Icon_Scan.T_UI_Icon_Scan"));
	if (ScanFinder.Succeeded())
	{
		IconScan = ScanFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> PanelFinder(TEXT("/Game/FPS_NetWork0/UI/Textures/T_UI_Panel_GlassChamfer.T_UI_Panel_GlassChamfer"));
	if (PanelFinder.Succeeded())
	{
		PanelFrameTexture = PanelFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> SlotFinder(TEXT("/Game/FPS_NetWork0/UI/Textures/T_UI_Slot_Frame.T_UI_Slot_Frame"));
	if (SlotFinder.Succeeded())
	{
		SlotFrameTexture = SlotFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> VignetteFinder(TEXT("/Game/FPS_NetWork0/UI/Textures/T_UI_LowHealth_Vignette.T_UI_LowHealth_Vignette"));
	if (VignetteFinder.Succeeded())
	{
		LowHealthVignetteTexture = VignetteFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UFont> OrbitronFinder(TEXT("/Game/UI/Foundation/Fonts/Orbitron.Orbitron"));
	if (OrbitronFinder.Succeeded())
	{
		HUDFontAsset = OrbitronFinder.Object;
	}
}

void UFPSTacticalHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::OnPossessedPawnChanged);
		OnPossessedPawnChanged(nullptr, PC->GetPawn());
	}
}

void UFPSTacticalHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	APlayerController* PC = GetOwningPlayer();
	APawn* LocalPawn = PC ? PC->GetPawn() : nullptr;
	UAbilitySystemComponent* ASC = IsValid(LocalPawn)
		? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(LocalPawn)
		: nullptr;

	UpdateAbilitySlots(InDeltaTime, ASC);
	UpdateStatusPills(InDeltaTime, ASC);
	UpdateLowHealthVignette(InDeltaTime, LocalPawn);

	if (HitmarkerTimer > 0.f)
	{
		HitmarkerTimer = FMath::Max(0.f, HitmarkerTimer - InDeltaTime);
		const float Alpha = FMath::Clamp(HitmarkerTimer / FMath::Max(0.01f, HitmarkerTotalDuration), 0.f, 1.f);
		FLinearColor CurCol = HitmarkerColor;
		CurCol.A = Alpha;

		for (const TWeakObjectPtr<UBorder>& TickBorder : HitmarkerTicks)
		{
			if (UBorder* B = TickBorder.Get())
			{
				B->SetBrushColor(CurCol);
				B->SetVisibility(Alpha > 0.01f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			}
		}
		if (UTextBlock* SubTxt = HitmarkerSubText.Get())
		{
			SubTxt->SetColorAndOpacity(FSlateColor(CurCol));
			SubTxt->SetVisibility(Alpha > 0.01f && !SubTxt->GetText().IsEmpty()
				? ESlateVisibility::HitTestInvisible
				: ESlateVisibility::Collapsed);
		}
	}

	if (NotificationTimer > 0.f)
	{
		NotificationTimer = FMath::Max(0.f, NotificationTimer - InDeltaTime);
		if (UBorder* Banner = NotificationBorder.Get())
		{
			if (NotificationTimer <= 0.f)
			{
				Banner->SetVisibility(ESlateVisibility::Collapsed);
			}
			else
			{
				const float FadeAlpha = FMath::Clamp(NotificationTimer / 0.6f, 0.f, 1.f);
				Banner->SetRenderOpacity(FadeAlpha);
			}
		}
	}
}

TSharedRef<SWidget> UFPSTacticalHUDWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTacticalLayout();
	}
	return Super::RebuildWidget();
}

#pragma endregion Lifecycle

#pragma region PublicInterface

void UFPSTacticalHUDWidget::TriggerHitmarker(bool bHeadShot, bool bShieldHit, bool bShieldBroken, bool bLethal)
{
	HitmarkerTotalDuration = (bLethal || bShieldBroken) ? 0.28f : 0.18f;
	HitmarkerTimer = HitmarkerTotalDuration;

	FString SubLabel;
	if (bLethal)
	{
		HitmarkerColor = FLinearColor(1.0f, 0.24f, 0.20f, 1.0f);
		SubLabel = bHeadShot ? TEXT("HEADSHOT ELIM") : TEXT("ELIMINATED");
	}
	else if (bHeadShot)
	{
		HitmarkerColor = FLinearColor(1.0f, 0.58f, 0.14f, 1.0f);
		SubLabel = TEXT("CRIT");
	}
	else if (bShieldBroken)
	{
		HitmarkerColor = FLinearColor(0.10f, 0.94f, 1.0f, 1.0f);
		SubLabel = TEXT("SHIELD BROKEN");
	}
	else if (bShieldHit)
	{
		HitmarkerColor = FLinearColor(0.28f, 0.82f, 1.0f, 1.0f);
	}
	else
	{
		HitmarkerColor = FLinearColor(0.95f, 0.98f, 1.0f, 1.0f);
	}

	for (const TWeakObjectPtr<UBorder>& TickBorder : HitmarkerTicks)
	{
		if (UBorder* B = TickBorder.Get())
		{
			B->SetBrushColor(HitmarkerColor);
			B->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
	if (UTextBlock* SubTxt = HitmarkerSubText.Get())
	{
		SubTxt->SetText(FText::FromString(SubLabel));
		SubTxt->SetColorAndOpacity(FSlateColor(HitmarkerColor));
		SubTxt->SetVisibility(SubLabel.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UFPSTacticalHUDWidget::ShowNotificationBanner(const FString& Message, float DurationSeconds)
{
	if (UTextBlock* Txt = NotificationText.Get())
	{
		Txt->SetText(FText::FromString(Message));
	}
	if (UBorder* Banner = NotificationBorder.Get())
	{
		Banner->SetRenderOpacity(1.0f);
		Banner->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	NotificationTimer = FMath::Max(0.5f, DurationSeconds);
}

void UFPSTacticalHUDWidget::NotifyScanTargets(int32 TargetCount, float DurationSeconds)
{
	LastScannedTargetCount = TargetCount;
	ScanIndicatorTimer = FMath::Max(0.f, DurationSeconds);
}

#pragma endregion PublicInterface

#pragma region CoreLogic

void UFPSTacticalHUDWidget::BuildTacticalLayout()
{
	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TacticalRootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	// ---------------- 1. 全屏低血量径向红边渐晕 ----------------
	UImage* VignetteImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("LowHealthVignette"));
	if (IsValid(LowHealthVignetteTexture))
	{
		FSlateBrush VignetteBrush;
		VignetteBrush.SetResourceObject(LowHealthVignetteTexture);
		VignetteBrush.DrawAs = ESlateBrushDrawType::Image;
		VignetteImg->SetBrush(VignetteBrush);
	}
	VignetteImg->SetColorAndOpacity(FLinearColor(1.f, 0.14f, 0.14f, 0.f));
	VignetteImg->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* VignetteSlot = RootCanvas->AddChildToCanvas(VignetteImg);
	VignetteSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	VignetteSlot->SetOffsets(FMargin(0.f));
	LowHealthVignetteImage = VignetteImg;

	// ---------------- 2. 顶部赛事横幅（定位在 WBP_LeaderBoard 正下方 Y=98，彻底无遮挡） ----------------
	UBorder* TopBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("NotificationBanner"));
	TopBanner->SetBrush(MakePanelBrush(PanelFrameTexture, FLinearColor(0.03f, 0.08f, 0.14f, 0.90f), 6.f));
	TopBanner->SetPadding(FMargin(26.f, 10.f));
	TopBanner->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* TopSlot = RootCanvas->AddChildToCanvas(TopBanner);
	TopSlot->SetAnchors(FAnchors(0.5f, 0.0f, 0.5f, 0.0f));
	TopSlot->SetAlignment(FVector2D(0.5f, 0.f));
	TopSlot->SetPosition(FVector2D(0.f, 98.f));
	TopSlot->SetAutoSize(true);

	UTextBlock* TopTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NotificationText"));
	TopTxt->SetFont(BuildFont(14, /*bUseSciFiLatin=*/false, /*bBold=*/true));
	TopTxt->SetColorAndOpacity(FSlateColor(FLinearColor(0.32f, 0.94f, 1.0f, 1.0f)));
	TopTxt->SetJustification(ETextJustify::Center);
	TopBanner->AddChild(TopTxt);
	NotificationBorder = TopBanner;
	NotificationText = TopTxt;

	// ---------------- 3. 屏幕中心命中反馈交叉叉 ----------------
	HitmarkerTicks.Reset();
	const FVector2D TickOffsets[4] = {
		FVector2D(-13.f, -13.f),
		FVector2D(13.f, -13.f),
		FVector2D(-13.f, 13.f),
		FVector2D(13.f, 13.f)
	};
	const float TickAngles[4] = { 45.f, -45.f, -45.f, 45.f };
	for (int32 i = 0; i < 4; ++i)
	{
		UBorder* Tick = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("HitTick_%d"), i));
		Tick->SetBrushColor(FLinearColor::White);
		Tick->SetRenderTransformAngle(TickAngles[i]);
		Tick->SetVisibility(ESlateVisibility::Collapsed);
		UCanvasPanelSlot* TickSlot = RootCanvas->AddChildToCanvas(Tick);
		TickSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		TickSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		TickSlot->SetPosition(TickOffsets[i]);
		TickSlot->SetSize(FVector2D(11.f, 2.5f));
		HitmarkerTicks.Add(Tick);
	}

	UTextBlock* SubTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HitmarkerSubText"));
	SubTxt->SetFont(BuildFont(11, /*bUseSciFiLatin=*/true, /*bBold=*/true));
	SubTxt->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* SubSlot = RootCanvas->AddChildToCanvas(SubTxt);
	SubSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	SubSlot->SetAlignment(FVector2D(0.5f, 0.f));
	SubSlot->SetPosition(FVector2D(0.f, 52.f));
	SubSlot->SetAutoSize(true);
	HitmarkerSubText = SubTxt;

	// ---------------- 4. 底部居中状态胶囊 + 5 槽位玻璃拟态技能冷却栏 ----------------
	UVerticalBox* BottomContainer = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BottomHUDContainer"));
	UCanvasPanelSlot* BottomSlot = RootCanvas->AddChildToCanvas(BottomContainer);
	BottomSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
	BottomSlot->SetAlignment(FVector2D(0.5f, 1.0f));
	BottomSlot->SetPosition(FVector2D(0.f, -28.f));
	BottomSlot->SetAutoSize(true);

	UBorder* StatusPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ActiveStatusPill"));
	StatusPill->SetBrush(MakeRoundedSolidBrush(FLinearColor(0.04f, 0.10f, 0.16f, 0.88f), 4.f));
	StatusPill->SetPadding(FMargin(16.f, 5.f));
	StatusPill->SetVisibility(ESlateVisibility::Collapsed);
	UVerticalBoxSlot* PillVSlot = BottomContainer->AddChildToVerticalBox(StatusPill);
	PillVSlot->SetHorizontalAlignment(HAlign_Center);
	PillVSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));

	UTextBlock* StatusTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ActiveStatusText"));
	StatusTxt->SetFont(BuildFont(11, /*bUseSciFiLatin=*/true, /*bBold=*/true));
	StatusPill->AddChild(StatusTxt);
	ActiveStatusBorder = StatusPill;
	ActiveStatusText = StatusTxt;

	UHorizontalBox* AbilityRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("AbilityCooldownRow"));
	UVerticalBoxSlot* RowVSlot = BottomContainer->AddChildToVerticalBox(AbilityRow);
	RowVSlot->SetHorizontalAlignment(HAlign_Center);

	AbilitySlots.Reset();
	CreateAbilitySlot(AbilityRow, TEXT("Q"), TEXT("DASH"), FPSTags::TAG_Cooldown_Dash.GetTag(), FLinearColor(0.16f, 0.90f, 1.0f, 1.0f), IconDash);
	CreateAbilitySlot(AbilityRow, TEXT("F"), TEXT("SURGE"), FPSTags::TAG_Cooldown_ShieldSurge.GetTag(), FLinearColor(0.24f, 0.72f, 1.0f, 1.0f), IconShieldSurge);
	CreateAbilitySlot(AbilityRow, TEXT("G"), TEXT("SMOKE"), FPSTags::TAG_Cooldown_Smoke.GetTag(), FLinearColor(0.76f, 0.86f, 0.94f, 1.0f), IconSmoke);
	CreateAbilitySlot(AbilityRow, TEXT("C"), TEXT("EMP"), FPSTags::TAG_Cooldown_EMP.GetTag(), FLinearColor(1.0f, 0.60f, 0.16f, 1.0f), IconEMP);
	CreateAbilitySlot(AbilityRow, TEXT("X"), TEXT("SCAN"), FPSTags::TAG_Cooldown_TacticalScan.GetTag(), FLinearColor(0.22f, 0.96f, 0.66f, 1.0f), IconScan);
}

void UFPSTacticalHUDWidget::CreateAbilitySlot(
	UHorizontalBox* ParentBox,
	const FString& KeyLabel,
	const FString& NameLabel,
	const FGameplayTag& CooldownTag,
	const FLinearColor& AccentColor,
	UTexture2D* IconTexture)
{
	USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("SlotSize_%s"), *NameLabel));
	CardSize->SetWidthOverride(AbilitySlotWidth);
	CardSize->SetHeightOverride(AbilitySlotHeight);
	UHorizontalBoxSlot* CardHSlot = ParentBox->AddChildToHorizontalBox(CardSize);
	CardHSlot->SetPadding(FMargin(3.f, 0.f));

	UOverlay* CardOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	CardSize->AddChild(CardOverlay);

	UBackgroundBlur* CardBlur = WidgetTree->ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass());
	CardBlur->SetBlurStrength(8.f);
	CardBlur->SetCornerRadius(FVector4(5.f, 5.f, 5.f, 5.f));
	if (UOverlaySlot* BlurSlot = CardOverlay->AddChildToOverlay(CardBlur))
	{
		BlurSlot->SetHorizontalAlignment(HAlign_Fill);
		BlurSlot->SetVerticalAlignment(VAlign_Fill);
	}

	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("Slot_%s"), *NameLabel));
	Frame->SetBrush(MakePanelBrush(SlotFrameTexture, FLinearColor(0.04f, 0.08f, 0.14f, 0.90f), 5.f));
	Frame->SetPadding(FMargin(6.f, 4.f, 6.f, 5.f));
	if (UOverlaySlot* FrameSlot = CardOverlay->AddChildToOverlay(Frame))
	{
		FrameSlot->SetHorizontalAlignment(HAlign_Fill);
		FrameSlot->SetVerticalAlignment(VAlign_Fill);
	}

	UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Frame->AddChild(VBox);

	// 顶部 3px 技能主色强调条
	USizeBox* AccentSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	AccentSize->SetHeightOverride(3.f);
	UBorder* AccentBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	AccentBar->SetBrush(MakeRoundedSolidBrush(AccentColor, 1.5f));
	AccentSize->AddChild(AccentBar);
	if (UVerticalBoxSlot* AccentVSlot = VBox->AddChildToVerticalBox(AccentSize))
	{
		AccentVSlot->SetHorizontalAlignment(HAlign_Fill);
		AccentVSlot->SetPadding(FMargin(2.f, 0.f, 2.f, 4.f));
	}

	// 中部矢量技能图标 + 快捷键角标
	UOverlay* IconArea = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	if (UVerticalBoxSlot* IconAreaSlot = VBox->AddChildToVerticalBox(IconArea))
	{
		IconAreaSlot->SetHorizontalAlignment(HAlign_Fill);
		IconAreaSlot->SetVerticalAlignment(VAlign_Fill);
		IconAreaSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	UImage* IconImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (IsValid(IconTexture))
	{
		FSlateBrush IconBrush;
		IconBrush.SetResourceObject(IconTexture);
		IconBrush.DrawAs = ESlateBrushDrawType::Image;
		IconBrush.ImageSize = FVector2D(28.f, 28.f);
		IconImg->SetBrush(IconBrush);
	}
	IconImg->SetColorAndOpacity(AccentColor);
	if (UOverlaySlot* ImgSlot = IconArea->AddChildToOverlay(IconImg))
	{
		ImgSlot->SetHorizontalAlignment(HAlign_Center);
		ImgSlot->SetVerticalAlignment(VAlign_Center);
	}

	UBorder* KeyPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	KeyPill->SetBrush(MakeRoundedSolidBrush(FLinearColor(0.02f, 0.05f, 0.09f, 0.85f), 2.f));
	KeyPill->SetPadding(FMargin(4.f, 1.f));
	UTextBlock* KeyTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	KeyTxt->SetText(FText::FromString(KeyLabel));
	KeyTxt->SetFont(BuildFont(9, /*bUseSciFiLatin=*/true, /*bBold=*/true));
	KeyTxt->SetColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.97f, 1.0f, 0.95f)));
	KeyPill->AddChild(KeyTxt);
	if (UOverlaySlot* KeySlot = IconArea->AddChildToOverlay(KeyPill))
	{
		KeySlot->SetHorizontalAlignment(HAlign_Left);
		KeySlot->SetVerticalAlignment(VAlign_Top);
	}

	// 底部细冷却进度条
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BarSize->SetHeightOverride(4.f);
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	Bar->SetPercent(1.0f);
	Bar->SetFillColorAndOpacity(AccentColor);
	FProgressBarStyle BarStyle = Bar->GetWidgetStyle();
	BarStyle.BackgroundImage = MakeRoundedSolidBrush(FLinearColor(0.05f, 0.09f, 0.14f, 0.90f), 2.f);
	BarStyle.FillImage = MakeRoundedSolidBrush(FLinearColor::White, 2.f);
	Bar->SetWidgetStyle(BarStyle);
	BarSize->AddChild(Bar);
	if (UVerticalBoxSlot* BarSlot = VBox->AddChildToVerticalBox(BarSize))
	{
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
		BarSlot->SetPadding(FMargin(0.f, 3.f, 0.f, 2.f));
	}

	// 底部技能状态/冷却倒计时
	UTextBlock* StateTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	StateTxt->SetText(FText::FromString(NameLabel));
	StateTxt->SetFont(BuildFont(8, /*bUseSciFiLatin=*/true, /*bBold=*/true));
	StateTxt->SetJustification(ETextJustify::Center);
	StateTxt->SetColorAndOpacity(FSlateColor(AccentColor));
	if (UVerticalBoxSlot* StateSlot = VBox->AddChildToVerticalBox(StateTxt))
	{
		StateSlot->SetHorizontalAlignment(HAlign_Center);
	}

	FAbilitySlotView SlotView;
	SlotView.KeyLabel = KeyLabel;
	SlotView.NameLabel = NameLabel;
	SlotView.CooldownTag = CooldownTag;
	SlotView.AccentColor = AccentColor;
	SlotView.SlotBorder = Frame;
	SlotView.TopAccentBar = AccentBar;
	SlotView.IconImage = IconImg;
	SlotView.CooldownProgress = Bar;
	SlotView.StatusText = StateTxt;
	AbilitySlots.Add(SlotView);
}

void UFPSTacticalHUDWidget::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (UCombatComponent* PrevCombat = BoundCombatComponent.Get())
	{
		PrevCombat->OnLocalHitFeedback.RemoveDynamic(this, &ThisClass::HandleLocalHitFeedback);
	}
	BoundCombatComponent = nullptr;

	if (UCombatComponent* NewCombat = UCombatComponent::FindCombatComponent(NewPawn))
	{
		BoundCombatComponent = NewCombat;
		NewCombat->OnLocalHitFeedback.AddUniqueDynamic(this, &ThisClass::HandleLocalHitFeedback);
	}
}

void UFPSTacticalHUDWidget::HandleLocalHitFeedback(bool bHeadShot, bool bShieldHit, bool bShieldBroken, bool bLethal)
{
	TriggerHitmarker(bHeadShot, bShieldHit, bShieldBroken, bLethal);
}

void UFPSTacticalHUDWidget::UpdateAbilitySlots(float DeltaTime, UAbilitySystemComponent* ASC)
{
	for (FAbilitySlotView& SlotView : AbilitySlots)
	{
		float Remaining = 0.f;
		float TotalDuration = 0.f;

		if (IsValid(ASC) && SlotView.CooldownTag.IsValid())
		{
			FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(
				FGameplayTagContainer(SlotView.CooldownTag));
			const TArray<TPair<float, float>> Times = ASC->GetActiveEffectsTimeRemainingAndDuration(Query);
			for (const TPair<float, float>& Pair : Times)
			{
				if (Pair.Key > Remaining)
				{
					Remaining = Pair.Key;
					TotalDuration = Pair.Value;
				}
			}
		}

		const bool bOnCooldown = (Remaining > 0.05f);
		if (SlotView.bWasOnCooldown && !bOnCooldown)
		{
			SlotView.ReadyFlashTimer = 0.55f;
			if (IsValid(AbilityReadySound))
			{
				UGameplayStatics::PlaySound2D(this, AbilityReadySound, 0.65f);
			}
		}
		SlotView.bWasOnCooldown = bOnCooldown;

		if (SlotView.ReadyFlashTimer > 0.f)
		{
			SlotView.ReadyFlashTimer = FMath::Max(0.f, SlotView.ReadyFlashTimer - DeltaTime);
		}

		if (UProgressBar* Bar = SlotView.CooldownProgress.Get())
		{
			const float Pct = bOnCooldown && TotalDuration > 0.05f
				? FMath::Clamp(1.0f - (Remaining / TotalDuration), 0.f, 1.f)
				: 1.0f;
			Bar->SetPercent(Pct);
			Bar->SetFillColorAndOpacity(bOnCooldown
				? FLinearColor(0.32f, 0.40f, 0.48f, 0.85f)
				: SlotView.AccentColor);
		}

		if (UImage* IconImg = SlotView.IconImage.Get())
		{
			FLinearColor IconCol = bOnCooldown
				? FLinearColor(0.45f, 0.52f, 0.60f, 0.55f)
				: SlotView.AccentColor;
			IconImg->SetColorAndOpacity(IconCol);
		}

		if (UBorder* TopBar = SlotView.TopAccentBar.Get())
		{
			FLinearColor BarCol = bOnCooldown
				? FLinearColor(0.24f, 0.30f, 0.36f, 0.60f)
				: SlotView.AccentColor;
			TopBar->SetBrushColor(BarCol);
		}

		if (UTextBlock* StatusTxt = SlotView.StatusText.Get())
		{
			if (bOnCooldown)
			{
				StatusTxt->SetText(FText::FromString(FString::Printf(TEXT("%.1fs"), Remaining)));
				StatusTxt->SetColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.88f, 0.94f, 0.95f)));
			}
			else
			{
				StatusTxt->SetText(FText::FromString(SlotView.NameLabel));
				StatusTxt->SetColorAndOpacity(FSlateColor(SlotView.AccentColor));
			}
		}

		if (UBorder* Frame = SlotView.SlotBorder.Get())
		{
			if (SlotView.ReadyFlashTimer > 0.f)
			{
				FLinearColor FlashCol = FLinearColor(0.65f, 0.96f, 1.0f, 1.0f);
				Frame->SetBrushColor(FlashCol);
			}
			else
			{
				Frame->SetBrushColor(bOnCooldown
					? FLinearColor(0.62f, 0.66f, 0.72f, 0.80f)
					: FLinearColor(1.0f, 1.0f, 1.0f, 0.96f));
			}
		}
	}
}

void UFPSTacticalHUDWidget::UpdateStatusPills(float DeltaTime, UAbilitySystemComponent* ASC)
{
	if (ScanIndicatorTimer > 0.f)
	{
		ScanIndicatorTimer = FMath::Max(0.f, ScanIndicatorTimer - DeltaTime);
	}

	TArray<FString> ActiveLabels;
	FLinearColor PillColor(0.04f, 0.10f, 0.16f, 0.88f);

	if (IsValid(ASC))
	{
		if (ASC->HasMatchingGameplayTag(FPSTags::TAG_State_ShieldSurging.GetTag()))
		{
			ActiveLabels.Add(TEXT("SHIELD SURGING"));
			PillColor = FLinearColor(0.04f, 0.24f, 0.38f, 0.92f);
		}
		if (ASC->HasMatchingGameplayTag(FPSTags::TAG_State_EMP_Slowed.GetTag()))
		{
			ActiveLabels.Add(TEXT("EMP SLOWED -35%"));
			PillColor = FLinearColor(0.38f, 0.18f, 0.03f, 0.92f);
		}
		if (ASC->HasMatchingGameplayTag(FPSTags::TAG_Effect_DamageOverTime_Burn.GetTag()))
		{
			ActiveLabels.Add(TEXT("BURNING"));
			PillColor = FLinearColor(0.42f, 0.06f, 0.05f, 0.92f);
		}
	}

	if (ScanIndicatorTimer > 0.f)
	{
		ActiveLabels.Add(FString::Printf(TEXT("SONAR: %d TARGET(S) %.1fs"), LastScannedTargetCount, ScanIndicatorTimer));
	}

	if (UBorder* Pill = ActiveStatusBorder.Get())
	{
		if (ActiveLabels.IsEmpty())
		{
			Pill->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Pill->SetBrushColor(PillColor);
			Pill->SetVisibility(ESlateVisibility::HitTestInvisible);
			if (UTextBlock* Txt = ActiveStatusText.Get())
			{
				Txt->SetText(FText::FromString(FString::Join(ActiveLabels, TEXT("  |  "))));
				Txt->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.98f, 1.0f, 1.0f)));
			}
		}
	}
}

void UFPSTacticalHUDWidget::UpdateLowHealthVignette(float DeltaTime, APawn* LocalPawn)
{
	float HealthPct = 1.0f;
	if (UHealthComponent* HealthComp = UHealthComponent::FindHealthComponent(LocalPawn))
	{
		HealthPct = HealthComp->GetHealthNormalized();
	}

	const bool bLowHealth = IsValid(LocalPawn) && HealthPct > 0.f && HealthPct <= 0.35f;
	float VignetteAlpha = 0.f;
	if (bLowHealth)
	{
		LowHealthPulseTime += DeltaTime * 4.8f;
		const float Severity = FMath::Clamp((0.35f - HealthPct) / 0.35f, 0.25f, 1.0f);
		VignetteAlpha = Severity * (0.48f + 0.34f * FMath::Sin(LowHealthPulseTime));
	}
	else
	{
		LowHealthPulseTime = 0.f;
	}

	if (UImage* Vignette = LowHealthVignetteImage.Get())
	{
		Vignette->SetColorAndOpacity(FLinearColor(1.0f, 0.14f, 0.14f, VignetteAlpha));
		Vignette->SetVisibility(bLowHealth ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

FSlateFontInfo UFPSTacticalHUDWidget::BuildFont(int32 Size, bool bUseSciFiLatin, bool bBold) const
{
	FSlateFontInfo FontInfo;
	if (bUseSciFiLatin && IsValid(HUDFontAsset))
	{
		FontInfo = FSlateFontInfo(HUDFontAsset, Size, bBold ? FName(TEXT("Orbitron-Bold")) : FName(TEXT("Orbitron-Medium")));
		FontInfo.LetterSpacing = 45;
	}
	else
	{
		FontInfo = FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
	}

	FontInfo.OutlineSettings.OutlineSize = 1;
	FontInfo.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.02f, 0.05f, 0.85f);
	return FontInfo;
}

#pragma endregion CoreLogic
