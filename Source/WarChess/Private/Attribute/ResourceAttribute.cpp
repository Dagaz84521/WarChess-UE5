#include "Attribute/ResourceAttribute.h"

FResourceAttribute::FResourceAttribute(double InMaximumBaseValue, double InCurrentValue, double MaximumLimit)
    : Maximum(InMaximumBaseValue, 0.0, MaximumLimit)
{
    const bool bInitialized = SetCurrentValue(InCurrentValue);
    checkf(bInitialized, TEXT("Resource initial current value must be finite."));
}

bool FResourceAttribute::SetCurrentValue(double InValue)
{
    if (!FMath::IsFinite(InValue)) return false;
    CurrentValue = FMath::Clamp(InValue, 0.0, GetMaximumValue());
    return true;
}

bool FResourceAttribute::TryConsume(double Amount)
{
    if (!FMath::IsFinite(Amount) || Amount < 0.0 || Amount > CurrentValue) return false;
    CurrentValue -= Amount;
    return true;
}

double FResourceAttribute::Restore(double Amount)
{
    if (!FMath::IsFinite(Amount) || Amount < 0.0) return 0.0;
    const double Restored = FMath::Min(Amount, GetMaximumValue() - CurrentValue);
    CurrentValue += Restored;
    return Restored;
}

void FResourceAttribute::ApplyMaximumChange(double PreviousMaximum, EResourceMaximumChangePolicy Policy)
{
    if (Policy == EResourceMaximumChangePolicy::PreserveSpent)
    {
        const double Spent = PreviousMaximum - CurrentValue;
        CurrentValue = FMath::Max(0.0, GetMaximumValue() - Spent);
    }
    CurrentValue = FMath::Clamp(CurrentValue, 0.0, GetMaximumValue());
}

bool FResourceAttribute::SetMaximumBaseValue(double InValue, EResourceMaximumChangePolicy Policy)
{
    const double PreviousMaximum = GetMaximumValue();
    if (!Maximum.SetBaseValue(InValue)) return false;
    ApplyMaximumChange(PreviousMaximum, Policy);
    return true;
}

FGuid FResourceAttribute::AddMaximumModifier(
    EAttributeModifierType Type, double Amount, EResourceMaximumChangePolicy Policy)
{
    const double PreviousMaximum = GetMaximumValue();
    const FGuid Handle = Maximum.AddModifier(Type, Amount);
    if (Handle.IsValid()) ApplyMaximumChange(PreviousMaximum, Policy);
    return Handle;
}

bool FResourceAttribute::RemoveMaximumModifier(const FGuid& Handle, EResourceMaximumChangePolicy Policy)
{
    const double PreviousMaximum = GetMaximumValue();
    if (!Maximum.RemoveModifier(Handle)) return false;
    ApplyMaximumChange(PreviousMaximum, Policy);
    return true;
}
