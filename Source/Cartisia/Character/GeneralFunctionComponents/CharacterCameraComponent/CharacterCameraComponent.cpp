// Fill out your copyright notice in the Description page of Project Settings.

#include "CharacterCameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

UCharacterCameraComponent::UCharacterCameraComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UCharacterCameraComponent::SetupCamera(USpringArmComponent* InSpringArm)
{
	SpringArm = InSpringArm;
	if (SpringArm)
	{
		SpringArm->TargetArmLength = TargetLength;
	}
}

void UCharacterCameraComponent::BeginPlay()
{
	Super::BeginPlay();

	// 蓝图可以覆盖组件属性；进入游戏时让弹簧臂初始臂长与组件目标一致。
	if (SpringArm)
	{
		SpringArm->TargetArmLength = TargetLength;
	}
}

void UCharacterCameraComponent::Zoom(float Direction)
{
	if ((TargetLength <= MinZoomLength && Direction < 0.f) ||
		(TargetLength >= MaxTargetLength && Direction > 0.f))
	{
		return;
	}

	TargetLength = FMath::Clamp(TargetLength + Direction * ZoomStep, MinZoomLength, MaxTargetLength);
}

void UCharacterCameraComponent::SetCameraArmLength(float NewArmLength)
{
	// 必须同时改 TargetLength，否则 Tick 里的 FInterpTo 会立刻把长度拉回滚轮缩放值。
	TargetLength = FMath::Max(NewArmLength, MinArmLength);

	if (SpringArm)
	{
		SpringArm->TargetArmLength = NewArmLength;
	}
}

void UCharacterCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!SpringArm)
	{
		return;
	}

	if (!FMath::IsNearlyEqual(SpringArm->TargetArmLength, TargetLength, 0.1f))
	{
		SpringArm->TargetArmLength = FMath::FInterpTo(
			SpringArm->TargetArmLength, TargetLength, DeltaTime, ZoomInterpSpeed);
	}
}
