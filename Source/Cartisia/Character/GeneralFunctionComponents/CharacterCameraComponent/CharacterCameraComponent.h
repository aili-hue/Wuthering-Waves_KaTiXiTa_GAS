// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterCameraComponent.generated.h"

class USpringArmComponent;

/**
 * 角色第三人称相机控制。
 * 只管理相机弹簧臂的缩放目标与平滑插值，不处理输入绑定、相机碰撞或镜头旋转。
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CARTISIA_API UCharacterCameraComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCharacterCameraComponent();

	// 绑定角色已有的弹簧臂；弹簧臂本身仍由角色创建并保留蓝图配置。
	void SetupCamera(USpringArmComponent* InSpringArm);

	// 滚轮方向：正数拉远，负数拉近。
	void Zoom(float Direction);

	// 大招等系统直接指定臂长：立即同步当前臂长，并更新目标值避免 Tick 拉回。
	void SetCameraArmLength(float NewArmLength);

	float GetTargetLength() const { return TargetLength; }
	float GetMaxTargetLength() const { return MaxTargetLength; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Zoom")
	float TargetLength = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Zoom")
	float MaxTargetLength = 500.f;

	// 缩放边界、滚轮步长与平滑参数沿用原角色实现。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Zoom")
	float MinZoomLength = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Zoom")
	float ZoomStep = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Zoom")
	float ZoomInterpSpeed = 5.f;

	// SetCameraArmLength 给目标臂长设置的下限。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera|Zoom")
	float MinArmLength = 10.f;

private:
	UPROPERTY(Transient)
	TObjectPtr<USpringArmComponent> SpringArm;
};
