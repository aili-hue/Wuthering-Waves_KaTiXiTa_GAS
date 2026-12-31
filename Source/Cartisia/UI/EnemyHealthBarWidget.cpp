#include "Cartisia/UI/EnemyHealthBarWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UEnemyHealthBarWidget::SetHealth(float CurrentHealth, float MaxHealth)
{
	const float SafeMaxHealth = FMath::Max(0.f, MaxHealth);
	const float SafeHealth = FMath::Clamp(CurrentHealth, 0.f, SafeMaxHealth);
	const float Percent = SafeMaxHealth > KINDA_SMALL_NUMBER ? SafeHealth / SafeMaxHealth : 0.f;

	if (HealthProgressBar)
	{
		HealthProgressBar->SetPercent(Percent);

		// 血量越低越偏亮红，满血时偏暗红，便于一眼判断剩余血量。
		const FLinearColor FillColor = FMath::Lerp(
			FLinearColor(1.f, 0.12f, 0.08f, 1.f),
			FLinearColor(0.72f, 0.04f, 0.05f, 1.f),
			Percent);
		HealthProgressBar->SetFillColorAndOpacity(FillColor);
	}

	if (HealthValueText)
	{
		HealthValueText->SetText(FText::FromString(FString::Printf(
			TEXT("%d / %d"), FMath::CeilToInt(SafeHealth), FMath::CeilToInt(SafeMaxHealth))));
	}
}

TSharedRef<SWidget> UEnemyHealthBarWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildWidget();
	}
	return Super::RebuildWidget();
}

void UEnemyHealthBarWidget::BuildWidget()
{
	// 外层 Overlay 只负责铺满 WidgetComponent 的绘制区域。
	UOverlay* RootOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("HealthBarRoot"));
	WidgetTree->RootWidget = RootOverlay;

	// 2px 边框同时充当血条底色，避免依赖编辑器的 ProgressBar 默认样式。
	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HealthBarFrame"));
	Frame->SetBrushColor(FLinearColor(0.015f, 0.018f, 0.024f, 0.92f));
	Frame->SetPadding(FMargin(2.f));
	UOverlaySlot* FrameSlot = RootOverlay->AddChildToOverlay(Frame);
	FrameSlot->SetHorizontalAlignment(HAlign_Fill);
	FrameSlot->SetVerticalAlignment(VAlign_Fill);

	UOverlay* BarOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("HealthBarContent"));
	Frame->SetContent(BarOverlay);

	HealthProgressBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("HealthProgressBar"));
	HealthProgressBar->SetPercent(1.f);
	HealthProgressBar->SetFillColorAndOpacity(FLinearColor(0.76f, 0.06f, 0.07f, 1.f));
	HealthProgressBar->SetBarFillType(EProgressBarFillType::LeftToRight);
	UOverlaySlot* BarSlot = BarOverlay->AddChildToOverlay(HealthProgressBar);
	BarSlot->SetHorizontalAlignment(HAlign_Fill);
	BarSlot->SetVerticalAlignment(VAlign_Fill);

	HealthValueText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HealthValueText"));
	HealthValueText->SetText(FText::FromString(TEXT("100 / 100")));
	HealthValueText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	FSlateFontInfo Font = HealthValueText->GetFont();
	Font.Size = 11;
	HealthValueText->SetFont(Font);
	UOverlaySlot* TextSlot = BarOverlay->AddChildToOverlay(HealthValueText);
	TextSlot->SetHorizontalAlignment(HAlign_Center);
	TextSlot->SetVerticalAlignment(VAlign_Center);
}
