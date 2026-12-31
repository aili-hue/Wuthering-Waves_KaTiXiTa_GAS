#include "Cartisia/AbilitySystem/CartisiaGameplayTags.h"

namespace CartisiaGameplayTags
{
	// State
	UE_DEFINE_GAMEPLAY_TAG(State_Interruptible, "State.Interruptible");
	UE_DEFINE_GAMEPLAY_TAG(State_ContinuousInterruption, "State.ContinuousInterruption");
	UE_DEFINE_GAMEPLAY_TAG(State_Visual_Doll, "State.Visual.Doll");
	UE_DEFINE_GAMEPLAY_TAG(State_Form_Ultimate, "State.Form.Ultimate");
	// Ability
	UE_DEFINE_GAMEPLAY_TAG(Ability_Sprint, "Ability.Sprint");
	UE_DEFINE_GAMEPLAY_TAG(Ability_StopWalking, "Ability.StopWalking");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Walk, "Ability.Walk");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Jump, "Ability.Jump");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Landed, "Ability.Landed");
	UE_DEFINE_GAMEPLAY_TAG(Ability_DoubleJump, "Ability.DoubleJump");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Skill, "Ability.Skill");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Ultimate, "Ability.Ultimate");
	UE_DEFINE_GAMEPLAY_TAG(Ability_SpecialMoveContinuation, "Ability.SpecialMoveContinuation");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Fight_NormalAttack, "Ability.Fight.NormalAttack");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Fight_HeavyBlow, "Ability.Fight.HeavyBlow");

	// Data
	UE_DEFINE_GAMEPLAY_TAG(Data_Stop, "Data.Stop");
	UE_DEFINE_GAMEPLAY_TAG(Data_Landed, "Data.Landed");
	UE_DEFINE_GAMEPLAY_TAG(Data_Falling, "Data.Airborne.Falling");
	UE_DEFINE_GAMEPLAY_TAG(Data_Moving, "Data.Moving");
	UE_DEFINE_GAMEPLAY_TAG(Data_Attack, "Data.Attack");
	UE_DEFINE_GAMEPLAY_TAG(Data_StopGA, "Data.StopGA");
	UE_DEFINE_GAMEPLAY_TAG(Data_Jump, "Data.Jump");
	UE_DEFINE_GAMEPLAY_TAG(Data_Flying, "Data.Airborne.Flying");
	UE_DEFINE_GAMEPLAY_TAG(Data_Damage, "Data.Damage");

	// Event
	UE_DEFINE_GAMEPLAY_TAG(Event_EndAbilityJump, "Event.EndAbilityJump");
	UE_DEFINE_GAMEPLAY_TAG(Event_Attack, "Event.Attack");
}
