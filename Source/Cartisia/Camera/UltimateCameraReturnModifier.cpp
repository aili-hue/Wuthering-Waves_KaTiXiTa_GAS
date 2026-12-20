// Fill out your copyright notice in the Description page of Project Settings.

#include "UltimateCameraReturnModifier.h"

void UUltimateCameraReturnModifier::StartBlend(const FMinimalViewInfo& StartPOV, float InBlendDuration)
{
	StartLocation = StartPOV.Location;
	StartRotation = StartPOV.Rotation;
	StartFOV = StartPOV.FOV;

	BlendDuration = FMath::Max(InBlendDuration, 0.f);
	ElapsedTime = 0.f;
	bBlending = true;

	EnableModifier();
}

void UUltimateCameraReturnModifier::CancelBlend()
{
	bBlending = false;
	DisableModifier(true);
}

bool UUltimateCameraReturnModifier::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	const bool bContinue = Super::ModifyCamera(DeltaTime, InOutPOV);

	if (!bBlending)
	{
		return bContinue;
	}

	ElapsedTime += DeltaTime;

	const float RawAlpha = BlendDuration > KINDA_SMALL_NUMBER
		? FMath::Clamp(ElapsedTime / BlendDuration, 0.f, 1.f)
		: 1.f;
	// EaseOutCubic：开局快速收掉残余差异，末段减速贴到玩家相机，收尾没有顿挫
	const float Weight = 1.f - FMath::Pow(1.f - RawAlpha, 3.f);

	// InOutPOV 此时是玩家相机（SpringArm）这一帧算出来的实时画面
	InOutPOV.Location = FMath::Lerp(StartLocation, InOutPOV.Location, Weight);
	InOutPOV.Rotation = FQuat::Slerp(StartRotation.Quaternion(), InOutPOV.Rotation.Quaternion(), Weight).Rotator();
	InOutPOV.FOV = FMath::Lerp(StartFOV, InOutPOV.FOV, Weight);

	if (RawAlpha >= 1.f)
	{
		bBlending = false;
		DisableModifier(true);
	}

	return bContinue;
}
