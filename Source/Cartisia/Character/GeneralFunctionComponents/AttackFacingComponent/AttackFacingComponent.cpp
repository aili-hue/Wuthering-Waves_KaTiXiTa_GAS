// Fill out your copyright notice in the Description page of Project Settings.


#include "AttackFacingComponent.h"

#include "GameFramework/Character.h"

// Sets default values for this component's properties
UAttackFacingComponent::UAttackFacingComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}

FVector UAttackFacingComponent::GetAttackDirection() const
{
	//  索敌目标优先:有锁就打锁的那个
	/*if (AActor* Target = GetLockOnTarget())
	{
		FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
		ToTarget.Z = 0.f;                      
		if (!ToTarget.IsNearlyZero(1.f))
		{
			return ToTarget.GetSafeNormal();
		}
	}*/

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)return FVector::ZeroVector;
	
	//玩家按了方向就以输入为准
	FVector InputDir = Character->GetLastMovementInputVector();
	InputDir.Z= 0.f;
	if (!InputDir.IsNearlyZero(0.1f))
	{
		return InputDir.GetSafeNormal();
	}
	
	//什么都没按，就保持现在的朝向
	return Character->GetActorForwardVector().GetSafeNormal2D();
}

void UAttackFacingComponent::FaceAttackDirection(bool bInstant)
{
	FaceDirection(GetAttackDirection(), bInstant);
}

void UAttackFacingComponent::FaceDirection(const FVector& WorldDirection, bool bInstant)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	FVector Dir = WorldDirection;
	Dir.Z = 0.f;

	if (Dir.IsNearlyZero(0.1f))
	{
		return;
	}

	Dir.Normalize();

	const FRotator TargetRot(0.f, Dir.Rotation().Yaw, 0.f);

	if (bInstant)
	{
		Character->SetActorRotation(TargetRot);
	}
	else
	{
		Character->SetActorRotation(FMath::RInterpConstantTo(
			Character->GetActorRotation(),
			TargetRot,
			GetWorld()->GetDeltaSeconds(),
			720.f));
	}
}


// Called when the game starts
void UAttackFacingComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UAttackFacingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

