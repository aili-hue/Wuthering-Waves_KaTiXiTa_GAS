// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AttackDetectionComponent.generated.h"

class UGameplayEffect;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class CARTISIA_API UAttackDetectionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UAttackDetectionComponent();
	
	// 角色骨骼插槽名；留空时回退到角色中心
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AttackDetection|Socket")
	FName SocketName = NAME_None;
	
	// 射线起点（插槽位置）再沿角色前方偏移的距离
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AttackDetection|Trace")
	float ForwardOffset = 0.f;

	// 射线沿角色前方检测的距离
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AttackDetection|Trace", meta=(ClampMin="0.0"))
	float TraceDistance = 100.f;

	// 球形扫掠半径；0 表示退回无限细的射线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AttackDetection|Trace", meta=(ClampMin="0.0"))
	float TraceRadius = 60.f;

	// 命中敌人时使用的伤害 GameplayEffect
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AttackDetection|Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	// 伤害基数，最终伤害 = BaseDamage * 当前攻击GA传入的倍率
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AttackDetection|Damage", meta=(ClampMin="0.0"))
	float BaseDamage = 10.f;

	// 当前招式倍率，由攻击 GA 在播放蒙太奇前写入
	UPROPERTY(BlueprintReadOnly, Category="AttackDetection|Damage")
	float AttackMagnification = 1.f;

	UFUNCTION(BlueprintCallable, Category="AttackDetection|Damage")
	void SetAttackMagnification(float NewMagnification);

	UFUNCTION(BlueprintPure, Category="AttackDetection|Damage")
	float GetAttackMagnification() const;

	// 绘制射线，方便在运行时调整数值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AttackDetection|Debug")
	bool bDrawDebug = false;
	
	// 从插槽沿角色前方发射球 swept 检测，返回命中的去重敌人
	UFUNCTION(BlueprintCallable, Category="AttackDetection")
	TArray<AActor*> RadiographicTesting();

	//定时器
	FTimerHandle DetectionTimerHandle;
	
	//循环检测
	void BeginAttackWindow(float Interval);
	void EndAttackWindow();

	void OnDetectionTick();          // 定时器回调
	void ApplyDamage(AActor* Target); // 把伤害交给 GAS
	
	UPROPERTY()
	TSet<TWeakObjectPtr<const AActor>> HitRecords;
	
private:
	bool IsValidTarget(AActor* Target) const;
	bool bLoggedMissContext = false;
	bool bLoggedFirstTick = false;
	bool bLoggedFirstPositive = false;
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
