#include "Damage/DamageCalculator.h"
#include "Math/RandomStream.h"
#include "Unit/Unit.h"

namespace
{
bool IsFinitePositive(double Value)
{
    return FMath::IsFinite(Value) && Value > 0.0;
}

// 两个计算入口共享数值请求校验；已完成判定的参数不属于 Evaluate 的校验范围。
bool IsValidDamageRequest(const FDamageCalcRequest& Request)
{
    if (!FMath::IsFinite(Request.Power) || Request.Power < 0.0
        || !IsFinitePositive(Request.CritMultiplier)
        || !IsFinitePositive(Request.BlockMultiplier)
        || !IsFinitePositive(Request.PositionMultiplier))
    {
        return false;
    }
    for (const double Modifier : Request.IndependentModifiers)
    {
        if (!IsFinitePositive(Modifier)) return false;
    }
    return true;
}
}

EDamageCalcStatus FDamageCalculator::RollCrit(
    const FUnit& Source, const FDamageCritParams& Params,
    FRandomStream& RandomStream, FDamageCritResult& OutResult)
{
    OutResult = {};
    if (Source.UnitID < 0) return EDamageCalcStatus::InvalidSource;

    const double CritChance = Source.Attributes.GetCritChance().GetValue();
    if (!FMath::IsFinite(Params.ChanceOffset) || !FMath::IsFinite(CritChance))
    {
        return EDamageCalcStatus::InvalidRequest;
    }

    const double EffectiveCritChance = FMath::Clamp(CritChance + Params.ChanceOffset, 0.0, 1.0);
    const double Roll = static_cast<double>(RandomStream.GetFraction());
    OutResult.EffectiveCritChance = EffectiveCritChance;
    OutResult.Roll = Roll;
    OutResult.bCrit = !Params.bCannotCrit && (Params.bForcedCrit || Roll < EffectiveCritChance);
    return EDamageCalcStatus::Succeeded;
}

EDamageCalcStatus FDamageCalculator::RollBlock(
    const FUnit& Target, const FDamageBlockParams& Params,
    FRandomStream& RandomStream, FDamageBlockResult& OutResult)
{
    OutResult = {};
    if (Target.UnitID < 0) return EDamageCalcStatus::InvalidTarget;

    const double BlockChance = Target.Attributes.GetBlockChance().GetValue();
    if (!FMath::IsFinite(Params.ChanceOffset) || !FMath::IsFinite(BlockChance))
    {
        return EDamageCalcStatus::InvalidRequest;
    }

    const double EffectiveBlockChance = FMath::Clamp(BlockChance + Params.ChanceOffset, 0.0, 1.0);
    const double Roll = static_cast<double>(RandomStream.GetFraction());
    OutResult.EffectiveBlockChance = EffectiveBlockChance;
    OutResult.Roll = Roll;
    OutResult.bBlocked = !Params.bCannotBlock && (Params.bForcedBlock || Roll < EffectiveBlockChance);
    OutResult.bCompleteBlock = OutResult.bBlocked && Params.bCompleteBlock;
    return EDamageCalcStatus::Succeeded;
}

EDamageCalcStatus FDamageCalculator::Evaluate(
    const FUnit& Source, const FUnit& Target, const FDamageCalcRequest& Request,
    const FDamageCritResult& CritResult, const FDamageBlockResult& BlockResult,
    FDamageCalcResult& OutResult)
{
    OutResult = {};
    if (Target.UnitID < 0) return EDamageCalcStatus::InvalidTarget;
    if (Source.UnitID < 0) return EDamageCalcStatus::InvalidSource;
    if (!IsValidDamageRequest(Request)) return EDamageCalcStatus::InvalidRequest;

    const double Attack = Source.Attributes.GetAttack().GetValue();
    const double Defense = Target.Attributes.GetDefense().GetValue();
    if (!FMath::IsFinite(Attack) || !FMath::IsFinite(Defense))
    {
        return EDamageCalcStatus::NumericOverflow;
    }

    // 只在成功时提交局部结果，任一溢出出口均保持 OutResult 为默认值。
    FDamageCalcResult Result;
    Result.EffectiveAttack = FMath::Max(0.0, Attack);
    Result.EffectiveDefense = FMath::Max(1.0, Defense);
    if (Request.bNegated)
    {
        Result.NegateReason = EDamageNegateReason::ExplicitNegated;
    }
    else if (BlockResult.bCompleteBlock)
    {
        Result.NegateReason = EDamageNegateReason::CompleteBlock;
    }
    else if (Request.Power == 0.0 || Result.EffectiveAttack == 0.0)
    {
        Result.NegateReason = EDamageNegateReason::ZeroInput;
    }
    else
    {
        const double PowerAttack = Request.Power * Result.EffectiveAttack;
        if (!FMath::IsFinite(PowerAttack)) return EDamageCalcStatus::NumericOverflow;
        Result.BaseAmount = PowerAttack / Result.EffectiveDefense;
        if (!FMath::IsFinite(Result.BaseAmount)) return EDamageCalcStatus::NumericOverflow;

        const auto ApplyModifier = [&Result](double Modifier)
        {
            Result.ModifierProduct *= Modifier;
            return FMath::IsFinite(Result.ModifierProduct);
        };
        if (CritResult.bCrit && !ApplyModifier(Request.CritMultiplier))
        {
            return EDamageCalcStatus::NumericOverflow;
        }
        if (BlockResult.bBlocked && !BlockResult.bCompleteBlock && !ApplyModifier(Request.BlockMultiplier))
        {
            return EDamageCalcStatus::NumericOverflow;
        }
        if (!ApplyModifier(Request.PositionMultiplier)) return EDamageCalcStatus::NumericOverflow;
        for (const double Modifier : Request.IndependentModifiers)
        {
            if (!ApplyModifier(Modifier)) return EDamageCalcStatus::NumericOverflow;
        }

        Result.RawAmount = Result.BaseAmount * Result.ModifierProduct;
        if (!FMath::IsFinite(Result.RawAmount)) return EDamageCalcStatus::NumericOverflow;
        const double Floored = FMath::FloorToDouble(Result.RawAmount);
        if (!FMath::IsFinite(Floored) || Floored > static_cast<double>(MAX_int32))
        {
            return EDamageCalcStatus::NumericOverflow;
        }
        Result.Application.Amount = (Floored < 1.0) ? 1 : static_cast<int32>(Floored);
    }

    Result.Application.bNegated = Result.NegateReason != EDamageNegateReason::None;
    Result.Application.SourceUnitId = Source.UnitID;
    Result.Application.Tags = Request.Tags;
    Result.CritResult = CritResult;
    Result.BlockResult = BlockResult;
    OutResult = MoveTemp(Result);
    return EDamageCalcStatus::Succeeded;
}

EDamageCalcStatus FDamageCalculator::Calculate(
    const FUnit& Source, const FUnit& Target, const FDamageCalcRequest& Request,
    FRandomStream& RandomStream, FDamageCalcResult& OutResult)
{
    OutResult = {};
    if (Target.UnitID < 0) return EDamageCalcStatus::InvalidTarget;
    if (Source.UnitID < 0) return EDamageCalcStatus::InvalidSource;
    if (!IsValidDamageRequest(Request)
        || !FMath::IsFinite(Request.Crit.ChanceOffset)
        || !FMath::IsFinite(Request.Block.ChanceOffset)
        || !FMath::IsFinite(Source.Attributes.GetCritChance().GetValue())
        || !FMath::IsFinite(Target.Attributes.GetBlockChance().GetValue()))
    {
        return EDamageCalcStatus::InvalidRequest;
    }

    // 所有前置校验完成后才取样；即使请求已否定，也维持先暴击后格挡的两次消耗。
    // 注意：未来接入 Hook 流水线时由上层编排分步调用并派发下列检查点，本类本身不持有或派发 Hook。

    // [Hook 预留点 - BeforeCrit] 可修改 Request.Crit（ChanceOffset / bForcedCrit / bCannotCrit）或 CritMultiplier。
    FDamageCritResult CritResult;
    EDamageCalcStatus Status = RollCrit(Source, Request.Crit, RandomStream, CritResult);
    if (Status != EDamageCalcStatus::Succeeded) return Status;
    // [Hook 预留点 - AfterCrit] 只读 CritResult，可调整阶段 3 的修正因子/倍率（如背刺暴击增伤），不可回写 CritResult。

    // [Hook 预留点 - BeforeBlock] 可修改 Request.Block（ChanceOffset / bForcedBlock / bCannotBlock / bCompleteBlock）。
    FDamageBlockResult BlockResult;
    Status = RollBlock(Target, Request.Block, RandomStream, BlockResult);
    if (Status != EDamageCalcStatus::Succeeded) return Status;
    // [Hook 预留点 - AfterBlock] 只读 CritResult / BlockResult，可调整阶段 3 的修正因子，不可回写已完成判定。

    // [Hook 预留点 - BeforeCalc] 阶段 3 前最终调整 Request 倍率/因子或设置 bNegated。
    Status = Evaluate(Source, Target, Request, CritResult, BlockResult, OutResult);
    // [Hook 预留点 - AfterCalc] 只读 OutResult；随后由上层进入 [BeforeApply] -> FDamageCMD::Apply -> [AfterApply] -> [OnDeath]。
    return Status;
}
