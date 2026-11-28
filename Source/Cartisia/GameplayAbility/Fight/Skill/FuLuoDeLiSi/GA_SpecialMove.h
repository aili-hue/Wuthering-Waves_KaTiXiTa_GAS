// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_SpecialMove.generated.h"

/**
 * 
 */
UCLASS()
class CARTISIA_API UGA_SpecialMove : public UGameplayAbility
{
	GENERATED_BODY()
	
	UGA_SpecialMove();
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> SpecialMoveMontage;
	
	UPROPERTY(EditAnywhere, Category = "GameplayEffect")
	TSubclassOf<UGameplayEffect> GameplayEffect;
	
	//FActiveGameplayEffectHandle ActiveGameplayEffectHandle;
	
	//延迟时间
	UPROPERTY(EditDefaultsOnly, Category = "SpecialMove")
	float EffectDelay;
	
	UFUNCTION()
	void ApplySpecialMoveEffect();
	
	UFUNCTION()
	void PlayMonTage(UAnimMontage* AnimMontage);
	
	UFUNCTION()
	void EndMonTage();
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)override;
	
};
