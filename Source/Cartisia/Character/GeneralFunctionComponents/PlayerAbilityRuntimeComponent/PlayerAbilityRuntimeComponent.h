// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerAbilityRuntimeComponent.generated.h"

struct FInputActionValue;
struct FGameplayTag;
class UAbilitySystemComponent;
class UInputAction;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CARTISIA_API UPlayerAbilityRuntimeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	
	UPlayerAbilityRuntimeComponent();
	
	virtual void BeginPlay() override;

	//注册Input
	void BindSprintInput(UEnhancedInputComponent* EnhancedInputComponent, UInputAction* SprintAction);
	void BindWalkInput(UEnhancedInputComponent* EnhancedInputComponent, UInputAction* WalkAction);
	void BindJumpInput(UEnhancedInputComponent* EnhancedInputComponent, UInputAction* JumpAction);
	void BindAttackInput(UEnhancedInputComponent* EnhancedInputComponent, UInputAction* AttackAction);
	void BindSkillInput(UEnhancedInputComponent* EnhancedInputComponent, UInputAction* SkillAction);
	void BindUltimateInput(UEnhancedInputComponent* EnhancedInputComponent, UInputAction* UltimateAction);

	// 暂时由角色把原来在编辑器里配好的数据交进来。
	// 以后可以改成组件自己的 UPROPERTY，或者放进 DA_AbilityRuntimeConfig。
	void SetInterruptAbilityTags(const TArray<FGameplayTag>& InTags);
	void SetHeavyAttackThreshold(float InThreshold);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
private:
	UAbilitySystemComponent* GetAbilitySystemComponent() const;
	void SendAbilityEvent(const FGameplayTag& EventTag, float Magnitude = 0.f) const;
	void InterruptAbility(const FGameplayTag& AbilityTag) const;

	//输入事件
	void HandleSprintInput(const FInputActionValue& InputEvent);
	void HandleWalkInput(const FInputActionValue& InputEvent);
	void HandleJumpInput(const FInputActionValue& InputEvent);
	void HandleSkillInput(const FInputActionValue& InputEvent);
	void HandleUltimateInput(const FInputActionValue& InputEvent);

	void HandleAttackStarted(const FInputActionValue& InputEvent);
	void HandleAttackHold(const FInputActionValue& InputEvent);
	void HandleAttackReleased(const FInputActionValue& InputEvent);

	//蓄力时间
	UPROPERTY(EditAnywhere, Category="Ability|Attack")
	float HeavyAttackThreshold = 0.3f;

	//中断 Tag
	UPROPERTY(EditAnywhere, Category="Ability|Cancel")
	TArray<FGameplayTag> InterruptAbilityTags;

	float AttackStartTime = 0.f;
	bool bHeavyAttackAutoTriggered = false;
};
