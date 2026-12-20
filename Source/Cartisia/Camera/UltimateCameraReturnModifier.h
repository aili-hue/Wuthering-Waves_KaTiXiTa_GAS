// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Camera/CameraTypes.h"
#include "UltimateCameraReturnModifier.generated.h"

/**
 * 大招演出结束（正常播完或被外部打断）后，把画面从演出最后一帧平滑交还给玩家相机。
 *
 * 此时 UGA_Ultimate::ApplyCameraExit 已经把玩家相机（ControlRotation + SpringArm）摆成继承的
 * 演出视角（或默认机位），这个 Modifier 只负责把残余差异收掉：
 * 最后一帧演出画面 → 玩家相机这一帧的实时画面（位置 / 旋转 / FOV 插值）。
 * 不改 ControlRotation、不改角色朝向、不改 SpringArm；过渡期间玩家转视角、滚轮缩放
 * 都会实时反映到目标画面上。
 */
UCLASS()
class CARTISIA_API UUltimateCameraReturnModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	/** 开始一次回位过渡。StartPOV 是演出结束时屏幕上实际显示的那一帧画面。 */
	void StartBlend(const FMinimalViewInfo& StartPOV, float InBlendDuration);

	/** 取消进行中的过渡，立刻显示玩家相机画面。 */
	void CancelBlend();

	bool IsBlending() const { return bBlending; }

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

private:
	FVector StartLocation = FVector::ZeroVector;
	FRotator StartRotation = FRotator::ZeroRotator;
	float StartFOV = 90.f;

	float BlendDuration = 0.4f;
	float ElapsedTime = 0.f;

	bool bBlending = false;
};
