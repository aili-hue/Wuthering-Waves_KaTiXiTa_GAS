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
	FVector GetAttackDirection() const;
	
	// 正面攻击方向（public：AN_AttackFacing 通知要调）
	UFUNCTION(BlueprintCallable, Category="Combat")
	void FaceAttackDirection(bool bInstant = true);
	
	// 按指定的世界方向转向；只取水平方向，忽略输入里的 Z。
	UFUNCTION(BlueprintCallable, Category="Combat")
	void FaceDirection(const FVector& WorldDirection, bool bInstant = true);
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
