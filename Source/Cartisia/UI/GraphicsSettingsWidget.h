// 画质 / 抗锯齿 / 超分（DLSS）切换面板。
// 纯 C++ 运行时构建 UMG，不依赖 WidgetBlueprint，可直接放进任意地图做演示。
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "GraphicsSettingsWidget.generated.h"

class UHorizontalBox;
class UTextBlock;
class UUserWidget;

/** 面板里的三组选项 */
UENUM()
enum class EGraphicsOptionGroup : uint8
{
	Quality,           // 画质档位（整体可扩展性）
	AntiAliasing,      // 抗锯齿方法（r.AntiAliasingMethod）
	MSAASamples,       // MSAA 取样数（r.MSAACount，仅在抗锯齿方法为 MSAA 时生效）
	AntiAliasingScale, // 抗锯齿倍率（超采样，r.ScreenPercentage）
	SuperResolution,   // DLSS 超分辨率 / DLAA
	FrameGeneration,   // 插帧倍率（r.Streamline.DLSSG.*）
	FrameRateLimit,    // 帧率上限（UGameUserSettings::FrameRateLimit + t.MaxFPS）
	VSync,             // 垂直同步（r.VSync + UGameUserSettings）
	WindowMode,        // 全屏 / 无边框窗口 / 窗口化
	Resolution,        // 输出分辨率
	ShadowQuality,     // 阴影质量（sg.ShadowQuality）
	Sharpening         // 锐化（r.Tonemapper.Sharpen）
};

/** 带“组 + 序号”的按钮，点击时把选择回传给面板，省掉十几个 UFUNCTION */
UCLASS()
class CARTISIA_API UGraphicsOptionButton : public UButton
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TObjectPtr<UObject> OwnerWidget = nullptr;

	EGraphicsOptionGroup Group = EGraphicsOptionGroup::Quality;
	int32 OptionIndex = 0;

	UFUNCTION()
	void HandleClicked();
};

UCLASS()
class CARTISIA_API UGraphicsSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 给本地玩家创建并显示面板（切到 GameAndUI 并显示鼠标） */
	static UGraphicsSettingsWidget* ShowForPlayer(APlayerController* PlayerController);

	/** 面板选项被点击 */
	void ApplyOption(EGraphicsOptionGroup Group, int32 OptionIndex);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildPanel();
	UGraphicsOptionButton* MakeOptionButton(UHorizontalBox* Row, const FText& InLabel,
		EGraphicsOptionGroup InGroup, int32 InIndex);
	void SetStatus(const FString& InText);
	void RefreshStatus();

	static void SetAntiAliasingMethod(int32 Method);
	static void SetDLSSMode(bool bEnable, float ScreenPercentage);
	static void SetScreenPercentage(float Value);
	static int32 GetAntiAliasingMethod();

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText = nullptr;
};