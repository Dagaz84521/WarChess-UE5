#include "Attribute/WarChessAttributeSet.h"

namespace WarChessAttributeIds
{
    const FName Health(TEXT("Attribute.Health"));
    const FName Attack(TEXT("Attribute.Attack"));
    const FName Defense(TEXT("Attribute.Defense"));
    const FName CritChance(TEXT("Attribute.CritChance"));
    const FName BlockChance(TEXT("Attribute.BlockChance"));
    const FName DodgeChance(TEXT("Attribute.DodgeChance"));
    const FName HitChance(TEXT("Attribute.HitChance"));
    const FName CounterChance(TEXT("Attribute.CounterChance"));
    const FName Movement(TEXT("Attribute.Movement"));
}

FWarChessAttributeSet::FWarChessAttributeSet(const FWarChessAttributeConfig& Config)
{
    RegisterResourceAttribute(WarChessAttributeIds::Health, FResourceAttribute(Config.MaxHealth, Config.Health));
    // 当前寻路费用是 int32；转换成整数预算时向下取整，不把搜索器的预算保护当成属性上限。
    RegisterResourceAttribute(WarChessAttributeIds::Movement,
        FResourceAttribute(Config.MaxMovement, Config.Movement, static_cast<double>(MAX_int32)));
    RegisterNumericAttribute(WarChessAttributeIds::Attack, FNumericAttribute(Config.Attack, 0.0));
    RegisterNumericAttribute(WarChessAttributeIds::Defense, FNumericAttribute(Config.Defense, 0.0));
    RegisterNumericAttribute(WarChessAttributeIds::CritChance, FNumericAttribute(Config.CritChance, 0.0, 1.0));
    RegisterNumericAttribute(WarChessAttributeIds::BlockChance, FNumericAttribute(Config.BlockChance, 0.0, 1.0));
    RegisterNumericAttribute(WarChessAttributeIds::DodgeChance, FNumericAttribute(Config.DodgeChance, 0.0, 1.0));
    RegisterNumericAttribute(WarChessAttributeIds::HitChance, FNumericAttribute(Config.HitChance, 0.0, 1.0));
    RegisterNumericAttribute(WarChessAttributeIds::CounterChance, FNumericAttribute(Config.CounterChance, 0.0, 1.0));
}
