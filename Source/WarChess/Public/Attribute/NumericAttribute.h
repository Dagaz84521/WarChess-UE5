#pragma once

#include "CoreMinimal.h"
#include <limits>

enum class EAttributeModifierType : uint8
{
    Flat,
    Percent
};

/** 普通 C++ 数值属性；不依赖 GAS。所有修改都在游戏线程执行。 */
class WARCHESS_API FNumericAttribute
{
public:
    explicit FNumericAttribute(double InBaseValue = 0.0,
        double InMinimum = -std::numeric_limits<double>::max(),
        double InMaximum = std::numeric_limits<double>::max());

    double GetBaseValue() const { return BaseValue; }
    double GetValue() const { return Value; }

    // 生效值 = Clamp((BaseValue + Sum(Flat)) * (1 + Sum(Percent)), Minimum, Maximum)。
    // 非有限输入或计算溢出返回失败，保持原状态；基础值不预先裁剪。
    bool SetBaseValue(double InBaseValue);
    // 无效输入返回无效 GUID；调用方持有 Handle，在效果移除时精确清理。
    FGuid AddModifier(EAttributeModifierType Type, double Amount);
    bool RemoveModifier(const FGuid& Handle);

private:
    struct FModifier
    {
        FGuid Handle;
        EAttributeModifierType Type;
        double Amount;
    };

    bool Calculate(double InBaseValue, const TArray<FModifier>& InModifiers, double& OutValue) const;

    double BaseValue = 0.0;
    double Value = 0.0;
    double Minimum;
    double Maximum;
    // 保持添加顺序，避免通过哈希容器的遍历顺序决定浮点求和结果。
    TArray<FModifier> Modifiers;
};
