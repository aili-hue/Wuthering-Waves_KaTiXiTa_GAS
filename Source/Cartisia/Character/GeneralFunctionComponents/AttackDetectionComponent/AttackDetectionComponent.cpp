// Fill out your copyright notice in the Description page of Project Settings.


#include "AttackDetectionComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Cartisia/AbilitySystem/CartisiaGameplayTags.h"
#include "Cartisia/AttributeSet/PlayerAttributes.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "Cartisia/GameplayEffect/GE_Damage.h"
#include "Cartisia/Character/EnemyCharacter/Enemy.h"


// Sets default values for this component's properties
UAttackDetectionComponent::UAttackDetectionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	DamageEffectClass = UGE_Damage::StaticClass();
}


TArray<AActor*> UAttackDetectionComponent::RadiographicTesting()
{
	TArray<AActor*> DetectedActors;

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return DetectedActors;
	}

	const FVector Direction = Owner->GetActorForwardVector();

	// 默认回退到角色中心，只有配置的插槽真实存在时才使用插槽位置
	FVector Start = Owner->GetActorLocation();
	if (!SocketName.IsNone())
	{
		if (USkeletalMeshComponent* MeshComp = Owner->FindComponentByClass<USkeletalMeshComponent>())
		{
			if (MeshComp->DoesSocketExist(SocketName))
			{
				Start = MeshComp->GetSocketTransform(SocketName, RTS_World).GetLocation();
			}
		}
	}

	Start += Direction * ForwardOffset;
	const FVector End = Start + Direction * TraceDistance;

	// 只查询对象类型为 Pawn 的目标
	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

	// 忽略角色自身的碰撞体
	FCollisionQueryParams QueryParams(
		SCENE_QUERY_STAT(AttackDetectionTrace), false, Owner);

	TArray<FHitResult> HitResults;
	if (TraceRadius > 0.f)
	{
		// 动画挥砍时手部插槽并不总在敌人正前方，用带半径的球体扫掠避免细线从胶囊旁边擦过。
		World->SweepMultiByObjectType(
			HitResults,
			Start,
			End,
			FQuat::Identity,
			ObjectQueryParams,
			FCollisionShape::MakeSphere(TraceRadius),
			QueryParams);
	}
	else
	{
		World->LineTraceMultiByObjectType(
			HitResults,
			Start,
			End,
			ObjectQueryParams,
			QueryParams);
	}

	if (HitResults.Num() == 0 && !bLoggedMissContext)
	{
		bLoggedMissContext = true;
		TArray<AEnemy*> Enemies;
		for (TActorIterator<AEnemy> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				Enemies.Add(*It);
			}
		}
	}

	// 同一个敌人可能有多个组件命中，按 Actor 去重
	TSet<AActor*> SeenActors;
	for (const FHitResult& Hit : HitResults)
	{
		AActor* Target = Hit.GetActor();
		if (!IsValidTarget(Target) || SeenActors.Contains(Target))
		{
			continue;
		}

		SeenActors.Add(Target);
		DetectedActors.Add(Target);
	}

	if (!bLoggedFirstTick)
	{
		bLoggedFirstTick = true;
	}
	if (HitResults.Num() > 0 && !bLoggedFirstPositive)
	{
		bLoggedFirstPositive = true;
	}

#if ENABLE_DRAW_DEBUG
	if (bDrawDebug)
	{
		DrawDebugLine(World, Start, End, FColor::Yellow, false, 1.f, 0, 2.f);
		DrawDebugPoint(World, Start, 10.f, FColor::Green, false, 1.f);
		DrawDebugPoint(World, End, 10.f, FColor::Red, false, 1.f);
		if (TraceRadius > 0.f)
		{
			const FColor ShapeColor = DetectedActors.Num() > 0 ? FColor::Green : FColor::Orange;
			DrawDebugSphere(World, Start, TraceRadius, 12, ShapeColor, false, 1.f, 0, 1.5f);
			DrawDebugSphere(World, End, TraceRadius, 12, ShapeColor, false, 1.f, 0, 1.5f);
		}
	}
#endif

	return DetectedActors;
}

void UAttackDetectionComponent::BeginAttackWindow(float Interval)
{
	EndAttackWindow();
	bLoggedMissContext = false;
	bLoggedFirstTick = false;
	bLoggedFirstPositive = false;
	GetWorld()->GetTimerManager().SetTimer(DetectionTimerHandle,this,&ThisClass::OnDetectionTick,Interval,true,0.f);
}

void UAttackDetectionComponent::EndAttackWindow()
{
	GetWorld()->GetTimerManager().ClearTimer(DetectionTimerHandle);
	
	//重置收获
	HitRecords.Reset();
}

void UAttackDetectionComponent::OnDetectionTick()
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner) || !GetWorld())
	{
		EndAttackWindow();
		return;
	}

	//收获这一次的攻击目标
	TArray<AActor*> Targets = RadiographicTesting();

	for (AActor* Target : Targets)
	{
		if (!HitRecords.Contains(Target))
		{
			HitRecords.Add(Target);
			ApplyDamage(Target);
		}
		
	}

}

void UAttackDetectionComponent::SetAttackMagnification(float NewMagnification)
{
	AttackMagnification = FMath::Max(0.f, NewMagnification);
}

float UAttackDetectionComponent::GetAttackMagnification() const
{
	return AttackMagnification;
}

void UAttackDetectionComponent::ApplyDamage(AActor* Target)
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner) || !IsValid(Target) || !DamageEffectClass)
	{
		return;
	}

	UAbilitySystemComponent* SourceASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Owner);
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!SourceASC || !TargetASC)
	{
		return;
	}

	FGameplayEffectContextHandle ContextHandle = SourceASC->MakeEffectContext();
	ContextHandle.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle =
		SourceASC->MakeOutgoingSpec(DamageEffectClass, 1.f, ContextHandle);
	if (!SpecHandle.IsValid())
	{
		return;
	}

	// 最终伤害 = 基础伤害 × 当前招式倍率；GE_Damage 对 HP 做加法修改，所以传入负数。
	const float FinalDamage = BaseDamage * AttackMagnification;
	SpecHandle.Data->SetSetByCallerMagnitude(CartisiaGameplayTags::Data_Damage, -FMath::Max(FinalDamage, 0.f));

	TargetASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
}

bool UAttackDetectionComponent::IsValidTarget(AActor* Target) const
{
	if (!IsValid(Target) || Target == GetOwner())
	{
		return false;
	}

	//对方是否有 GAS
	UAbilitySystemComponent* TargetASC =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!TargetASC)
	{
		return false;
	}

	//对方是否有玩家属性
	const UPlayerAttributes* TargetAttributes = TargetASC->GetSet<UPlayerAttributes>();
	if (!TargetAttributes)
	{
		return false;
	}

	//如果对方是敌人并且 HP 不为0
	return TargetAttributes->GenreEnum == EGenreEnum::Enemy && TargetAttributes->GetHP() > 0.f;
}

// Called when the game starts
void UAttackDetectionComponent::BeginPlay()
{
	Super::BeginPlay();
	
}


// Called every frame
void UAttackDetectionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}
