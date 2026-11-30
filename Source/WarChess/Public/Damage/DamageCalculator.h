#pragma once

#include "CoreMinimal.h"
#include "Commands/DamageCMD.h"

struct FUnit;
struct FRandomStream;

/** 伤害计算与判定接口返回状态。 */
enum class EDamageCalcStatus : uint8
{
    Succeeded,
    InvalidTarget,
    InvalidSource,
    InvalidRequest,
    NumericOverflow
};

/** 伤害结果为 0（bNegated == true）时的原因分类。 */
enum class EDamageNegateReason : uint8
{
    None,
    ExplicitNegated,
    ZeroInput,
    CompleteBlock
};

/** 阶段 1：暴击判定参数，供技能及后续 BeforeCrit 修改。 */
struct WARCHESS_API FDamageCritParams
{
    double ChanceOffset = 0.0;
    bool bForcedCrit = false;
    bool bCannotCrit = false;
};

/** 阶段 1：定稿的暴击判定结果，供 AfterCrit 与阶段 3 读取。 */
struct WARCHESS_API FDamageCritResult
{
    bool bCrit = false;
    double EffectiveCritChance = 0.0;
    double Roll = -1.0;
};

/** 阶段 2：格挡判定参数，供技能及后续 BeforeBlock 修改。 */
struct WARCHESS_API FDamageBlockParams
{
    double ChanceOffset = 0.0;
    bool bForcedBlock = false;
    bool bCannotBlock = false;
    bool bCompleteBlock = false;
};

/** 阶段 2：定稿的格挡判定结果，供 AfterBlock 与阶段 3 读取。 */
struct WARCHESS_API FDamageBlockResult
{
    bool bBlocked = false;
    bool bCompleteBlock = false;
    double EffectiveBlockChance = 0.0;
    double Roll = -1.0;
};

/** 直接伤害请求；固定读取 Attack/Defense，暴击与格挡倍率由请求提供。 */
struct WARCHESS_API FDamageCalcRequest
{
    // 技能威力，必须 >= 0 且有限。
    double Power = 0.0;

    FDamageCritParams Crit;
    FDamageBlockParams Block;

    // 暴击与格挡倍率，必须为有限正数。
    double CritMultiplier = 1.5;
    double BlockMultiplier = 0.5;

    // 上游显式否定标志，如免疫或取消。
    bool bNegated = false;

    // 外部修正因子，可由 AfterCrit / AfterBlock / BeforeCalc 调整。
    double PositionMultiplier = 1.0;
    TArray<double> IndependentModifiers;

    // 语义标签，透传至 FDamageApplication::Tags。
    TArray<FName> Tags;
};

/** 阶段 3 与完整计算的输出，可将 Application 直接传给 FDamageCMD::Apply。 */
struct WARCHESS_API FDamageCalcResult
{
    FDamageApplication Application;
    EDamageNegateReason NegateReason = EDamageNegateReason::None;
    FDamageCritResult CritResult;
    FDamageBlockResult BlockResult;
    double EffectiveAttack = 0.0;
    double EffectiveDefense = 0.0;
    double BaseAmount = 0.0;
    double ModifierProduct = 1.0;
    double RawAmount = 0.0;
};

/**
 * 普通 C++ 直接伤害计算器；对应 ADR-005 阶段 1~3 与 ADR-013 伤害计算层。
 * 只读单位状态，不触发 CMD 或 Hook。
 *
 * 后续 Hook 流水线编排预留点（单向流动，后阶段不可回写前阶段结果）：
 *   [BeforeCrit]  -> RollCrit  -> [AfterCrit]
 *   [BeforeBlock] -> RollBlock -> [AfterBlock]
 *   [BeforeCalc]  -> Evaluate  -> [AfterCalc] -> [BeforeApply] -> FDamageCMD::Apply -> [AfterApply] -> [OnDeath]
 */
class WARCHESS_API FDamageCalculator
{
public:
    /** 阶段 1：执行暴击判定，校验通过后固定消耗 1 次随机数。 */
    static EDamageCalcStatus RollCrit(
        const FUnit& Source,
        const FDamageCritParams& Params,
        FRandomStream& RandomStream,
        FDamageCritResult& OutResult
    );

    /** 阶段 2：执行格挡判定，校验通过后固定消耗 1 次随机数。 */
    static EDamageCalcStatus RollBlock(
        const FUnit& Target,
        const FDamageBlockParams& Params,
        FRandomStream& RandomStream,
        FDamageBlockResult& OutResult
    );

    /** 阶段 3：使用定稿判定计算伤害、向下取整并保护最低 1 点；不消耗随机数。 */
    static EDamageCalcStatus Evaluate(
        const FUnit& Source,
        const FUnit& Target,
        const FDamageCalcRequest& Request,
        const FDamageCritResult& CritResult,
        const FDamageBlockResult& BlockResult,
        FDamageCalcResult& OutResult
    );

    /**
     * 组合入口：先完成全部前置校验，再依次执行 RollCrit → RollBlock → Evaluate。
     * 前置失败重置输出且不消耗随机数；有效调用固定消耗 2 次，显式否定亦同。
     */
    static EDamageCalcStatus Calculate(
        const FUnit& Source,
        const FUnit& Target,
        const FDamageCalcRequest& Request,
        FRandomStream& RandomStream,
        FDamageCalcResult& OutResult
    );
};
