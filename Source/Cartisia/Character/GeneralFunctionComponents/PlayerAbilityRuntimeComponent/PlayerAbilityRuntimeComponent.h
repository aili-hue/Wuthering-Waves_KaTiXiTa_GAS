// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "PlayerAbilityRuntimeComponent.generated.h"

class UGameplayEffect;
class UDA_AbilitySet;
struct FInputActionValue;
struct FGameplayAbilitySpecHandle;
class UAbilitySystemComponent;
class UInputAction;
struct FActiveGameplayEffect;

DECLARE_MULTICAST_DELEGATE_OneParam(FDollActiveChangedSignature, bool);
DECLARE_MULTICAST_DELEGATE_OneParam(FUltimateFormChangedSignature, bool);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CARTISIA_API UPlayerAbilityRuntimeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	
	UPlayerAbilityRuntimeComponent();
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 技能组由运行时组件统一持有与切换；角色只提供编辑器里配置的数据资产。
	void SetAbilitySets(UDA_AbilitySet* InBaseAbilitySet, UDA_AbilitySet* InUltimateAbilitySet);
	void SwitchAbilitySet(UDA_AbilitySet* NewAbilitySet);

	// 标签计数变化只广播状态；模型、武器等表现由拥有角色的组件处理。
	FDollActiveChangedSignature OnDollActiveChanged;
	FUltimateFormChangedSignature OnUltimateFormChanged;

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

	//能力处理
	void SendAbilityEvent(const FGameplayTag& EventTag, float Magnitude = 0.f) const;
	void InterruptAbility(const FGameplayTag& AbilityTag) const;
	
	FActiveGameplayEffectHandle ApplyGameplayEffect(
	TSubclassOf<UGameplayEffect> EffectClass,
	float Level = 1.f) const;

	void RemoveGameplayEffect(FActiveGameplayEffectHandle& Handle) const;

	bool HasTag(const FGameplayTag& Tag) const;

	//施加并记录需要追踪 Handle 的 Buff（Data.Landed / Falling / Flying / Moving）。
	void ApplyTrackedEffect(
		const FGameplayTag& BuffTag,
		TSubclassOf<UGameplayEffect> EffectClass);

	//移除并回收对应 Buff 的 Handle；不存在或已失效时安全返回。
	void RemoveTrackedEffect(const FGameplayTag& BuffTag);
	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
private:
	UAbilitySystemComponent* GetAbilitySystemComponent() const;
	
	//输入事件
	void HandleSprintInput(const FInputActionValue& InputEvent);
	void HandleWalkInput(const FInputActionValue& InputEvent);
	void HandleJumpInput(const FInputActionValue& InputEvent);
	void HandleSkillInput(const FInputActionValue& InputEvent);
	void HandleUltimateInput(const FInputActionValue& InputEvent);

	void HandleAttackStarted(const FInputActionValue& InputEvent);
	void HandleAttackHold(const FInputActionValue& InputEvent);
	void HandleAttackReleased(const FInputActionValue& InputEvent);

	// GameplayTag 监听回调。
	void HandleDollTagChanged(const FGameplayTag Tag, int32 NewCount);
	void HandleUltimateTagChanged(const FGameplayTag Tag, int32 NewCount);

	// 追踪中的效果被提前移除或自然到期时，同步清理对应的 Handle。
	void HandleActiveEffectRemoved(const FActiveGameplayEffect& RemovedEffect);

	UPROPERTY(Transient)
	TObjectPtr<UDA_AbilitySet> BaseAbilitySet;

	UPROPERTY(Transient)
	TObjectPtr<UDA_AbilitySet> UltimateAbilitySet;

	// 当前已授予的技能 Handle，用于切换技能组时回收。
	TArray<FGameplayAbilitySpecHandle> CurrentAbilityHandles;

	FDelegateHandle DollHandle;
	FDelegateHandle UltimateFormHandle;
	FDelegateHandle ActiveEffectRemovedHandle;

	//蓄力时间
	UPROPERTY(EditAnywhere, Category="Ability|Attack")
	float HeavyAttackThreshold = 0.3f;

	//中断 Tag
	UPROPERTY(EditAnywhere, Category="Ability|Cancel")
	TArray<FGameplayTag> InterruptAbilityTags;

	//由运行时组件统一持有的 GameplayEffect Handle。
	TMap<FGameplayTag, FActiveGameplayEffectHandle> TrackedEffectHandles;

	float AttackStartTime = 0.f;
	bool bHeavyAttackAutoTriggered = false;
};
