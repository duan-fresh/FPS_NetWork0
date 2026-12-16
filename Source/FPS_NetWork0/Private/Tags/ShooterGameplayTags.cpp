#include "Tags/ShooterGameplayTags.h"


namespace WeaponTypeTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_WeaponType_None,"Weapon.Type.None","No Weapon Type");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_WeaponType_Rifle,"Weapon.Type.Rifle","Rifle Weapon Type");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_WeaponType_Pistol,"Weapon.Type.Pistol","Pistol Weapon Type");
}

//Modify//{BadHandling}：应该为示例项目中如同标签一样建立好命名空间分层，而不是以下划线_
namespace FPSTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_Smoke, "Ability.Smoke", "烟雾弹能力：按键激活，ServerOnly");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_Dash, "Ability.Dash", "推进冲刺能力：按键激活");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_ShieldSurge, "Ability.ShieldSurge", "纳米护盾超充能力：回盾并净化燃烧");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_EMP, "Ability.EMP", "脉冲震荡雷能力：范围破盾伤害与减速");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_TacticalScan, "Ability.TacticalScan", "战术声呐扫描能力：范围透视高亮");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Ability_ActivateOnGiven, "Ability.ActivateOnGiven", "带此标签的能力在被授予时自动激活");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Cooldown_Smoke, "Cooldown.Smoke", "烟雾弹冷却中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Cooldown_Dash, "Cooldown.Dash", "推进冲刺冷却中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Cooldown_ShieldSurge, "Cooldown.ShieldSurge", "纳米护盾超充冷却中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Cooldown_EMP, "Cooldown.EMP", "脉冲震荡雷冷却中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Cooldown_TacticalScan, "Cooldown.TacticalScan", "战术声呐扫描冷却中");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Data_Damage_Bullet, "Data.Damage.Bullet", "SetByCaller：子弹直击伤害（负值）");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Data_Damage_Fire, "Data.Damage.Fire", "SetByCaller：持续伤害每跳伤害（负值）");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Data_Damage_EMP, "Data.Damage.EMP", "SetByCaller：脉冲震荡雷伤害（负值）");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Dead, "State.Dead", "已死亡（LooseGameplayTag，重生时移除）");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Dashing, "State.Dashing", "处于高速推进冲刺中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_ShieldSurging, "State.ShieldSurging", "纳米护盾超充持续恢复中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_EMP_Slowed, "State.EMP.Slowed", "受脉冲震荡影响而减速");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Scanned, "State.Scanned", "已被战术声呐扫描标记");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Effect_DamageOverTime_Burn, "Effect.DamageOverTime.Burn", "燃烧类持续伤害");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_Smoke, "GameplayCue.Smoke", "烟雾弹落地爆发表现");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_DamageOverTime_Burn, "GameplayCue.DamageOverTime.Burn", "燃烧持续表现");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_Dash, "GameplayCue.Dash", "推进冲刺喷射表现");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_ShieldSurge, "GameplayCue.ShieldSurge", "纳米护盾超充爆发表现");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_EMP_Explode, "GameplayCue.EMP.Explode", "脉冲震荡雷引爆表现");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameplayCue_TacticalScan, "GameplayCue.TacticalScan", "战术声呐扫描波表现");
}
//Modify//
