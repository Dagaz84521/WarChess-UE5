#pragma once

#include "Attribute/AttributeSet.h"

namespace WarChessAttributeIds
{
    extern WARCHESS_API const FName Health;
    extern WARCHESS_API const FName Attack;
    extern WARCHESS_API const FName Defense;
    extern WARCHESS_API const FName CritChance;
    extern WARCHESS_API const FName BlockChance;
    extern WARCHESS_API const FName DodgeChance;
    extern WARCHESS_API const FName HitChance;
    extern WARCHESS_API const FName CounterChance;
    extern WARCHESS_API const FName Movement;
}

/** 初始配置不定义单位模板的平衡数值。概率采用 0~1；资源当前量与上限分别配置。 */
struct WARCHESS_API FWarChessAttributeConfig
{
    double Health = 0.0;
    double MaxHealth = 0.0;
    double Attack = 0.0;
    double Defense = 0.0;
    double CritChance = 0.0;
    double BlockChance = 0.0;
    double DodgeChance = 0.0;
    double HitChance = 0.0;
    double CounterChance = 0.0;
    double Movement = 0.0;
    double MaxMovement = 0.0;
};

/** 基础战斗规则 1.3.9 的九项属性；生命、移动采用资源型。 */
class WARCHESS_API FWarChessAttributeSet : public FAttributeSet
{
public:
    explicit FWarChessAttributeSet(const FWarChessAttributeConfig& Config = FWarChessAttributeConfig());

    FResourceAttribute& GetHealth() { return *FindResourceAttribute(WarChessAttributeIds::Health); }
    const FResourceAttribute& GetHealth() const { return *FindResourceAttribute(WarChessAttributeIds::Health); }
    FResourceAttribute& GetMovement() { return *FindResourceAttribute(WarChessAttributeIds::Movement); }
    const FResourceAttribute& GetMovement() const { return *FindResourceAttribute(WarChessAttributeIds::Movement); }

    FNumericAttribute& GetAttack() { return *FindNumericAttribute(WarChessAttributeIds::Attack); }
    const FNumericAttribute& GetAttack() const { return *FindNumericAttribute(WarChessAttributeIds::Attack); }
    FNumericAttribute& GetDefense() { return *FindNumericAttribute(WarChessAttributeIds::Defense); }
    const FNumericAttribute& GetDefense() const { return *FindNumericAttribute(WarChessAttributeIds::Defense); }
    FNumericAttribute& GetCritChance() { return *FindNumericAttribute(WarChessAttributeIds::CritChance); }
    const FNumericAttribute& GetCritChance() const { return *FindNumericAttribute(WarChessAttributeIds::CritChance); }
    FNumericAttribute& GetBlockChance() { return *FindNumericAttribute(WarChessAttributeIds::BlockChance); }
    const FNumericAttribute& GetBlockChance() const { return *FindNumericAttribute(WarChessAttributeIds::BlockChance); }
    FNumericAttribute& GetDodgeChance() { return *FindNumericAttribute(WarChessAttributeIds::DodgeChance); }
    const FNumericAttribute& GetDodgeChance() const { return *FindNumericAttribute(WarChessAttributeIds::DodgeChance); }
    FNumericAttribute& GetHitChance() { return *FindNumericAttribute(WarChessAttributeIds::HitChance); }
    const FNumericAttribute& GetHitChance() const { return *FindNumericAttribute(WarChessAttributeIds::HitChance); }
    FNumericAttribute& GetCounterChance() { return *FindNumericAttribute(WarChessAttributeIds::CounterChance); }
    const FNumericAttribute& GetCounterChance() const { return *FindNumericAttribute(WarChessAttributeIds::CounterChance); }
};
