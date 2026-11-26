#pragma once

#include "CoreMinimal.h"
#include "Attribute/NumericAttribute.h"

struct FUnit;

/** 普通 C++ 属性命令；游戏线程同步修改单位数值型属性的 Modifier。 */
class WARCHESS_API FAttributeCMD
{
public:
    /**
     * 游戏线程同步执行。仅作用于有效单位（Unit.UnitID >= 0）的数值型属性。
     * 不修改 BaseValue，明确拒绝资源型属性及未注册属性 ID。
     * 失败时返回无效 GUID，不改变单位任何状态。
     */
    static FGuid AddModifier(
        FUnit& Unit,
        FName AttributeId,
        EAttributeModifierType Type,
        double Amount
    );

    /**
     * 游戏线程同步执行。按 Handle 精确移除有效单位数值型属性上的 Modifier。
     * 单位无效、属性非数值型、Handle 不存在或移除导致重算溢出时返回 false，原状态不变。
     */
    static bool RemoveModifier(
        FUnit& Unit,
        FName AttributeId,
        const FGuid& Handle
    );
};
