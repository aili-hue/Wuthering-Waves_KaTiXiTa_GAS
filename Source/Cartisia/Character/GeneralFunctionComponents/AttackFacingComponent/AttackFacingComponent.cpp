// Fill out your copyright notice in the Description page of Project Settings.


#include "AttackFacingComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Cartisia/AttributeSet/PlayerAttributes.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetSystemLibrary.h"

// Sets default values for this component's properties
UAttackFacingComponent::UAttackFacingComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}

FVector UAttackFacingComponent::GetAttackDirection(bool bEnemyInfluence) const
{

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)return FVector::ZeroVector;
	
	if (bEnemyInfluence)
	{
		//范围内有敌人时，优先朝最近的敌人
		const FVector EnemyDir = RangeDetection();
		if (!EnemyDir.IsNearlyZero())
		{
			return EnemyDir;
		}
		
	}
	
	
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

void UAttackFacingComponent::FaceAttackDirection(bool bInstant ,bool bEnemyInfluence)
{
	FaceDirection(GetAttackDirection(bEnemyInfluence), bInstant);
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

//计算范围内最近的类的方向
FVector UAttackFacingComponent::RangeDetection() const
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetWorld() || DetectionRadius <= 0.f)
	{
		return FVector::ZeroVector;
	}

	//只寻找 Pawn 类
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	//排除类
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(Owner);

	//被扫描到的类
	TArray<AActor*> Overlaps;
	
	//自身位置
	const FVector OwnerLocation = Owner->GetActorLocation();

	UKismetSystemLibrary::SphereOverlapActors(
		Owner,
		OwnerLocation,
		DetectionRadius,
		ObjectTypes,
		AActor::StaticClass(),
		ActorsToIgnore,
		Overlaps);
	
	//每次检测都重新选一次最近的敌人，不保存上一次的结果
	AActor* TargetActor = nullptr;
	float TargetDist = TNumericLimits<float>::Max();
	
	for (AActor* Candidate : Overlaps)
	{
		if (!IsValid(Candidate) || Candidate == Owner || Candidate->IsActorBeingDestroyed())
		{
			continue;
		}
		
		// 通过 GAS 属性筛选敌人
		const IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Candidate);
		UAbilitySystemComponent* ASC = AbilityInterface ? AbilityInterface->GetAbilitySystemComponent() : nullptr;
		const UPlayerAttributes* Attributes = ASC ? ASC->GetSet<UPlayerAttributes>() : nullptr;
		if (!Attributes ||
			Attributes->GenreEnum != EGenreEnum::Enemy ||
			Attributes->GetHP() <= 0.f)
		{
			continue;
		}

		const float Distance2D = FVector::DistSquared2D(OwnerLocation, Candidate->GetActorLocation());

		//如果有更近则覆盖距离和最近目标
		if (Distance2D < TargetDist)
		{
			TargetDist = Distance2D;
			TargetActor = Candidate;
		}
	}

	//范围内没有敌人
	if (!TargetActor)
	{
		return FVector::ZeroVector;
	}

	//计算自身指向最近敌人的水平方向
	FVector ToTarget = TargetActor->GetActorLocation() - OwnerLocation;
	ToTarget.Z = 0.f;
	if (ToTarget.IsNearlyZero(1.f))
	{
		return FVector::ZeroVector;
	}

	return ToTarget.GetSafeNormal();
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
