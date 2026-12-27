// Fill out your copyright notice in the Description page of Project Settings.

#include "AN_AttackFacing.h"

#include "Cartisia/Character/GeneralFunctionComponents/AttackFacingComponent/AttackFacingComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"

void UAN_AttackFacing::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                              const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// 防御：预览、销毁帧、蓝图层骨骼网格体都可能传空
	if (!MeshComp)
	{
		return;
	}

	AActor* Owner = MeshComp->GetOwner();
	if (!Owner)
	{
		return;
	}

	// 模拟端不自己转：朝向由服务器/自主端复制过来，否则两边打架会抖
	if (Owner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		return;
	}

	// 编辑器预览 / Sequencer 里不执行真实逻辑
	if (!Owner->GetWorld() || !Owner->GetWorld()->IsGameWorld())
	{
		return;
	}

	if (const ACharacter* Hero = Cast<ACharacter>(Owner))
	{
		if (UAttackFacingComponent* AttackFacingComponent= Hero->FindComponentByClass<UAttackFacingComponent>())
		{
			AttackFacingComponent->FaceAttackDirection(bInstant, EnemyInfluence);
		}
		
	}
}

FString UAN_AttackFacing::GetNotifyName_Implementation() const
{
	return TEXT("攻击首帧转向");
}