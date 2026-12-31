// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AN_HitDetection.generated.h"

/**
 * 
 */
UCLASS()
class CARTISIA_API UAN_HitDetection : public UAnimNotifyState
{
	GENERATED_BODY()
public:
	
	//角色插槽名字
	UPROPERTY(EditAnywhere,Category="AttackDetection|Socket")
	FName slotName = NAME_None;
	
	//是否开启测试
	UPROPERTY(EditAnywhere,Category="TEST")
	bool bTEST = false;
	
	//攻击频率
	UPROPERTY(EditAnywhere,Category="Attack Frequency")
	float Frequency = 1.f;
	
	virtual void NotifyBegin(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)override;
	virtual void NotifyEnd(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation, const FAnimNotifyEventReference& EventReference) override;
	
};
