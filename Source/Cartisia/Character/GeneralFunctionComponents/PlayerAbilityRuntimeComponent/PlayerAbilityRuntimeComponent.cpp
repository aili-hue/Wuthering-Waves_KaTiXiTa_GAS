// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerAbilityRuntimeComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "EnhancedInputComponent.h"
#include "GameplayEffect.h"
#include "Cartisia/AbilitySystem/CartisiaGameplayTags.h"
#include "Cartisia/DataAsset/AbilitySet/DA_AbilitySet.h"

using namespace CartisiaGameplayTags;

// Sets default values for this component's properties
UPlayerAbilityRuntimeComponent::UPlayerAbilityRuntimeComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

}

// Called when the game starts
void UPlayerAbilityRuntimeComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		DollHandle = ASC->RegisterGameplayTagEvent(State_Visual_Doll)
			.AddUObject(this, &ThisClass::HandleDollTagChanged);
		UltimateFormHandle = ASC->RegisterGameplayTagEvent(State_Form_Ultimate)
			.AddUObject(this, &ThisClass::HandleUltimateTagChanged);
		ActiveEffectRemovedHandle = ASC->OnAnyGameplayEffectRemovedDelegate()
			.AddUObject(this, &ThisClass::HandleActiveEffectRemoved);
	}
}

void UPlayerAbilityRuntimeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->RegisterGameplayTagEvent(State_Visual_Doll).Remove(DollHandle);
		ASC->RegisterGameplayTagEvent(State_Form_Ultimate).Remove(UltimateFormHandle);
		ASC->OnAnyGameplayEffectRemovedDelegate().Remove(ActiveEffectRemovedHandle);
	}

	DollHandle.Reset();
	UltimateFormHandle.Reset();
	ActiveEffectRemovedHandle.Reset();
	TrackedEffectHandles.Reset();

	Super::EndPlay(EndPlayReason);
}

void UPlayerAbilityRuntimeComponent::SetAbilitySets(
	UDA_AbilitySet* InBaseAbilitySet, UDA_AbilitySet* InUltimateAbilitySet)
{
	BaseAbilitySet = InBaseAbilitySet;
	UltimateAbilitySet = InUltimateAbilitySet;
}

void UPlayerAbilityRuntimeComponent::SwitchAbilitySet(UDA_AbilitySet* NewAbilitySet)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC || !NewAbilitySet)
	{
		return;
	}

	for (const FGameplayAbilitySpecHandle& Handle : CurrentAbilityHandles)
	{
		ASC->ClearAbility(Handle);
	}
	CurrentAbilityHandles.Empty();

	for (const FAbility& Entry : NewAbilitySet->Abilities)
	{
		if (Entry.Ability)
		{
			// SourceObject 仍然是角色 Actor，而不是这个运行时组件。
			const FGameplayAbilitySpec Spec(Entry.Ability, 1.f, INDEX_NONE, GetOwner());
			CurrentAbilityHandles.Add(ASC->GiveAbility(Spec));
		}
	}
}

void UPlayerAbilityRuntimeComponent::HandleDollTagChanged(
	const FGameplayTag Tag, int32 NewCount)
{
	OnDollActiveChanged.Broadcast(NewCount > 0);
}

void UPlayerAbilityRuntimeComponent::HandleUltimateTagChanged(
	const FGameplayTag Tag, int32 NewCount)
{
	const bool bUltimate = NewCount > 0;
	if (bUltimate)
	{
		// 保持原顺序：进入时先通知外观换成剑，再切换为终极技能组。
		OnUltimateFormChanged.Broadcast(true);
		SwitchAbilitySet(UltimateAbilitySet);
		return;
	}

	// 退出时先切回基础技能组，再通知外观恢复默认武器。
	SwitchAbilitySet(BaseAbilitySet);
	OnUltimateFormChanged.Broadcast(false);
}

void UPlayerAbilityRuntimeComponent::SetInterruptAbilityTags(const TArray<FGameplayTag>& InTags)
{
	InterruptAbilityTags = InTags;
}

void UPlayerAbilityRuntimeComponent::SetHeavyAttackThreshold(float InThreshold)
{
	HeavyAttackThreshold= InThreshold;
}

void UPlayerAbilityRuntimeComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

UAbilitySystemComponent* UPlayerAbilityRuntimeComponent::GetAbilitySystemComponent() const
{
    if (IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(GetOwner()))
    {
        return Interface->GetAbilitySystemComponent();
    }
    return nullptr;
}

void UPlayerAbilityRuntimeComponent::SendAbilityEvent(const FGameplayTag& EventTag, float Magnitude) const
{
	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		FGameplayEventData EventData;
		EventData.EventTag = EventTag;
		EventData.Instigator = GetOwner();
		EventData.EventMagnitude = Magnitude;
		AbilitySystemComponent->HandleGameplayEvent(EventTag,&EventData);
	}
}

void UPlayerAbilityRuntimeComponent::InterruptAbility(const FGameplayTag& AbilityTag) const
{
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (ASC->HasMatchingGameplayTag(State_Interruptible))
		{
			FGameplayTagContainer Container;
			Container.AddTag(AbilityTag);
			ASC->CancelAbilities(&Container);
		}
	}
}

//绑定Input事件
void UPlayerAbilityRuntimeComponent::BindSprintInput(
    UEnhancedInputComponent* EnhancedInputComponent, UInputAction* SprintAction)
{
    if (!EnhancedInputComponent || !SprintAction) return;

    EnhancedInputComponent->BindAction(
        SprintAction, ETriggerEvent::Started, this, &ThisClass::HandleSprintInput);
}

void UPlayerAbilityRuntimeComponent::BindWalkInput(
    UEnhancedInputComponent* EnhancedInputComponent, UInputAction* WalkAction)
{
    if (!EnhancedInputComponent || !WalkAction) return;

    EnhancedInputComponent->BindAction(
        WalkAction, ETriggerEvent::Started, this, &ThisClass::HandleWalkInput);
}

void UPlayerAbilityRuntimeComponent::BindJumpInput(
    UEnhancedInputComponent* EnhancedInputComponent, UInputAction* JumpAction)
{
    if (!EnhancedInputComponent || !JumpAction) return;

    EnhancedInputComponent->BindAction(
        JumpAction, ETriggerEvent::Started, this, &ThisClass::HandleJumpInput);
}

void UPlayerAbilityRuntimeComponent::BindAttackInput(
    UEnhancedInputComponent* EnhancedInputComponent, UInputAction* AttackAction)
{
    if (!EnhancedInputComponent || !AttackAction) return;

    EnhancedInputComponent->BindAction(
        AttackAction, ETriggerEvent::Started, this, &ThisClass::HandleAttackStarted);
    EnhancedInputComponent->BindAction(
        AttackAction, ETriggerEvent::Triggered, this, &ThisClass::HandleAttackHold);
    EnhancedInputComponent->BindAction(
        AttackAction, ETriggerEvent::Completed, this, &ThisClass::HandleAttackReleased);
}

void UPlayerAbilityRuntimeComponent::BindSkillInput(
    UEnhancedInputComponent* EnhancedInputComponent, UInputAction* SkillAction)
{
    if (!EnhancedInputComponent || !SkillAction) return;

    EnhancedInputComponent->BindAction(
        SkillAction, ETriggerEvent::Started, this, &ThisClass::HandleSkillInput);
}

void UPlayerAbilityRuntimeComponent::BindUltimateInput(
    UEnhancedInputComponent* EnhancedInputComponent, UInputAction* UltimateAction)
{
    if (!EnhancedInputComponent || !UltimateAction) return;

    EnhancedInputComponent->BindAction(
        UltimateAction, ETriggerEvent::Started, this, &ThisClass::HandleUltimateInput);
}

//Input事件

//攻击事件
void UPlayerAbilityRuntimeComponent::HandleAttackStarted(const FInputActionValue& InputEvent)
{
    AttackStartTime = GetWorld()->GetTimeSeconds();
}

void UPlayerAbilityRuntimeComponent::HandleAttackHold(const FInputActionValue& InputEvent)
{
    if (bHeavyAttackAutoTriggered)
    {
        return;
    }

    const float CurrentHoldTime = GetWorld()->GetTimeSeconds() - AttackStartTime;

    if (CurrentHoldTime >= HeavyAttackThreshold && GetAbilitySystemComponent())
    {
        bHeavyAttackAutoTriggered = true;
        SendAbilityEvent(Ability_Fight_HeavyBlow);
    }
}

void UPlayerAbilityRuntimeComponent::HandleAttackReleased(const FInputActionValue& InputEvent)
{
    if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
    {
        if (ASC->HasMatchingGameplayTag(Data_Attack))
        {
            if (ASC->HasMatchingGameplayTag(State_ContinuousInterruption))
            {
                SendAbilityEvent(Event_Attack);
                return;
            }

            if (ASC->HasMatchingGameplayTag(Data_StopGA))
            {
                FGameplayTagContainer Container;
                Container.AddTag(Ability_Fight_NormalAttack);
                ASC->CancelAbilities(&Container);
            }
        }

        if (!bHeavyAttackAutoTriggered)
        {
            SendAbilityEvent(Ability_Fight_NormalAttack);
        }
    }

    AttackStartTime = 0.f;
    bHeavyAttackAutoTriggered = false;
}

//移动事件
void UPlayerAbilityRuntimeComponent::HandleSprintInput(const FInputActionValue& InputEvent)
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC) return;

    const float Magnitude =
        ASC->HasMatchingGameplayTag(Data_Moving) ? 1.f : 0.f;

    SendAbilityEvent(Ability_Sprint, Magnitude);
}

void UPlayerAbilityRuntimeComponent::HandleWalkInput(const FInputActionValue& InputEvent)
{
    SendAbilityEvent(Ability_Walk);
}

void UPlayerAbilityRuntimeComponent::HandleJumpInput(const FInputActionValue& InputEvent)
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC) return;

    if (ASC->HasMatchingGameplayTag(Data_Jump))
    {
        return;
    }

    for (const FGameplayTag& Tag : InterruptAbilityTags)
    {
        InterruptAbility(Tag);
    }

    SendAbilityEvent(Ability_Jump);
}

void UPlayerAbilityRuntimeComponent::HandleSkillInput(const FInputActionValue& InputEvent)
{
    SendAbilityEvent(Ability_Skill);
}

void UPlayerAbilityRuntimeComponent::HandleUltimateInput(const FInputActionValue& InputEvent)
{
    SendAbilityEvent(Ability_Ultimate);
}

FActiveGameplayEffectHandle UPlayerAbilityRuntimeComponent::ApplyGameplayEffect(
    TSubclassOf<UGameplayEffect> EffectClass, float Level) const
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC || !EffectClass)
    {
        return FActiveGameplayEffectHandle();
    }

    FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
    FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(EffectClass, Level, ContextHandle);

    if (!SpecHandle.IsValid())
    {
        return FActiveGameplayEffectHandle();
    }

    return ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
}

void UPlayerAbilityRuntimeComponent::RemoveGameplayEffect(
    FActiveGameplayEffectHandle& Handle) const
{
    if (!Handle.IsValid())
    {
        return;
    }

    if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
    {
        ASC->RemoveActiveGameplayEffect(Handle);
    }

    Handle.Invalidate();
}

bool UPlayerAbilityRuntimeComponent::HasTag(const FGameplayTag& Tag) const
{
    const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    return ASC && ASC->HasMatchingGameplayTag(Tag);
}

void UPlayerAbilityRuntimeComponent::ApplyTrackedEffect(
    const FGameplayTag& BuffTag,
    TSubclassOf<UGameplayEffect> EffectClass)
{
    if (!BuffTag.IsValid() || !EffectClass)
    {
        return;
    }

    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC)
    {
        return;
    }

    // 同一个 BuffTag 只保留一个由本组件追踪的效果。
    // Map 里有记录但效果已经失效时先清掉旧记录；仍有效则直接返回，避免重复叠加。
    if (FActiveGameplayEffectHandle* ExistingHandle = TrackedEffectHandles.Find(BuffTag))
    {
        if (ExistingHandle->IsValid() && ASC->GetActiveGameplayEffect(*ExistingHandle))
        {
            return;
        }
        TrackedEffectHandles.Remove(BuffTag);
    }

    const FActiveGameplayEffectHandle Handle = ApplyGameplayEffect(EffectClass, 1.f);
    if (!Handle.IsValid())
    {
        return;
    }

    TrackedEffectHandles.Add(BuffTag, Handle);
}

void UPlayerAbilityRuntimeComponent::RemoveTrackedEffect(
    const FGameplayTag& BuffTag)
{
    FActiveGameplayEffectHandle Handle;
    if (!TrackedEffectHandles.RemoveAndCopyValue(BuffTag, Handle))
    {
        return;
    }

    // 先移出 Map 再移除效果，避免移除回调触发时重入修改 Map。
    RemoveGameplayEffect(Handle);
}

void UPlayerAbilityRuntimeComponent::HandleActiveEffectRemoved(
    const FActiveGameplayEffect& RemovedEffect)
{
    for (auto It = TrackedEffectHandles.CreateIterator(); It; ++It)
    {
        if (It.Value() == RemovedEffect.Handle)
        {
            It.RemoveCurrent();
        }
    }
}
