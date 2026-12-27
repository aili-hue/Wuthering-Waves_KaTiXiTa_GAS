// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AN_AttackFacing.generated.h"

/**
 * 攻击首帧转向：挂在攻击蒙太奇第一帧，把角色对齐到"索敌目标 > 方向键 > 当前朝向"。
 *
 * 用 UAnimNotify（单次事件）而不是 UAnimNotifyState：
 *   State 的实例被所有角色共享，在里面存成员变量会互相覆盖。
 *   本类不存任何状态，只在跨过那一帧时调一次角色的转向函数。
 */
UCLASS(meta = (DisplayName = "攻击首帧转向"))
class CARTISIA_API UAN_AttackFacing : public UAnimNotify
{
	GENERATED_BODY()

public:
	/** true = 瞬间对齐；false = 按 720°/s 匀速转过去（一般首帧都用 true） */
	UPROPERTY(EditAnywhere, Category="AttackFacing")
	bool bInstant = true;

	UPROPERTY(EditAnywhere,Category="EnemyInfluence")
	bool EnemyInfluence = true;
	
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;
};