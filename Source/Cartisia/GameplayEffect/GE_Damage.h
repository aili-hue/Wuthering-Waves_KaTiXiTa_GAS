// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_Damage.generated.h"

/**
 * 瞬时伤害效果：对目标的 HP 做加法修改，数值由 Data.Damage 的 SetByCaller 传入（传入负数）。
 */
UCLASS(BlueprintType)
class CARTISIA_API UGE_Damage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_Damage();
};
