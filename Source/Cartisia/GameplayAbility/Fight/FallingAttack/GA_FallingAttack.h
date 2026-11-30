// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_FallingAttack.generated.h"

/**
 * 
 */
UCLASS()
class CARTISIA_API UGA_FallingAttack : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UGA_FallingAttack();
	
	UPROPERTY(EditDefaultsOnly, Category = "AnimMontage")
	TObjectPtr<UAnimMontage>JumpAnimMontage;
	
	UPROPERTY(EditDefaultsOnly, Category = "AnimMontage")
	TObjectPtr<UAnimMontage>LoopAnimMontage;
	
	UPROPERTY(EditDefaultsOnly, Category = "AnimMontage")
	TObjectPtr<UAnimMontage>EndAnimMontage;
	
	//移除GE
	UPROPERTY(EditDefaultsOnly, Category = "GameplayEffect")
	TSubclassOf<UGameplayEffect> EffectClass;
	
	//下落速度
	UPROPERTY(EditDefaultsOnly, Category = "Gravity")
	float FallingVelocity= 4.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Gravity")
	float NormalGravity= 1.5f;
	
	void PlayMontage(UAnimMontage* MontageToPlay);
	
	UFUNCTION()
	void PlayLoopAnimMontage();
	
	UFUNCTION()
	void EndAttack();
	
	// 循环蒙太奇被中断时调用：只有"空中被别的技能顶掉"才结束能力，
	// 落地阶段的覆盖交给落地蒙太奇收尾
	UFUNCTION()
	void OnLoopMontageInterrupted();
	
	UFUNCTION()
	void EndAnimMontageAttack();
	
	UPROPERTY(EditDefaultsOnly, Category = "AbilityTag")
	FGameplayTag Data_FallingTag= FGameplayTag::RequestGameplayTag(FName("Data.Airborne.Falling"));
	
	UFUNCTION()
	void PlayEndAnimMontage(FGameplayTag EndTag, int32 Number);
	
	uint8 bCanEndAbility : 1 =true;
	
	FDelegateHandle EndHandle;
	
	//激活前的重力倍率，结束技能时原样还原（不要写死 NormalGravity）
	float SavedGravityScale = 1.f;
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)override;
};