#pragma once

#include "Attribute/NumericAttribute.h"

enum class EResourceMaximumChangePolicy : uint8
{
    // 保持当前量，仅将超出新上限的部分裁剪。
    KeepCurrent,
    // 保留已消耗量，例如 3/5 -> 5/7；新当前量仍裁剪到合法范围。
    PreserveSpent
};

/** 当前量独立存储，上限由数值属性计算。恢复/刷新/死亡等时机由调用方决定。 */
class WARCHESS_API FResourceAttribute
{
public:
    explicit FResourceAttribute(double InMaximumBaseValue = 0.0, double InCurrentValue = 0.0,
        double MaximumLimit = std::numeric_limits<double>::max());

    double GetCurrentValue() const { return CurrentValue; }
    double GetMaximumValue() const { return Maximum.GetValue(); }
    // 只读访问，避免绕过上限变化策略使当前量越界。
    const FNumericAttribute& GetMaximum() const { return Maximum; }

    bool SetCurrentValue(double InValue);
    bool TryConsume(double Amount);
    // 返回实际恢复量；负数及非有限输入不生效，返回 0。
    double Restore(double Amount);
    void Refill() { CurrentValue = GetMaximumValue(); }

    // 调用方每次显式选择策略，通用资源类不写死生命或移动的玩法。
    bool SetMaximumBaseValue(double InValue, EResourceMaximumChangePolicy Policy);
    FGuid AddMaximumModifier(EAttributeModifierType Type, double Amount, EResourceMaximumChangePolicy Policy);
    bool RemoveMaximumModifier(const FGuid& Handle, EResourceMaximumChangePolicy Policy);

private:
    void ApplyMaximumChange(double PreviousMaximum, EResourceMaximumChangePolicy Policy);

    FNumericAttribute Maximum;
    double CurrentValue = 0.0;
};
