// Fill out your copyright notice in the Description page of Project Settings.

#include "Cartisia/GameplayEffect/GE_Damage.h"
#include "Cartisia/AbilitySystem/CartisiaGameplayTags.h"
#include "Cartisia/AttributeSet/PlayerAttributes.h"

UGE_Damage::UGE_Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayModifierInfo HPModifier;
	HPModifier.Attribute = UPlayerAttributes::GetHPAttribute();
	HPModifier.ModifierOp = EGameplayModOp::Additive;

	FSetByCallerFloat DamageMagnitude;
	DamageMagnitude.DataTag = CartisiaGameplayTags::Data_Damage;
	HPModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(DamageMagnitude);

	Modifiers.Add(HPModifier);
}
