#include "Commands/DamageCMD.h"
#include "Unit/Unit.h"

EDamageApplyStatus FDamageCMD::Apply(
    FUnit& Target, const FDamageApplication& Application, FDamageApplyResult& OutResult)
{
    OutResult = {};
    if (Target.UnitID < 0) return EDamageApplyStatus::InvalidTarget;
    if (Application.SourceUnitId < INDEX_NONE) return EDamageApplyStatus::InvalidSource;
    if (Application.Amount < 0 || (!Application.bNegated && Application.Amount == 0))
    {
        return EDamageApplyStatus::InvalidAmount;
    }

    FResourceAttribute& Health = Target.Attributes.GetHealth();
    const double PreviousHealth = Health.GetCurrentValue();
    if (PreviousHealth <= 0.0) return EDamageApplyStatus::TargetAlreadyDead;

    OutResult.PreviousHealth = PreviousHealth;
    if (Application.bNegated)
    {
        OutResult.bNegated = true;
        OutResult.RemainingHealth = PreviousHealth;
        return EDamageApplyStatus::Negated;
    }

    const double Amount = Application.Amount;
    OutResult.AppliedAmount = FMath::Min(Amount, PreviousHealth);
    OutResult.RemainingHealth = PreviousHealth - OutResult.AppliedAmount;
    OutResult.Overkill = Amount - OutResult.AppliedAmount;
    OutResult.bKilled = OutResult.RemainingHealth == 0.0;
    Health.SetCurrentValue(OutResult.RemainingHealth);
    return EDamageApplyStatus::Applied;
}