#include "Commands/HealCMD.h"
#include "Unit/Unit.h"

EHealApplyStatus FHealCMD::Apply(
    FUnit& Target, const FHealApplication& Application, FHealApplyResult& OutResult)
{
    OutResult = {};
    if (Target.UnitID < 0) return EHealApplyStatus::InvalidTarget;
    if (Application.SourceUnitId < INDEX_NONE) return EHealApplyStatus::InvalidSource;
    if (Application.Amount < 0 || (!Application.bNegated && Application.Amount == 0))
    {
        return EHealApplyStatus::InvalidAmount;
    }

    FResourceAttribute& Health = Target.Attributes.GetHealth();
    const double PreviousHealth = Health.GetCurrentValue();
    if (PreviousHealth <= 0.0) return EHealApplyStatus::TargetAlreadyDead;

    OutResult.PreviousHealth = PreviousHealth;
    if (Application.bNegated)
    {
        OutResult.bNegated = true;
        OutResult.CurrentHealth = PreviousHealth;
        return EHealApplyStatus::Negated;
    }

    const double Amount = static_cast<double>(Application.Amount);
    const double MaxHealth = Health.GetMaximumValue();
    const double MissingHealth = FMath::Max(0.0, MaxHealth - PreviousHealth);
    OutResult.AppliedAmount = FMath::Min(Amount, MissingHealth);
    OutResult.CurrentHealth = FMath::Min(MaxHealth, PreviousHealth + OutResult.AppliedAmount);
    OutResult.Overheal = Amount - OutResult.AppliedAmount;
    Health.SetCurrentValue(OutResult.CurrentHealth);
    return EHealApplyStatus::Applied;
}
