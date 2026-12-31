// Fill out your copyright notice in the Description page of Project Settings.


#include "AN_HitDetection.h"

#include "Components/SkeletalMeshComponent.h"
#include "Cartisia/Character/GeneralFunctionComponents/AttackDetectionComponent/AttackDetectionComponent.h"

void UAN_HitDetection::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
                                   const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	
	
	if (AActor* Actor = MeshComp->GetOwner())
	{
		if (UAttackDetectionComponent* AttackDetectionComponent=Actor->FindComponentByClass<UAttackDetectionComponent>())
		{
			if (!slotName.IsNone())
			{
				AttackDetectionComponent->SocketName= slotName;
			}
			AttackDetectionComponent->bDrawDebug = bTEST;
			AttackDetectionComponent->BeginAttackWindow(Frequency);
		}
	
	}
}

void UAN_HitDetection::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	
	if (MeshComp)
	{
		if (AActor* Actor = MeshComp->GetOwner())
		{
			if (UAttackDetectionComponent* AttackDetectionComponent = Actor->FindComponentByClass<UAttackDetectionComponent>())
			{
				AttackDetectionComponent->EndAttackWindow();
			}
		}
	}
	Super::NotifyEnd(MeshComp, Animation, EventReference);

}
