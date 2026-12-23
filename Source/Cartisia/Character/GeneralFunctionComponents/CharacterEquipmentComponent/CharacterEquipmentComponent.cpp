// Fill out your copyright notice in the Description page of Project Settings.

#include "CharacterEquipmentComponent.h"
#include "Cartisia/Actor/Arms/Actor_Arms.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"

UCharacterEquipmentComponent::UCharacterEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCharacterEquipmentComponent::SetupEquipment(USkeletalMeshComponent* InCharacterMesh,
	USkeletalMeshComponent* InWeaponMesh,
	USkeletalMeshComponent* InDollMesh)
{
	CharacterMesh = InCharacterMesh;
	WeaponMeshComponent = InWeaponMesh;
	DollMeshComponent = InDollMesh;
}

void UCharacterEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	// 娃娃模型只在显式进入对应外观后才显示。
	if (DollMeshComponent)
	{
		DollMeshComponent->SetVisibility(false, false);
	}
}

void UCharacterEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(AttachmentActor))
	{
		AttachmentActor->Destroy();
	}
	AttachmentActor = nullptr;
	bWeaponHiddenCacheValid = false;

	Super::EndPlay(EndPlayReason);
}

void UCharacterEquipmentComponent::SpawnAttachmentActor(TSubclassOf<AActor> ActorClass, FName SocketName)
{
	if (!ActorClass)
	{
		return;
	}

	if (IsValid(AttachmentActor))
	{
		AttachmentActor->Destroy();
	}
	AttachmentActor = nullptr;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnInfo;
	SpawnInfo.Owner = GetOwner();
	SpawnInfo.Instigator = Cast<APawn>(GetOwner());
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AttachmentActor = World->SpawnActor<AActor>(ActorClass, SpawnInfo);
	if (!AttachmentActor)
	{
		return;
	}

	if (CharacterMesh)
	{
		AttachmentActor->AttachToComponent(CharacterMesh,
			FAttachmentTransformRules::SnapToTargetIncludingScale, SocketName);
	}

	// 给"武器隐藏"动画通知用：生成的武器 Actor 统一打 Tag，换武器/终极形态都会继承。
	AttachmentActor->Tags.AddUnique(TEXT("Weapon"));
}

void UCharacterEquipmentComponent::SetWeaponHidden(bool bInHidden)
{
	if (bInHidden)
	{
		// 只记录一次，避免连续隐藏时把 false 当成原状态。
		if (WeaponMeshComponent && !bWeaponHiddenCacheValid)
		{
			bWeaponMeshVisibleCache = WeaponMeshComponent->IsVisible();
			bWeaponHiddenCacheValid = true;
		}

		if (IsValid(AttachmentActor))
		{
			AttachmentActor->SetActorHiddenInGame(true);
		}
		if (WeaponMeshComponent)
		{
			WeaponMeshComponent->SetVisibility(false, true);
		}
		return;
	}

	if (IsValid(AttachmentActor))
	{
		AttachmentActor->SetActorHiddenInGame(false);
	}
	if (WeaponMeshComponent && bWeaponHiddenCacheValid)
	{
		WeaponMeshComponent->SetVisibility(bWeaponMeshVisibleCache, true);
		bWeaponHiddenCacheValid = false;
	}
}

void UCharacterEquipmentComponent::SetDollActive(bool bInDollActive)
{
	if (AActor_Arms* Arms = Cast<AActor_Arms>(AttachmentActor))
	{
		if (Arms->SkeletalMeshComponent)
		{
			Arms->SkeletalMeshComponent->SetVisibility(!bInDollActive);
		}
	}

	if (DollMeshComponent)
	{
		DollMeshComponent->SetVisibility(bInDollActive);
	}
}
