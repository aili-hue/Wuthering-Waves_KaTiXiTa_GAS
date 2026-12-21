// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerAbilityRuntimeComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "EnhancedInputComponent.h"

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
		const FGameplayTag InterruptibleTag = FGameplayTag::RequestGameplayTag(FName("State.Interruptible"));
		if (ASC->HasMatchingGameplayTag(InterruptibleTag))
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
        SendAbilityEvent(
            FGameplayTag::RequestGameplayTag(FName("Ability.Fight.HeavyBlow")));
    }
}

void UPlayerAbilityRuntimeComponent::HandleAttackReleased(const FInputActionValue& InputEvent)
{
    if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
    {
        const FGameplayTag DataAttack =
            FGameplayTag::RequestGameplayTag(FName("Data.Attack"));
        const FGameplayTag Continuous =
            FGameplayTag::RequestGameplayTag(FName("State.ContinuousInterruption"));
        const FGameplayTag DataStopGA =
            FGameplayTag::RequestGameplayTag(FName("Data.StopGA"));
        const FGameplayTag NormalAttack =
            FGameplayTag::RequestGameplayTag(FName("Ability.Fight.NormalAttack"));
        const FGameplayTag EventAttack =
            FGameplayTag::RequestGameplayTag(FName("Event.Attack"));

        if (ASC->HasMatchingGameplayTag(DataAttack))
        {
            if (ASC->HasMatchingGameplayTag(Continuous))
            {
                SendAbilityEvent(EventAttack);
                return;
            }

            if (ASC->HasMatchingGameplayTag(DataStopGA))
            {
                FGameplayTagContainer Container;
                Container.AddTag(NormalAttack);
                ASC->CancelAbilities(&Container);
            }
        }

        if (!bHeavyAttackAutoTriggered)
        {
            SendAbilityEvent(NormalAttack);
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

    const FGameplayTag MovingTag =
        FGameplayTag::RequestGameplayTag(FName("Data.Moving"));

    const float Magnitude =
        ASC->HasMatchingGameplayTag(MovingTag) ? 1.f : 0.f;

    const FGameplayTag SprintTag =
        FGameplayTag::RequestGameplayTag(FName("Ability.Sprint"));

    SendAbilityEvent(SprintTag, Magnitude);
}

void UPlayerAbilityRuntimeComponent::HandleWalkInput(const FInputActionValue& InputEvent)
{
    SendAbilityEvent(FGameplayTag::RequestGameplayTag(FName("Ability.Walk")));
}

void UPlayerAbilityRuntimeComponent::HandleJumpInput(const FInputActionValue& InputEvent)
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC) return;

    const FGameplayTag JumpBlockTag =
        FGameplayTag::RequestGameplayTag(FName("Data.Jump"));

    if (ASC->HasMatchingGameplayTag(JumpBlockTag))
    {
        return;
    }

    for (const FGameplayTag& Tag : InterruptAbilityTags)
    {
        InterruptAbility(Tag);
    }

    SendAbilityEvent(FGameplayTag::RequestGameplayTag(FName("Ability.Jump")));
}

void UPlayerAbilityRuntimeComponent::HandleSkillInput(const FInputActionValue& InputEvent)
{
    SendAbilityEvent(FGameplayTag::RequestGameplayTag(FName("Ability.Skill")));
}

void UPlayerAbilityRuntimeComponent::HandleUltimateInput(const FInputActionValue& InputEvent)
{
    SendAbilityEvent(FGameplayTag::RequestGameplayTag(FName("Ability.Ultimate")));
}