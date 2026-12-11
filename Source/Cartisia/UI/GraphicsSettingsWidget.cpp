#include "Cartisia/UI/GraphicsSettingsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "DLSSLibrary.h"

namespace
{
	// 项目在 DefaultEngine.ini 的 [SystemSettings] / RendererSettings 里设过这些 cvar，
	// 优先级高于 ECVF_SetByGameSetting，所以这里必须用 ECVF_SetByCode 才压得住。
	constexpr EConsoleVariableFlags SetPriority = ECVF_SetByCode;

	IConsoleVariable* FindCVar(const TCHAR* Name)
	{
		return IConsoleManager::Get().FindConsoleVariable(Name);
	}

	void SetCVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* CVar = FindCVar(Name))
		{
			CVar->Set(Value, SetPriority);
		}
	}

	void SetCVarFloat(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* CVar = FindCVar(Name))
		{
			CVar->Set(Value, SetPriority);
		}
	}

	int32 GetCVarInt(const TCHAR* Name, int32 Default = 0)
	{
		if (IConsoleVariable* CVar = FindCVar(Name))
		{
			return CVar->GetInt();
		}
		return Default;
	}

	float GetCVarFloat(const TCHAR* Name, float Default = 0.f)
	{
		if (IConsoleVariable* CVar = FindCVar(Name))
		{
			return CVar->GetFloat();
		}
		return Default;
	}

	const TCHAR* AntiAliasingMethodName(int32 Method)
	{
		switch (Method)
		{
		case 0: return TEXT("关闭");
		case 1: return TEXT("FXAA");
		case 2: return TEXT("TAA");
		case 3: return TEXT("MSAA");
		case 4: return TEXT("TSR");
		case 5: return TEXT("SMAA");
		default: return TEXT("未知");
		}
	}

	UTextBlock* MakeLabel(UWidgetTree* Tree, const FString& Text, int32 FontSize, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(FText::FromString(Text));
		Block->SetColorAndOpacity(FSlateColor(Color));
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = FontSize;
		Block->SetFont(Font);
		return Block;
	}
}

void UGraphicsOptionButton::HandleClicked()
{
	if (UGraphicsSettingsWidget* Widget = Cast<UGraphicsSettingsWidget>(OwnerWidget.Get()))
	{
		Widget->ApplyOption(Group, OptionIndex);
	}
}

UGraphicsSettingsWidget* UGraphicsSettingsWidget::ShowForPlayer(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return nullptr;
	}

	UGraphicsSettingsWidget* Widget = CreateWidget<UGraphicsSettingsWidget>(PlayerController, UGraphicsSettingsWidget::StaticClass());
	if (!Widget)
	{
		return nullptr;
	}

	Widget->AddToViewport(1000);

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;

	return Widget;
}

TSharedRef<SWidget> UGraphicsSettingsWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildPanel();
	}
	return Super::RebuildWidget();
}

void UGraphicsSettingsWidget::BuildPanel()
{
	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	UBorder* PanelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PanelBorder"));
	PanelBorder->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.05f, 0.78f));
	PanelBorder->SetPadding(FMargin(14.f, 10.f, 14.f, 10.f));

	UVerticalBox* PanelBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PanelBox"));
	PanelBorder->SetContent(PanelBox);

	// 标题
	PanelBox->AddChildToVerticalBox(MakeLabel(WidgetTree, TEXT("画质 / 抗锯齿"), 16, FLinearColor(0.90f, 0.95f, 1.f)));

	// 第 1 行：画质档位
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("QualityRow"));
		UVerticalBoxSlot* RowSlot = PanelBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 2.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("画质"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("低"), TEXT("中"), TEXT("高"), TEXT("极高") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::Quality, Index);
		}
	}

	// 第 2 行：抗锯齿方法
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("AntiAliasingRow"));
		UVerticalBoxSlot* RowSlot = PanelBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 2.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("抗锯齿"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("关"), TEXT("FXAA"), TEXT("TAA"), TEXT("MSAA"), TEXT("SMAA"), TEXT("TSR") };
		const int32 Methods[] = { 0, 1, 2, 3, 5, 4 };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::AntiAliasing, Methods[Index]);
		}
	}

	// 第 3 行：MSAA 取样数（只有抗锯齿方法选 MSAA 时才生效）
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("MSAASamplesRow"));
		UVerticalBoxSlot* RowSlot = PanelBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 2.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("MSAA 取样数"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("1x"), TEXT("2x"), TEXT("4x"), TEXT("8x") };
		const int32 Counts[] = { 1, 2, 4, 8 };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::MSAASamples, Counts[Index]);
		}
	}

	// 第 4 行：抗锯齿倍率（超采样）
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("AntiAliasingScaleRow"));
		UVerticalBoxSlot* RowSlot = PanelBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 2.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("抗锯齿倍率"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("1x"), TEXT("1.33x"), TEXT("1.5x"), TEXT("2x") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::AntiAliasingScale, Index);
		}
	}

	// 第 4 行：DLSS 超分 / DLAA
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SuperResolutionRow"));
		UVerticalBoxSlot* RowSlot = PanelBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 2.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("DLSS"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("关"), TEXT("DLAA"), TEXT("质量"), TEXT("平衡"), TEXT("性能"), TEXT("超高性能") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::SuperResolution, Index);
		}
	}

	// 第 5 行：插帧倍率（DLSS Frame Generation）
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("FrameGenerationRow"));
		UVerticalBoxSlot* RowSlot = PanelBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 6.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("插帧倍率"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("关"), TEXT("2x"), TEXT("3x"), TEXT("4x") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::FrameGeneration, Index);
		}
	}

	// 第 6 行：帧率上限
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("FrameRateRow"));
		UVerticalBoxSlot* RowSlot = PanelBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 6.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("帧率上限"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("无限制"), TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144"), TEXT("240") };
		const int32 Limits[] = { 0, 30, 60, 90, 120, 144, 240 };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::FrameRateLimit, Limits[Index]);
		}
	}

	// 第 7 行：垂直同步
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("VSyncRow"));
		PanelBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 4.f, 0.f, 2.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("垂直同步"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("关"), TEXT("开") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::VSync, Index);
		}
	}

	// 第 8 行：窗口模式
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("WindowModeRow"));
		PanelBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 4.f, 0.f, 2.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("窗口模式"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("全屏"), TEXT("无边框"), TEXT("窗口化") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::WindowMode, Index);
		}
	}

	// 第 9 行：分辨率
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ResolutionRow"));
		PanelBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 4.f, 0.f, 2.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("分辨率"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("1280x720"), TEXT("1920x1080"), TEXT("2560x1440"), TEXT("3840x2160") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::Resolution, Index);
		}
	}

	// 第 10 行：阴影质量
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ShadowQualityRow"));
		PanelBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 4.f, 0.f, 6.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("阴影质量"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("低"), TEXT("中"), TEXT("高"), TEXT("极高") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::ShadowQuality, Index);
		}
	}

	// 第 11 行：锐化
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SharpenRow"));
		PanelBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 4.f, 0.f, 6.f));
		Row->AddChildToHorizontalBox(MakeLabel(WidgetTree, TEXT("锐化"), 13, FLinearColor(0.70f, 0.78f, 0.85f)));
		const TCHAR* Names[] = { TEXT("关"), TEXT("0.5"), TEXT("1.0"), TEXT("1.5"), TEXT("2.0"), TEXT("3.0") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			MakeOptionButton(Row, FText::FromString(Names[Index]), EGraphicsOptionGroup::Sharpening, Index);
		}
	}

	// 状态行
	StatusText = MakeLabel(WidgetTree, TEXT(""), 12, FLinearColor(0.75f, 0.80f, 0.85f));
	PanelBox->AddChildToVerticalBox(StatusText);

	// 关闭按钮
	{
		UHorizontalBox* BottomRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("BottomRow"));
		PanelBox->AddChildToVerticalBox(BottomRow);
		UGraphicsOptionButton* CloseButton = WidgetTree->ConstructWidget<UGraphicsOptionButton>(UGraphicsOptionButton::StaticClass());
		CloseButton->SetBackgroundColor(FLinearColor(0.35f, 0.12f, 0.12f, 0.95f));
		CloseButton->AddChild(MakeLabel(WidgetTree, TEXT("关闭面板"), 13, FLinearColor::White));
		CloseButton->OwnerWidget = this;
		CloseButton->Group = EGraphicsOptionGroup::Quality;
		CloseButton->OptionIndex = -1;
		CloseButton->OnClicked.AddDynamic(CloseButton, &UGraphicsOptionButton::HandleClicked);
		UHorizontalBoxSlot* CloseSlot = BottomRow->AddChildToHorizontalBox(CloseButton);
		CloseSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
	}

	// 摆到左上角
	UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(PanelBorder);
	PanelSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
	PanelSlot->SetAlignment(FVector2D(0.f, 0.f));
	PanelSlot->SetPosition(FVector2D(24.f, 24.f));
	PanelSlot->SetAutoSize(true);

	RefreshStatus();
}

UGraphicsOptionButton* UGraphicsSettingsWidget::MakeOptionButton(UHorizontalBox* Row, const FText& InLabel,
	EGraphicsOptionGroup InGroup, int32 InIndex)
{
	UGraphicsOptionButton* Button = WidgetTree->ConstructWidget<UGraphicsOptionButton>(UGraphicsOptionButton::StaticClass());
	Button->SetBackgroundColor(FLinearColor(0.10f, 0.13f, 0.18f, 0.95f));
	Button->AddChild(MakeLabel(WidgetTree, InLabel.ToString(), 14, FLinearColor::White));
	Button->OwnerWidget = this;
	Button->Group = InGroup;
	Button->OptionIndex = InIndex;
	Button->OnClicked.AddDynamic(Button, &UGraphicsOptionButton::HandleClicked);

	if (Row)
	{
		UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button);
		ButtonSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 0.f));
		ButtonSlot->SetVerticalAlignment(VAlign_Center);
	}
	return Button;
}

void UGraphicsSettingsWidget::ApplyOption(EGraphicsOptionGroup Group, int32 OptionIndex)
{
	// 关闭面板
	if (Group == EGraphicsOptionGroup::Quality && OptionIndex < 0)
	{
		if (APlayerController* PlayerController = GetOwningPlayer())
		{
			PlayerController->SetInputMode(FInputModeGameOnly());
			PlayerController->bShowMouseCursor = false;
		}
		RemoveFromParent();
		return;
	}

	switch (Group)
	{
	case EGraphicsOptionGroup::Quality:
	{
		if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			Settings->SetOverallScalabilityLevel(OptionIndex);
			Settings->ApplyNonResolutionSettings();
			Settings->SaveSettings();
		}
		break;
	}
	case EGraphicsOptionGroup::AntiAliasing:
	{
		// 关掉 DLSS，避免它和手动指定的抗锯齿方法互相打架
		UDLSSLibrary::EnableDLSS(false);
		SetAntiAliasingMethod(OptionIndex);
		break;
	}
	case EGraphicsOptionGroup::MSAASamples:
	{
		// 只有 r.AntiAliasingMethod == 3(MSAA) 时才真正生效
		SetCVarInt(TEXT("r.MSAACount"), FMath::Clamp(OptionIndex, 1, 8));
		break;
	}
	case EGraphicsOptionGroup::AntiAliasingScale:
	{
		// 抗锯齿倍率 = 超采样倍率（渲染分辨率相对输出的倍数）
		const float Multipliers[] = { 1.0f, 1.3333f, 1.5f, 2.0f };
		if (OptionIndex >= 0 && OptionIndex < UE_ARRAY_COUNT(Multipliers))
		{
			SetScreenPercentage(Multipliers[OptionIndex] * 100.f);
		}
		break;
	}
	case EGraphicsOptionGroup::SuperResolution:
	{
		switch (OptionIndex)
		{
		case 0: SetDLSSMode(false, 100.f); break;   // 关
		case 1: SetDLSSMode(true, 100.f); break;    // DLAA
		case 2: SetDLSSMode(true, 66.7f); break;    // 质量
		case 3: SetDLSSMode(true, 58.8f); break;    // 平衡
		case 4: SetDLSSMode(true, 50.f); break;     // 性能
		case 5: SetDLSSMode(true, 33.3f); break;    // 超高性能
		default: break;
		}
		break;
	}
	case EGraphicsOptionGroup::FrameGeneration:
	{
		// 0=关，1=2x（每帧插 1 帧），2=3x，3=4x
		const int32 FramesToGenerate = FMath::Max(0, OptionIndex);
		SetCVarInt(TEXT("r.Streamline.DLSSG.Enable"), OptionIndex > 0 ? 1 : 0);
		SetCVarInt(TEXT("r.Streamline.DLSSG.FramesToGenerate"), FramesToGenerate);
		break;
	}
	case EGraphicsOptionGroup::FrameRateLimit:
	{
		const float Limit = static_cast<float>(FMath::Max(0, OptionIndex));
		if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			Settings->SetFrameRateLimit(Limit);
			Settings->ApplyNonResolutionSettings();
			Settings->SaveSettings();
		}
		// 编辑器 / PIE 里 GameUserSettings 的限帧不生效，用 t.MaxFPS 兜住
		SetCVarFloat(TEXT("t.MaxFPS"), Limit);
		break;
	}
	case EGraphicsOptionGroup::VSync:
	{
		const bool bEnable = OptionIndex != 0;
		if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			Settings->SetVSyncEnabled(bEnable);
			Settings->ApplyNonResolutionSettings();
			Settings->SaveSettings();
		}
		// 编辑器 / PIE 用 r.VSync 兜住
		SetCVarInt(TEXT("r.VSync"), bEnable ? 1 : 0);
		break;
	}
	case EGraphicsOptionGroup::WindowMode:
	{
		const EWindowMode::Type Modes[] = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };
		if (OptionIndex >= 0 && OptionIndex < UE_ARRAY_COUNT(Modes))
		{
			if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
			{
				Settings->SetFullscreenMode(Modes[OptionIndex]);
				Settings->ApplyResolutionSettings(false);
				Settings->SaveSettings();
			}
		}
		break;
	}
	case EGraphicsOptionGroup::Resolution:
	{
		const FIntPoint Sizes[] = { FIntPoint(1280, 720), FIntPoint(1920, 1080), FIntPoint(2560, 1440), FIntPoint(3840, 2160) };
		if (OptionIndex >= 0 && OptionIndex < UE_ARRAY_COUNT(Sizes))
		{
			if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
			{
				Settings->SetScreenResolution(Sizes[OptionIndex]);
				Settings->ApplyResolutionSettings(false);
				Settings->SaveSettings();
			}
		}
		break;
	}
	case EGraphicsOptionGroup::ShadowQuality:
	{
		const int32 Quality = FMath::Clamp(OptionIndex, 0, 3);
		if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			Settings->SetShadowQuality(Quality);
			Settings->ApplyNonResolutionSettings();
			Settings->SaveSettings();
		}
		SetCVarInt(TEXT("sg.ShadowQuality"), Quality);
		break;
	}
	case EGraphicsOptionGroup::Sharpening:
	{
		// r.Tonemapper.Sharpen：0 = 关，1.0 左右比较自然，3.0 已经很硬
		// 索引 0..5 对应 0 / 0.5 / 1.0 / 1.5 / 2.0 / 3.0
		static const float Values[] = { 0.f, 0.5f, 1.f, 1.5f, 2.f, 3.f };
		if (OptionIndex >= 0 && OptionIndex < UE_ARRAY_COUNT(Values))
		{
			SetCVarFloat(TEXT("r.Tonemapper.Sharpen"), Values[OptionIndex]);
		}
		break;
	}
	default:
		break;
	}

	RefreshStatus();
}

void UGraphicsSettingsWidget::RefreshStatus()
{
	const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	const int32 QualityLevel = Settings ? Settings->GetOverallScalabilityLevel() : -1;
	const TCHAR* QualityName = TEXT("自定义");
	if (QualityLevel == 0) { QualityName = TEXT("低"); }
	else if (QualityLevel == 1) { QualityName = TEXT("中"); }
	else if (QualityLevel == 2) { QualityName = TEXT("高"); }
	else if (QualityLevel >= 3) { QualityName = TEXT("极高"); }

	const bool bDLSSG = GetCVarInt(TEXT("r.Streamline.DLSSG.Enable")) != 0;
	const int32 GeneratedFrames = GetCVarInt(TEXT("r.Streamline.DLSSG.FramesToGenerate"));

	const int32 AAMethod = GetAntiAliasingMethod();
	FString AntiAliasingText = AntiAliasingMethodName(AAMethod);
	if (AAMethod == 3)
	{
		AntiAliasingText += FString::Printf(TEXT(" %dx"), GetCVarInt(TEXT("r.MSAACount"), 4));
	}

	const float FrameRateLimitValue = Settings ? Settings->GetFrameRateLimit() : GetCVarFloat(TEXT("t.MaxFPS"), 0.f);
	const FString FrameRateText = FrameRateLimitValue > 0.f
		? FString::Printf(TEXT("%.0f"), FrameRateLimitValue)
		: FString(TEXT("无限制"));

	const bool bVSyncOn = Settings ? Settings->IsVSyncEnabled() : (GetCVarInt(TEXT("r.VSync")) != 0);

	SetStatus(FString::Printf(
		TEXT("画质:%s  抗锯齿:%s  倍率:%.0f%%  DLSS:%s  插帧:%s  帧率:%s  垂直同步:%s  锐化:%.1f"),
		QualityName,
		*AntiAliasingText,
		GetCVarFloat(TEXT("r.ScreenPercentage"), 100.f),
		UDLSSLibrary::IsDLSSEnabled() ? TEXT("开") : TEXT("关"),
		bDLSSG ? *FString::Printf(TEXT("%dx"), GeneratedFrames + 1) : TEXT("关"),
		*FrameRateText,
		bVSyncOn ? TEXT("开") : TEXT("关"),
		GetCVarFloat(TEXT("r.Tonemapper.Sharpen"), 0.f)));
}

void UGraphicsSettingsWidget::SetStatus(const FString& InText)
{
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(InText));
	}
}

void UGraphicsSettingsWidget::SetAntiAliasingMethod(int32 Method)
{
	SetCVarInt(TEXT("r.AntiAliasingMethod"), Method);
}

int32 UGraphicsSettingsWidget::GetAntiAliasingMethod()
{
	return GetCVarInt(TEXT("r.AntiAliasingMethod"));
}

void UGraphicsSettingsWidget::SetScreenPercentage(float Value)
{
	SetCVarFloat(TEXT("r.ScreenPercentage"), Value);
}

void UGraphicsSettingsWidget::SetDLSSMode(bool bEnable, float ScreenPercentage)
{
	UDLSSLibrary::EnableDLSS(bEnable);
	SetScreenPercentage(ScreenPercentage);
}