// Fill out your copyright notice in the Description page of Project Settings.


#include "GA_FallingAttack.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UGA_FallingAttack::UGA_FallingAttack()
{
	InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UGA_FallingAttack::PlayMontage(UAnimMontage* MontageToPlay)
{
	if (MontageToPlay)
	{
		if (UAbilityTask_PlayMontageAndWait* PlayMontageAndWait = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this,NAME_None, MontageToPlay,1.f,NAME_None))
		{
			PlayMontageAndWait->OnBlendOut.AddDynamic(this,&ThisClass::PlayLoopAnimMontage);
			PlayMontageAndWait->OnInterrupted.AddDynamic(this,&ThisClass::EndAttack);
			PlayMontageAndWait->ReadyForActivation();
		}
	}
	
}

void UGA_FallingAttack::PlayLoopAnimMontage()
{
	if (!LoopAnimMontage)
	{
		//漏配循环动画时兜底结束，否则能力会一直挂着、重力停在 FallingVelocity
		EndAttack();
		return;
	}
	
	if (UAbilityTask_PlayMontageAndWait* PlayMontageAndWait = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this,NAME_None, LoopAnimMontage,1.f,NAME_None))
	{
		//落地阶段循环会被落地动画顶掉, 只有空中被打断才结束技能
		PlayMontageAndWait->OnInterrupted.AddDynamic(this,&ThisClass::OnLoopMontageInterrupted);
		PlayMontageAndWait->ReadyForActivation();
		
		//增加重力让下落速度更快更顺畅
		if (ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
		{
			Character->GetCharacterMovement()->GravityScale= FallingVelocity;
		}
	}
}

void UGA_FallingAttack::EndAttack()
{
	if (!bCanEndAbility)return;
	EndAbility(CurrentSpecHandle,CurrentActorInfo,CurrentActivationInfo,true,true);
}

void UGA_FallingAttack::OnLoopMontageInterrupted()
{
	
	if (!bCanEndAbility)return;

	if (const ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		if (Character->GetCharacterMovement()->IsMovingOnGround())
		{
			return;
		}
	}
	EndAttack();
}

void UGA_FallingAttack::EndAnimMontageAttack()
{
	EndAbility(CurrentSpecHandle,CurrentActorInfo,CurrentActivationInfo,true,true);
}

void UGA_FallingAttack::PlayEndAnimMontage(FGameplayTag EndTag, int32 Number)
{
	if (Number> 0)
	{
		//标签增加=刚进入Falling(角色刚离地)，说明还在空中，继续等下坠/落地，不能在这里结束
		return;
	}
	bCanEndAbility= false;
	if (UAbilityTask_PlayMontageAndWait* PlayMontageAndWait = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this,NAME_None, EndAnimMontage,1.f,NAME_None))
	{
		PlayMontageAndWait->OnCompleted.AddDynamic(this,&ThisClass::EndAnimMontageAttack);
		PlayMontageAndWait->OnInterrupted.AddDynamic(this,&ThisClass::EndAnimMontageAttack);
		PlayMontageAndWait->ReadyForActivation();
	}
}

void UGA_FallingAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                        const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                        const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	//记录激活前的重力倍率，结束技能时原样还原
	if (const ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		SavedGravityScale = Character->GetCharacterMovement()->GravityScale;
	}
	
	PlayMontage(JumpAnimMontage);
	
	if (UAbilitySystemComponent* ASC= GetAbilitySystemComponentFromActorInfo())
	{
		if (EffectClass)
		{
			ASC->RemoveActiveGameplayEffectBySourceEffect(EffectClass, ASC);
		}
		EndHandle= ASC->RegisterGameplayTagEvent(Data_FallingTag).AddUObject(this,&ThisClass::PlayEndAnimMontage);
	}
}

void UGA_FallingAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	//OnCompleted/OnInterrupted都会走到这里, 加个重入保护
	if (!IsActive())return;
	bCanEndAbility= true;
	//回复激活前的下落速度
	if (ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		Character->GetCharacterMovement()->GravityScale= SavedGravityScale;
	}
	
	if (UAbilitySystemComponent* ASC= GetAbilitySystemComponentFromActorInfo())
	{
		ASC->RegisterGameplayTagEvent(Data_FallingTag).Remove(EndHandle);
	}
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}