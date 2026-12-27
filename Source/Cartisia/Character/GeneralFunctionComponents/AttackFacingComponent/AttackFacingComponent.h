// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AttackFacingComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class CARTISIA_API UAttackFacingComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UAttackFacingComponent();
	
	//角色战斗转向
	UFUNCTION(BlueprintPure, Category="Combat")
	FVector GetAttackDirection(bool bEnemyInfluence) const;
	
	// 正面攻击方向（public：AN_AttackFacing 通知要调）
	UFUNCTION(BlueprintCallable, Category="Combat")
	void FaceAttackDirection(bool bInstant = true ,bool bEnemyInfluence = true);
	
	// 按指定的世界方向转向；只取水平方向，忽略输入里的 Z。
	UFUNCTION(BlueprintCallable, Category="Combat")
	void FaceDirection(const FVector& WorldDirection, bool bInstant = true);
	
	//范围检测
	UFUNCTION(BlueprintCallable, Category="Combat")
	FVector RangeDetection() const;
	
	// 圆形检测半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Targeting", meta=(ClampMin="0.0"))
	float DetectionRadius = 600.f;
	
	//目标位置
	UPROPERTY(EditAnywhere)
	FVector DestinationLocation= FVector::ZeroVector;
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
