// Fill out your copyright notice in the Description page of Project Settings.


#include "AN_WeaponTransparency.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"


void UAN_WeaponTransparency::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (AActor* Owner= MeshComp ? MeshComp->GetOwner() : nullptr)
	{
		TArray<AActor*>AttachedActors;
		Owner->GetAttachedActors(AttachedActors);
		for (AActor* AttachedActor : AttachedActors)
		{
			if (AttachedActor->ActorHasTag(TagName) || !HiddenWeapon.IsValid())
			{
				HiddenWeapon=AttachedActor;
				bSavedHidden = AttachedActor->IsHidden();
				AttachedActor->SetActorHiddenInGame(false);
				break;
			}
		}
	}
	
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UAN_WeaponTransparency::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (AActor* Weapon = HiddenWeapon.Get())
	{
		Weapon->SetActorHiddenInGame(bSavedHidden);
	}
	HiddenWeapon.Reset();
	
	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
