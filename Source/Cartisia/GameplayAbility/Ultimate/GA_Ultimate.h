// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Engine/EngineTypes.h"
#include "GA_Ultimate.generated.h"

class ALevelSequenceActor;
class ULevelSequencePlayer;
class ULevelSequence;
class UUltimateCameraReturnModifier;
struct FMinimalViewInfo;

/** 大招演出结束后，玩家摄像机从哪里接回来 */
UENUM(BlueprintType)
enum class EUltimateCameraExitMode : uint8
{
	/** 继承大招最后一个镜头的朝向和机位，玩家从演出最后的视角继续操作（默认） */
	InheritCinematicView,
	/** 不继承演出镜头，直接回到角色背后的默认第三人称机位（固定初始位置） */
	ResetToDefaultView,
};

/**
 * 
 */
UCLASS()
class CARTISIA_API UGA_Ultimate : public UGameplayAbility
{
	GENERATED_BODY()
	
public:
	
	UGA_Ultimate();
	
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate")
	FVector RelativeLocation;
	
	// 变身后的大招形态 Mesh
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate|Form")
	TObjectPtr<USkeletalMesh> UltimateMesh;

	// 变身后的大招形态 AnimBP
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate|Form")
	TSubclassOf<UAnimInstance> UltimateAnimBP;
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)override;
	
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)override;
	
	// 暴露给蓝图，用来指定大招序列资产 (在编辑器里拖入 LS_KaTiXiYa_Ultimate)
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate")
	ULevelSequence* UltimateSequence;

	// 保存播放器指针，防止被垃圾回收，同时方便后续控制
	UPROPERTY()
	ULevelSequencePlayer* SequencePlayer;

	UPROPERTY()
	ALevelSequenceActor* SequenceActor;
	
	UPROPERTY(EditAnywhere, Category = "GameplayEffect")
	TSubclassOf<UGameplayEffect> UltimateEffect;
	
	UPROPERTY(EditAnywhere, Category = "GameplayTag")
	FGameplayTag RemoveTag;
	
	float ArmLength=30.f;

	// 大招演出结束后摄像机交还给玩家的方式
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate|Camera")
	EUltimateCameraExitMode CameraExitMode = EUltimateCameraExitMode::InheritCinematicView;

	// ResetToDefaultView 模式：回到默认视角时的弹簧臂长度（角色 DefaultLength=150）
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate|Camera", meta = (ClampMin = "10.0"))
	float ResetViewArmLength = 150.f;

	// ResetToDefaultView 模式：默认视角的俯仰角（0 = 平视，与角色初始控制旋转一致）
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate|Camera", meta = (ClampMin = "-80.0", ClampMax = "80.0"))
	float ResetViewPitch = 0.f;

	// 交还时残余差异（演出 FOV / 镜头滚转 / 机位横移）的过渡时间（秒）
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate|Camera", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float CameraHandoffBlendTime = 0.25f;

	// 挂在 PlayerCameraManager 上的回位 Modifier（复用同一个实例，避免 ModifierList 越加越长）
	UPROPERTY()
	TObjectPtr<UUltimateCameraReturnModifier> CameraReturnModifier;

	// 进入大招时被暂停的移动模式，结束/打断时按原样还回去
	EMovementMode SavedMovementMode = MOVE_Walking;
	bool bMovementPausedByAbility = false;

	//变身形态下放的大招：激活时把武器藏起来，结束（或被打断）时还原
	bool bHideWeaponDuringUltimate = false;

	// 大招结束（正常播完或被外部打断）：把摄像机交给玩家。
	// FinalCinematicPOV 是屏幕上最后一帧演出画面，先按 CameraExitMode 继承/重置玩家相机，再用短过渡收掉残余差异
	void ApplyCameraExit(const FMinimalViewInfo& FinalCinematicPOV);
	// 读取当前屏幕上实际显示的画面（演出镜头或玩家镜头）
	bool CaptureCurrentViewPOV(FMinimalViewInfo& OutPOV) const;
	// 停掉序列并销毁临时 SequenceActor
	void StopSequenceAndDestroyActor();
	// 恢复被大招暂停的移动
	void RestoreHeroMovement();

	UFUNCTION()
	void OnSequenceFinished();
};
