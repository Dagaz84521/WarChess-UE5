#include "Attribute/NumericAttribute.h"

FNumericAttribute::FNumericAttribute(double InBaseValue, double InMinimum, double InMaximum)
    : Minimum(InMinimum), Maximum(InMaximum)
{
    checkf(FMath::IsFinite(Minimum) && FMath::IsFinite(Maximum) && Minimum <= Maximum,
        TEXT("Attribute bounds must be finite and ordered."));
    Value = FMath::Clamp(0.0, Minimum, Maximum);
    const bool bInitialized = SetBaseValue(InBaseValue);
    checkf(bInitialized, TEXT("Attribute initial value must produce a finite result."));
}

bool FNumericAttribute::Calculate(double InBaseValue, const TArray<FModifier>& InModifiers, double& OutValue) const
{
    if (!FMath::IsFinite(InBaseValue)) return false;
    double Flat = 0.0;
    double Percent = 0.0;
    for (const FModifier& Modifier : InModifiers)
    {
        if (Modifier.Type == EAttributeModifierType::Flat) Flat += Modifier.Amount;
        else Percent += Modifier.Amount;
        if (!FMath::IsFinite(Flat) || !FMath::IsFinite(Percent)) return false;
    }
    const double Result = (InBaseValue + Flat) * (1.0 + Percent);
    if (!FMath::IsFinite(Result)) return false;
    OutValue = FMath::Clamp(Result, Minimum, Maximum);
    return true;
}

bool FNumericAttribute::SetBaseValue(double InBaseValue)
{
    double NewValue;
    if (!Calculate(InBaseValue, Modifiers, NewValue)) return false;
    BaseValue = InBaseValue;
    Value = NewValue;
    return true;
}

FGuid FNumericAttribute::AddModifier(EAttributeModifierType Type, double Amount)
{
    if (!FMath::IsFinite(Amount)
        || (Type != EAttributeModifierType::Flat && Type != EAttributeModifierType::Percent)) return FGuid();
    const FGuid Handle = FGuid::NewGuid();
    Modifiers.Add({Handle, Type, Amount});
    double NewValue;
    if (!Calculate(BaseValue, Modifiers, NewValue))
    {
        Modifiers.Pop();
        return FGuid();
    }
    Value = NewValue;
    return Handle;
}

bool FNumericAttribute::RemoveModifier(const FGuid& Handle)
{
    const int32 Index = Modifiers.IndexOfByPredicate(
        [&Handle](const FModifier& Modifier) { return Modifier.Handle == Handle; });
    if (Index == INDEX_NONE) return false;
    TArray<FModifier> Remaining = Modifiers;
    Remaining.RemoveAt(Index);
    double NewValue;
    if (!Calculate(BaseValue, Remaining, NewValue)) return false;
    Modifiers = MoveTemp(Remaining);
    Value = NewValue;
    return true;
}
