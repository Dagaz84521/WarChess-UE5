#if WITH_DEV_AUTOMATION_TESTS

#include "Damage/DamageCalculator.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "Unit/Unit.h"
#include <limits>

namespace DamageCalculatorTests
{
using EStatus = EDamageCalcStatus;
using EReason = EDamageNegateReason;

FUnit MakeUnit(int32 UnitID, double Health = 500.0)
{
    FWarChessAttributeConfig Config;
    Config.Health = Health;
    Config.MaxHealth = 500.0;
    Config.Attack = 120.0;
    Config.Defense = 80.0;
    Config.CritChance = 0.25;
    Config.BlockChance = 0.5;
    Config.DodgeChance = 0.125;
    Config.HitChance = 0.75;
    Config.CounterChance = 0.0625;
    Config.Movement = 3.75;
    Config.MaxMovement = 7.0;
    FUnit Unit;
    Unit.UnitID = UnitID;
    Unit.TeamID = UnitID + 2;
    Unit.FacingDirection = EHexDirection::BottomLeft;
    Unit.Attributes = FWarChessAttributeSet(Config);
    return Unit;
}

FDamageCalcRequest MakeRequest(bool bCrit = false, bool bBlocked = false)
{
    FDamageCalcRequest Request;
    Request.Power = 60.0;
    Request.Crit.bForcedCrit = bCrit;
    Request.Crit.bCannotCrit = !bCrit;
    Request.Block.bForcedBlock = bBlocked;
    Request.Block.bCannotBlock = !bBlocked;
    Request.Tags = {TEXT("Direct"), TEXT("Backstab")};
    return Request;
}

void CheckUnitState(FAutomationTestBase& Test, const FString& Step,
    const FUnit& Unit, const FUnit& Before, double ExpectedHealth)
{
    using namespace WarChessAttributeIds;
    Test.TestEqual(Step + TEXT(" UnitID"), Unit.UnitID, Before.UnitID);
    Test.TestEqual(Step + TEXT(" TeamID"), Unit.TeamID, Before.TeamID);
    Test.TestTrue(Step + TEXT(" FacingDirection"), Unit.FacingDirection == Before.FacingDirection);
    Test.TestEqual(Step + TEXT(" nine attributes"), Unit.Attributes.GetAttributeCount(), 9);
    for (const FName Id : {Attack, Defense, CritChance, BlockChance, DodgeChance, HitChance, CounterChance})
    {
        const FString Field = Step + TEXT(" ") + Id.ToString();
        const FNumericAttribute* Actual = Unit.Attributes.FindNumericAttribute(Id);
        const FNumericAttribute* Original = Before.Attributes.FindNumericAttribute(Id);
        if (Test.TestNotNull(Field, Actual) && Test.TestNotNull(Field + TEXT(" original"), Original))
        {
            Test.TestEqual(Field + TEXT(" value"), Actual->GetValue(), Original->GetValue(), 0.0);
            Test.TestEqual(Field + TEXT(" base"), Actual->GetBaseValue(), Original->GetBaseValue(), 0.0);
        }
    }
    for (const FName Id : {Health, Movement})
    {
        const FString Field = Step + TEXT(" ") + Id.ToString();
        const FResourceAttribute* Actual = Unit.Attributes.FindResourceAttribute(Id);
        const FResourceAttribute* Original = Before.Attributes.FindResourceAttribute(Id);
        if (Test.TestNotNull(Field, Actual) && Test.TestNotNull(Field + TEXT(" original"), Original))
        {
            Test.TestEqual(Field + TEXT(" current"), Actual->GetCurrentValue(),
                Id == Health ? ExpectedHealth : Original->GetCurrentValue(), 0.0);
            Test.TestEqual(Field + TEXT(" maximum value"), Actual->GetMaximumValue(),
                Original->GetMaximumValue(), 0.0);
            Test.TestEqual(Field + TEXT(" maximum base"), Actual->GetMaximum().GetBaseValue(),
                Original->GetMaximum().GetBaseValue(), 0.0);
        }
    }
}

void CheckCrit(FAutomationTestBase& Test, const FString& Step,
    const FDamageCritResult& Actual, const FDamageCritResult& Expected)
{
    Test.TestEqual(Step + TEXT(" bCrit"), Actual.bCrit, Expected.bCrit);
    Test.TestEqual(Step + TEXT(" EffectiveCritChance"), Actual.EffectiveCritChance,
        Expected.EffectiveCritChance, 0.0);
    Test.TestEqual(Step + TEXT(" Roll"), Actual.Roll, Expected.Roll, 0.0);
}

void CheckBlock(FAutomationTestBase& Test, const FString& Step,
    const FDamageBlockResult& Actual, const FDamageBlockResult& Expected)
{
    Test.TestEqual(Step + TEXT(" bBlocked"), Actual.bBlocked, Expected.bBlocked);
    Test.TestEqual(Step + TEXT(" bCompleteBlock"), Actual.bCompleteBlock, Expected.bCompleteBlock);
    Test.TestEqual(Step + TEXT(" EffectiveBlockChance"), Actual.EffectiveBlockChance,
        Expected.EffectiveBlockChance, 0.0);
    Test.TestEqual(Step + TEXT(" Roll"), Actual.Roll, Expected.Roll, 0.0);
}

void CheckResult(FAutomationTestBase& Test, const FString& Step,
    const FDamageCalcResult& Actual, const FDamageCalcResult& Expected)
{
    Test.TestEqual(Step + TEXT(" SourceUnitId"), Actual.Application.SourceUnitId, Expected.Application.SourceUnitId);
    Test.TestEqual(Step + TEXT(" Amount"), Actual.Application.Amount, Expected.Application.Amount);
    Test.TestEqual(Step + TEXT(" bNegated"), Actual.Application.bNegated, Expected.Application.bNegated);
    Test.TestTrue(Step + TEXT(" Tags"), Actual.Application.Tags == Expected.Application.Tags);
    Test.TestEqual(Step + TEXT(" NegateReason"), Actual.NegateReason, Expected.NegateReason);
    CheckCrit(Test, Step + TEXT(" CritResult"), Actual.CritResult, Expected.CritResult);
    CheckBlock(Test, Step + TEXT(" BlockResult"), Actual.BlockResult, Expected.BlockResult);
    Test.TestEqual(Step + TEXT(" EffectiveAttack"), Actual.EffectiveAttack, Expected.EffectiveAttack, 0.0);
    Test.TestEqual(Step + TEXT(" EffectiveDefense"), Actual.EffectiveDefense, Expected.EffectiveDefense, 0.0);
    Test.TestEqual(Step + TEXT(" BaseAmount"), Actual.BaseAmount, Expected.BaseAmount, 0.0);
    Test.TestEqual(Step + TEXT(" ModifierProduct"), Actual.ModifierProduct, Expected.ModifierProduct, 0.0);
    Test.TestEqual(Step + TEXT(" RawAmount"), Actual.RawAmount, Expected.RawAmount, 0.0);
}

FDamageCalcResult MakeDirtyResult()
{
    FDamageCalcResult Result;
    Result.Application = {777, 999, true, {TEXT("Dirty"), TEXT("Stale")}};
    Result.NegateReason = EReason::CompleteBlock;
    Result.CritResult = {true, 0.75, 0.125};
    Result.BlockResult = {true, true, 0.875, 0.25};
    Result.EffectiveAttack = 123.0;
    Result.EffectiveDefense = 456.0;
    Result.BaseAmount = 789.0;
    Result.ModifierProduct = 3.0;
    Result.RawAmount = 2367.0;
    return Result;
}

void CheckAmount(FAutomationTestBase& Test, const FString& Step,
    const FDamageCalcResult& Result, const FUnit& Source, const FDamageCalcRequest& Request,
    int32 ExpectedAmount, EReason ExpectedReason)
{
    Test.TestEqual(Step + TEXT(" amount"), Result.Application.Amount, ExpectedAmount);
    Test.TestEqual(Step + TEXT(" negated"), Result.Application.bNegated, ExpectedReason != EReason::None);
    Test.TestEqual(Step + TEXT(" reason"), Result.NegateReason, ExpectedReason);
    Test.TestEqual(Step + TEXT(" source"), Result.Application.SourceUnitId, Source.UnitID);
    Test.TestTrue(Step + TEXT(" tags"), Result.Application.Tags == Request.Tags);
}

// Evaluate 使用独立构造的已定稿结果，不依赖 RollCrit / RollBlock 才能验证公式。
void CheckPaths(FAutomationTestBase& Test, const FString& Step,
    const FUnit& Source, const FUnit& Target, const FDamageCalcRequest& Request,
    bool bCrit, bool bBlocked, int32 ExpectedAmount, EReason ExpectedReason,
    double ExpectedAttack, double ExpectedDefense, double ExpectedBase,
    double ExpectedProduct, double ExpectedRaw)
{
    const FUnit SourceBefore = Source;
    const FUnit TargetBefore = Target;
    FRandomStream Stream(314159);
    FRandomStream Baseline(314159);
    const double CritRoll = static_cast<double>(Baseline.GetFraction());
    const double BlockRoll = static_cast<double>(Baseline.GetFraction());
    const FDamageCritResult Crit = {bCrit,
        FMath::Clamp(Source.Attributes.GetCritChance().GetValue() + Request.Crit.ChanceOffset, 0.0, 1.0), CritRoll};
    const FDamageBlockResult Block = {bBlocked, bBlocked && Request.Block.bCompleteBlock,
        FMath::Clamp(Target.Attributes.GetBlockChance().GetValue() + Request.Block.ChanceOffset, 0.0, 1.0), BlockRoll};
    FDamageCalcResult Evaluated = MakeDirtyResult();
    Test.TestEqual(Step + TEXT(" Evaluate status"),
        FDamageCalculator::Evaluate(Source, Target, Request, Crit, Block, Evaluated), EStatus::Succeeded);
    CheckUnitState(Test, Step + TEXT(" Evaluate source"), Source, SourceBefore,
        SourceBefore.Attributes.GetHealth().GetCurrentValue());
    CheckUnitState(Test, Step + TEXT(" Evaluate target"), Target, TargetBefore,
        TargetBefore.Attributes.GetHealth().GetCurrentValue());
    FDamageCalcResult Calculated = MakeDirtyResult();
    Test.TestEqual(Step + TEXT(" Calculate status"),
        FDamageCalculator::Calculate(Source, Target, Request, Stream, Calculated), EStatus::Succeeded);
    Test.TestEqual(Step + TEXT(" two samples"), Stream.GetCurrentSeed(), Baseline.GetCurrentSeed());
    CheckResult(Test, Step + TEXT(" path parity"), Calculated, Evaluated);
    CheckAmount(Test, Step, Evaluated, Source, Request, ExpectedAmount, ExpectedReason);
    CheckCrit(Test, Step, Evaluated.CritResult, Crit);
    CheckBlock(Test, Step, Evaluated.BlockResult, Block);
    if (ExpectedReason == EReason::ZeroInput && ExpectedAttack == 0.0)
    {
        Test.TestEqual(Step + TEXT(" attack clamped to zero"), Evaluated.EffectiveAttack, 0.0, 0.0);
    }
    // 否定分支只约定 Amount / 原因；其数值明细仍由上面的逐字段双路径比较约束。
    if (ExpectedReason == EReason::None)
    {
        Test.TestEqual(Step + TEXT(" attack"), Evaluated.EffectiveAttack, ExpectedAttack, 0.0);
        Test.TestEqual(Step + TEXT(" defense"), Evaluated.EffectiveDefense, ExpectedDefense, 0.0);
        Test.TestEqual(Step + TEXT(" base"), Evaluated.BaseAmount, ExpectedBase, 1.e-12);
        Test.TestEqual(Step + TEXT(" product"), Evaluated.ModifierProduct, ExpectedProduct, 1.e-12);
        Test.TestEqual(Step + TEXT(" raw"), Evaluated.RawAmount, ExpectedRaw, 1.e-10);
    }
    CheckUnitState(Test, Step + TEXT(" Calculate source"), Source, SourceBefore,
        SourceBefore.Attributes.GetHealth().GetCurrentValue());
    CheckUnitState(Test, Step + TEXT(" Calculate target"), Target, TargetBefore,
        TargetBefore.Attributes.GetHealth().GetCurrentValue());
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCalculatorDirectFormulasAndModifiersTest,
    "WarChess.DamageCalculator.DirectFormulasAndModifiers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCalculatorDirectFormulasAndModifiersTest::RunTest(const FString& Parameters)
{
    (void)Parameters;
    using namespace DamageCalculatorTests;
    FUnit Source = MakeUnit(7);
    FUnit Target = MakeUnit(19);
    // 各属性都有与 BaseValue 不同的当前值，使错误回写基础值也能被发现。
    for (FUnit* Unit : {&Source, &Target})
    {
        TestTrue(TEXT("Attack base"), Unit->Attributes.GetAttack().SetBaseValue(100.0));
        TestTrue(TEXT("Attack modifier"), Unit->Attributes.GetAttack().AddModifier(EAttributeModifierType::Flat, 20.0).IsValid());
        TestTrue(TEXT("Defense base"), Unit->Attributes.GetDefense().SetBaseValue(64.0));
        TestTrue(TEXT("Defense modifier"), Unit->Attributes.GetDefense().AddModifier(EAttributeModifierType::Flat, 16.0).IsValid());
        for (const FName Id : {WarChessAttributeIds::CritChance, WarChessAttributeIds::BlockChance,
            WarChessAttributeIds::DodgeChance, WarChessAttributeIds::HitChance, WarChessAttributeIds::CounterChance})
        {
            TestTrue(TEXT("Probability modifier"), Unit->Attributes.FindNumericAttribute(Id)->AddModifier(
                EAttributeModifierType::Flat, 0.03125).IsValid());
        }
        for (FResourceAttribute* Resource : {&Unit->Attributes.GetHealth(), &Unit->Attributes.GetMovement()})
        {
            TestTrue(TEXT("Maximum modifier"), Resource->AddMaximumModifier(
                EAttributeModifierType::Flat, 2.0, EResourceMaximumChangePolicy::KeepCurrent).IsValid());
        }
    }
    CheckPaths(*this, TEXT("C1"), Source, Target, MakeRequest(), false, false,
        90, EReason::None, 120.0, 80.0, 90.0, 1.0, 90.0);
    CheckPaths(*this, TEXT("C2"), Source, Target, MakeRequest(true), true, false,
        135, EReason::None, 120.0, 80.0, 90.0, 1.5, 135.0);
    CheckPaths(*this, TEXT("C3"), Source, Target, MakeRequest(false, true), false, true,
        45, EReason::None, 120.0, 80.0, 90.0, 0.5, 45.0);
    CheckPaths(*this, TEXT("C4 floor 67.5"), Source, Target, MakeRequest(true, true), true, true,
        67, EReason::None, 120.0, 80.0, 90.0, 0.75, 67.5);
    FDamageCalcRequest Complete = MakeRequest(false, true);
    Complete.Block.bCompleteBlock = true;
    CheckPaths(*this, TEXT("C5"), Source, Target, Complete, false, true,
        0, EReason::CompleteBlock, 120.0, 80.0, 90.0, 1.0, 90.0);
    FUnit HighDefense = MakeUnit(19);
    TestTrue(TEXT("High defense"), HighDefense.Attributes.GetDefense().SetBaseValue(10000.0));
    CheckPaths(*this, TEXT("C6 minimum one"), Source, HighDefense, MakeRequest(), false, false,
        1, EReason::None, 120.0, 10000.0, 0.72, 1.0, 0.72);
    FDamageCalcRequest Zero = MakeRequest();
    Zero.Power = 0.0;
    CheckPaths(*this, TEXT("C7 zero power"), Source, Target, Zero, false, false,
        0, EReason::ZeroInput, 120.0, 80.0, 0.0, 1.0, 0.0);
    for (const double Flat : {-120.0, -150.0})
    {
        FUnit LowAttack = MakeUnit(7);
        TestTrue(TEXT("Negative attack modifier"), LowAttack.Attributes.GetAttack().AddModifier(
            EAttributeModifierType::Flat, Flat).IsValid());
        TestEqual(TEXT("Attribute clamps attack to zero"), LowAttack.Attributes.GetAttack().GetValue(), 0.0, 0.0);
        CheckPaths(*this, FString::Printf(TEXT("C7 attack modifier %g"), Flat), LowAttack, Target,
            MakeRequest(), false, false, 0, EReason::ZeroInput, 0.0, 80.0, 0.0, 1.0, 0.0);
    }
    // 公共值赋值接口可提供不设下限的属性，单独验证计算器自身的裁剪。
    FUnit NegativeAttack = MakeUnit(7);
    NegativeAttack.Attributes.GetAttack() = FNumericAttribute(120.0);
    TestTrue(TEXT("Unbounded negative attack modifier"), NegativeAttack.Attributes.GetAttack().AddModifier(
        EAttributeModifierType::Flat, -150.0).IsValid());
    TestEqual(TEXT("Actual negative attack"), NegativeAttack.Attributes.GetAttack().GetValue(), -30.0, 0.0);
    CheckPaths(*this, TEXT("Calculator clamps negative attack"), NegativeAttack, Target, MakeRequest(),
        false, false, 0, EReason::ZeroInput, 0.0, 80.0, 0.0, 1.0, 0.0);
    FDamageCalcRequest Negated = MakeRequest(true, true);
    Negated.bNegated = true;
    CheckPaths(*this, TEXT("C8"), Source, Target, Negated, true, true,
        0, EReason::ExplicitNegated, 120.0, 80.0, 90.0, 0.75, 67.5);
    Negated.Block.bCompleteBlock = true;
    Negated.Power = 0.0;
    CheckPaths(*this, TEXT("Explicit before complete before zero"), Source, Target, Negated, true, true,
        0, EReason::ExplicitNegated, 120.0, 80.0, 0.0, 1.0, 0.0);
    Complete.Power = 0.0;
    CheckPaths(*this, TEXT("Complete before zero"), Source, Target, Complete, false, true,
        0, EReason::CompleteBlock, 120.0, 80.0, 0.0, 1.0, 0.0);
    for (const double Defense : {0.5, 0.0, -8.0})
    {
        FUnit LowDefense = MakeUnit(19);
        LowDefense.Attributes.GetDefense() = FNumericAttribute(Defense);
        CheckPaths(*this, FString::Printf(TEXT("Defense %g clamps to one"), Defense), Source, LowDefense,
            MakeRequest(), false, false, 7200, EReason::None, 120.0, 1.0, 7200.0, 1.0, 7200.0);
    }
    FDamageCalcRequest Modifiers = MakeRequest();
    Modifiers.PositionMultiplier = 1.2;
    CheckPaths(*this, TEXT("Position"), Source, Target, Modifiers, false, false,
        108, EReason::None, 120.0, 80.0, 90.0, 1.2, 108.0);
    Modifiers.PositionMultiplier = 1.0;
    Modifiers.IndependentModifiers = {0.9, 0.9};
    CheckPaths(*this, TEXT("Independent product 0.81"), Source, Target, Modifiers, false, false,
        72, EReason::None, 120.0, 80.0, 90.0, 0.81, 72.9);
    Modifiers.Crit.bForcedCrit = true;
    Modifiers.Crit.bCannotCrit = false;
    Modifiers.Block.bForcedBlock = true;
    Modifiers.Block.bCannotBlock = false;
    Modifiers.PositionMultiplier = 1.2;
    CheckPaths(*this, TEXT("Crit block position independents single floor"), Source, Target, Modifiers,
        true, true, 65, EReason::None, 120.0, 80.0, 90.0, 0.729, 65.61);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCalculatorCritBlockAndDeterminismTest,
    "WarChess.DamageCalculator.CritBlockAndDeterminism",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCalculatorCritBlockAndDeterminismTest::RunTest(const FString& Parameters)
{
    (void)Parameters;
    using namespace DamageCalculatorTests;
    struct FRollCase
    {
        const TCHAR* Name;
        double Chance;
        double Offset;
        double ExpectedChance;
        bool bForced;
        bool bCannot;
        bool bComplete;
    };
    const FRollCase Cases[] = {
        {TEXT("zero"), 0.0, 0.0, 0.0, false, false, false},
        {TEXT("one"), 1.0, 0.0, 1.0, false, false, false},
        {TEXT("positive offset"), 0.25, 0.375, 0.625, false, false, false},
        {TEXT("negative offset"), 0.75, -0.375, 0.375, false, false, false},
        {TEXT("lower clamp"), 0.25, -2.0, 0.0, false, false, true},
        {TEXT("upper clamp"), 0.75, 2.0, 1.0, false, false, true},
        {TEXT("forced at zero"), 0.0, 0.0, 0.0, true, false, true},
        {TEXT("immune at one"), 1.0, 0.0, 1.0, false, true, true},
        {TEXT("immune beats forced"), 1.0, 0.0, 1.0, true, true, true},
        {TEXT("complete without block"), 0.0, 0.0, 0.0, false, false, true},
        {TEXT("complete with block"), 1.0, 0.0, 1.0, false, false, true},
        {TEXT("ordinary probability"), 0.5, 0.0, 0.5, false, false, false}
    };
    for (const FRollCase& Case : Cases)
    {
        // 多种种子同时覆盖 Roll < Chance 的两侧与概率边界。
        for (const int32 Seed : {0, 1, 42, 987654, -17})
        {
            const FString Step = FString::Printf(TEXT("%s seed %d"), Case.Name, Seed);
            FUnit Source = MakeUnit(7);
            FUnit Target = MakeUnit(19);
            TestTrue(Step + TEXT(" crit setup"), Source.Attributes.GetCritChance().SetBaseValue(Case.Chance));
            TestTrue(Step + TEXT(" block setup"), Target.Attributes.GetBlockChance().SetBaseValue(Case.Chance));
            const FUnit SourceBefore = Source;
            const FUnit TargetBefore = Target;
            FRandomStream Baseline(Seed);
            const double ExpectedRoll = static_cast<double>(Baseline.GetFraction());
            const bool bTriggered = !Case.bCannot && (Case.bForced || ExpectedRoll < Case.ExpectedChance);
            FDamageCritParams CritParams;
            CritParams.ChanceOffset = Case.Offset;
            CritParams.bForcedCrit = Case.bForced;
            CritParams.bCannotCrit = Case.bCannot;
            FRandomStream CritStream(Seed);
            FDamageCritResult Crit = {true, 99.0, 99.0};
            TestEqual(Step + TEXT(" RollCrit status"),
                FDamageCalculator::RollCrit(Source, CritParams, CritStream, Crit), EStatus::Succeeded);
            CheckCrit(*this, Step, Crit, {bTriggered, Case.ExpectedChance, ExpectedRoll});
            TestEqual(Step + TEXT(" crit consumes exactly one"), CritStream.GetCurrentSeed(), Baseline.GetCurrentSeed());
            FRandomStream CritReplay(Seed);
            FDamageCritResult CritAgain;
            TestEqual(Step + TEXT(" crit replay status"),
                FDamageCalculator::RollCrit(Source, CritParams, CritReplay, CritAgain), EStatus::Succeeded);
            CheckCrit(*this, Step + TEXT(" crit reproducible"), CritAgain, Crit);
            TestEqual(Step + TEXT(" crit replay seed"), CritReplay.GetCurrentSeed(), CritStream.GetCurrentSeed());

            FDamageBlockParams BlockParams;
            BlockParams.ChanceOffset = Case.Offset;
            BlockParams.bForcedBlock = Case.bForced;
            BlockParams.bCannotBlock = Case.bCannot;
            BlockParams.bCompleteBlock = Case.bComplete;
            FRandomStream BlockStream(Seed);
            FDamageBlockResult Block = {true, true, 99.0, 99.0};
            TestEqual(Step + TEXT(" RollBlock status"),
                FDamageCalculator::RollBlock(Target, BlockParams, BlockStream, Block), EStatus::Succeeded);
            CheckBlock(*this, Step, Block,
                {bTriggered, bTriggered && Case.bComplete, Case.ExpectedChance, ExpectedRoll});
            TestEqual(Step + TEXT(" block consumes exactly one"), BlockStream.GetCurrentSeed(), Baseline.GetCurrentSeed());
            FRandomStream BlockReplay(Seed);
            FDamageBlockResult BlockAgain;
            TestEqual(Step + TEXT(" block replay status"),
                FDamageCalculator::RollBlock(Target, BlockParams, BlockReplay, BlockAgain), EStatus::Succeeded);
            CheckBlock(*this, Step + TEXT(" block reproducible"), BlockAgain, Block);
            TestEqual(Step + TEXT(" block replay seed"), BlockReplay.GetCurrentSeed(), BlockStream.GetCurrentSeed());
            CheckUnitState(*this, Step + TEXT(" source"), Source, SourceBefore, 500.0);
            CheckUnitState(*this, Step + TEXT(" target"), Target, TargetBefore, 500.0);
        }
    }

    // 穷举极端概率、强制/免疫冲突及显式否定，验证固定先暴击后格挡的两次消费。
    for (const double Chance : {0.0, 1.0})
    {
        for (int32 Flags = 0; Flags < 16; ++Flags)
        {
            for (const bool bNegated : {false, true})
            {
                const FString Step = FString::Printf(TEXT("Calculate chance %g flags %d negated %d"),
                    Chance, Flags, bNegated);
                FUnit Source = MakeUnit(7);
                FUnit Target = MakeUnit(19);
                TestTrue(Step + TEXT(" source chance"), Source.Attributes.GetCritChance().SetBaseValue(Chance));
                TestTrue(Step + TEXT(" target chance"), Target.Attributes.GetBlockChance().SetBaseValue(Chance));
                FDamageCalcRequest Request = MakeRequest();
                Request.Crit.bForcedCrit = (Flags & 1) != 0;
                Request.Crit.bCannotCrit = (Flags & 2) != 0;
                Request.Block.bForcedBlock = (Flags & 4) != 0;
                Request.Block.bCannotBlock = (Flags & 8) != 0;
                Request.Block.bCompleteBlock = true;
                Request.bNegated = bNegated;
                FRandomStream Baseline(271828);
                const double CritRoll = static_cast<double>(Baseline.GetFraction());
                const double BlockRoll = static_cast<double>(Baseline.GetFraction());
                const bool bCrit = !Request.Crit.bCannotCrit && (Request.Crit.bForcedCrit || CritRoll < Chance);
                const bool bBlocked = !Request.Block.bCannotBlock && (Request.Block.bForcedBlock || BlockRoll < Chance);
                FRandomStream Stream(271828);
                FDamageCalcResult Result = MakeDirtyResult();
                TestEqual(Step + TEXT(" status"),
                    FDamageCalculator::Calculate(Source, Target, Request, Stream, Result), EStatus::Succeeded);
                CheckCrit(*this, Step, Result.CritResult, {bCrit, Chance, CritRoll});
                CheckBlock(*this, Step, Result.BlockResult, {bBlocked, bBlocked, Chance, BlockRoll});
                TestEqual(Step + TEXT(" exactly two samples"), Stream.GetCurrentSeed(), Baseline.GetCurrentSeed());
                FRandomStream Replay(271828);
                FDamageCalcResult Again;
                TestEqual(Step + TEXT(" replay status"),
                    FDamageCalculator::Calculate(Source, Target, Request, Replay, Again), EStatus::Succeeded);
                CheckResult(*this, Step + TEXT(" reproducible"), Again, Result);
                TestEqual(Step + TEXT(" replay seed"), Replay.GetCurrentSeed(), Stream.GetCurrentSeed());
            }
        }
    }
    // 普通概率和偏移也须与同种子的完整分步流水线一致，随机流连续使用而非每次重置。
    const FUnit Source = MakeUnit(7);
    const FUnit Target = MakeUnit(19);
    FDamageCalcRequest Request = MakeRequest();
    Request.Crit = {};
    Request.Block = {};
    Request.Crit.ChanceOffset = 0.125;
    Request.Block.ChanceOffset = -0.125;
    FRandomStream CombinedStream(12345);
    FRandomStream StagedStream(12345);
    for (int32 Iteration = 0; Iteration < 16; ++Iteration)
    {
        const FString Step = FString::Printf(TEXT("Continuous stream %d"), Iteration);
        FDamageCritResult Crit;
        FDamageBlockResult Block;
        FDamageCalcResult Staged;
        FDamageCalcResult Combined;
        TestEqual(Step + TEXT(" crit"), FDamageCalculator::RollCrit(Source, Request.Crit, StagedStream, Crit), EStatus::Succeeded);
        TestEqual(Step + TEXT(" block"), FDamageCalculator::RollBlock(Target, Request.Block, StagedStream, Block), EStatus::Succeeded);
        TestEqual(Step + TEXT(" evaluate"), FDamageCalculator::Evaluate(Source, Target, Request, Crit, Block, Staged), EStatus::Succeeded);
        TestEqual(Step + TEXT(" calculate"), FDamageCalculator::Calculate(Source, Target, Request, CombinedStream, Combined), EStatus::Succeeded);
        CheckResult(*this, Step, Combined, Staged);
        TestEqual(Step + TEXT(" stream parity"), CombinedStream.GetCurrentSeed(), StagedStream.GetCurrentSeed());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCalculatorStagedInterventionTest,
    "WarChess.DamageCalculator.StagedIntervention",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCalculatorStagedInterventionTest::RunTest(const FString& Parameters)
{
    (void)Parameters;
    using namespace DamageCalculatorTests;
    const FUnit Source = MakeUnit(7);
    const FUnit Target = MakeUnit(19);
    const FUnit SourceBefore = Source;
    const FUnit TargetBefore = Target;
    for (const bool bChangeCritMultiplier : {false, true})
    {
        for (const bool bForceCrit : {false, true})
        {
            for (const bool bBackstab : {false, true})
            {
                const FString Step = FString::Printf(TEXT("AfterCrit multiplier %d crit %d tag %d"),
                    bChangeCritMultiplier, bForceCrit, bBackstab);
                FDamageCalcRequest Request = MakeRequest(bForceCrit);
                Request.Tags = {TEXT("Direct")};
                if (bBackstab) Request.Tags.Add(TEXT("Backstab"));
                FRandomStream Stream(112358);
                FRandomStream Baseline(112358);
                const double ExpectedCritRoll = static_cast<double>(Baseline.GetFraction());
                FDamageCritResult Crit;
                TestEqual(Step + TEXT(" RollCrit"), FDamageCalculator::RollCrit(Source, Request.Crit, Stream, Crit), EStatus::Succeeded);
                CheckCrit(*this, Step, Crit, {bForceCrit, 0.25, ExpectedCritRoll});
                TestEqual(Step + TEXT(" one sample"), Stream.GetCurrentSeed(), Baseline.GetCurrentSeed());
                const FDamageCritResult FrozenCrit = Crit;
                // 模拟 AfterCrit 的条件 Buff：两个分支分别修改独立因子或暴击倍率。
                if (Crit.bCrit && Request.Tags.Contains(TEXT("Backstab")))
                {
                    if (bChangeCritMultiplier) Request.CritMultiplier += 0.5;
                    else Request.IndependentModifiers.Add(1.5);
                }
                const bool bBuffExpected = bForceCrit && bBackstab;
                TestEqual(Step + TEXT(" independent count"), Request.IndependentModifiers.Num(),
                    bBuffExpected && !bChangeCritMultiplier ? 1 : 0);
                TestEqual(Step + TEXT(" crit multiplier"), Request.CritMultiplier,
                    bBuffExpected && bChangeCritMultiplier ? 2.0 : 1.5, 0.0);
                const double ExpectedBlockRoll = static_cast<double>(Baseline.GetFraction());
                FDamageBlockResult Block;
                TestEqual(Step + TEXT(" RollBlock"), FDamageCalculator::RollBlock(Target, Request.Block, Stream, Block), EStatus::Succeeded);
                CheckBlock(*this, Step, Block, {false, false, 0.5, ExpectedBlockRoll});
                const FDamageBlockResult FrozenBlock = Block;
                TestEqual(Step + TEXT(" two samples"), Stream.GetCurrentSeed(), Baseline.GetCurrentSeed());
                FDamageCalcResult Result;
                TestEqual(Step + TEXT(" Evaluate"), FDamageCalculator::Evaluate(Source, Target, Request, Crit, Block, Result), EStatus::Succeeded);
                const int32 ExpectedAmount = bBuffExpected ? (bChangeCritMultiplier ? 180 : 202) : (bForceCrit ? 135 : 90);
                CheckAmount(*this, Step, Result, Source, Request, ExpectedAmount, EReason::None);
                const double ExpectedProduct = bBuffExpected ? (bChangeCritMultiplier ? 2.0 : 2.25) : (bForceCrit ? 1.5 : 1.0);
                TestEqual(Step + TEXT(" base"), Result.BaseAmount, 90.0, 0.0);
                TestEqual(Step + TEXT(" product"), Result.ModifierProduct, ExpectedProduct, 0.0);
                TestEqual(Step + TEXT(" raw before floor"), Result.RawAmount, 90.0 * ExpectedProduct, 0.0);

                // 模拟 AfterBlock / BeforeCalc：修改参数不会重掷或回写已定稿结果。
                Request.Crit.bForcedCrit = !bForceCrit;
                Request.Crit.bCannotCrit = bForceCrit;
                Request.Crit.ChanceOffset = 1.0;
                Request.Block.bForcedBlock = true;
                Request.Block.bCannotBlock = false;
                Request.Block.bCompleteBlock = true;
                Request.Block.ChanceOffset = 1.0;
                Request.PositionMultiplier = 1.2; // AfterBlock
                FDamageCalcResult AfterBlock;
                TestEqual(Step + TEXT(" AfterBlock Evaluate"), FDamageCalculator::Evaluate(
                    Source, Target, Request, Crit, Block, AfterBlock), EStatus::Succeeded);
                TestEqual(Step + TEXT(" AfterBlock raw"), AfterBlock.RawAmount, 90.0 * ExpectedProduct * 1.2, 1.e-10);
                Request.IndependentModifiers.Add(0.9); // BeforeCalc
                FDamageCalcResult BeforeCalc;
                TestEqual(Step + TEXT(" BeforeCalc Evaluate"), FDamageCalculator::Evaluate(
                    Source, Target, Request, Crit, Block, BeforeCalc), EStatus::Succeeded);
                const double FinalRaw = 90.0 * ExpectedProduct * 1.2 * 0.9;
                TestEqual(Step + TEXT(" BeforeCalc raw"), BeforeCalc.RawAmount, FinalRaw, 1.e-10);
                CheckAmount(*this, Step + TEXT(" BeforeCalc"), BeforeCalc, Source, Request,
                    static_cast<int32>(FMath::FloorToDouble(FinalRaw)), EReason::None);
                CheckCrit(*this, Step + TEXT(" frozen input crit"), Crit, FrozenCrit);
                CheckBlock(*this, Step + TEXT(" frozen input block"), Block, FrozenBlock);
                CheckCrit(*this, Step + TEXT(" frozen output crit"), BeforeCalc.CritResult, FrozenCrit);
                CheckBlock(*this, Step + TEXT(" frozen output block"), BeforeCalc.BlockResult, FrozenBlock);
                CheckCrit(*this, Step + TEXT(" earlier output crit"), Result.CritResult, FrozenCrit);
                CheckBlock(*this, Step + TEXT(" earlier output block"), Result.BlockResult, FrozenBlock);
                TestEqual(Step + TEXT(" Evaluate consumes zero"), Stream.GetCurrentSeed(), Baseline.GetCurrentSeed());
                CheckUnitState(*this, Step + TEXT(" source"), Source, SourceBefore, 500.0);
                CheckUnitState(*this, Step + TEXT(" target"), Target, TargetBefore, 500.0);
            }
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCalculatorInvalidInputsAndOverflowTest,
    "WarChess.DamageCalculator.InvalidInputsAndOverflow",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCalculatorInvalidInputsAndOverflowTest::RunTest(const FString& Parameters)
{
    (void)Parameters;
    using namespace DamageCalculatorTests;
    const double NaN = std::numeric_limits<double>::quiet_NaN();
    const double Infinity = std::numeric_limits<double>::infinity();
    const double Maximum = std::numeric_limits<double>::max();
    const FUnit Source = MakeUnit(7);
    const FUnit Target = MakeUnit(19);
    const FDamageCalcRequest Valid = MakeRequest();
    const auto RejectCrit = [&](const FString& Step, const FUnit& TestSource,
        const FDamageCritParams& CritParams, EStatus ExpectedStatus)
    {
        const FUnit Before = TestSource;
        FRandomStream Stream(67890);
        const int32 InitialSeed = Stream.GetCurrentSeed();
        FDamageCritResult Result = {true, 42.0, 42.0};
        TestEqual(Step + TEXT(" status"), FDamageCalculator::RollCrit(TestSource, CritParams, Stream, Result), ExpectedStatus);
        CheckCrit(*this, Step + TEXT(" reset all fields"), Result, {});
        TestEqual(Step + TEXT(" zero samples"), Stream.GetCurrentSeed(), InitialSeed);
        CheckUnitState(*this, Step, TestSource, Before, Before.Attributes.GetHealth().GetCurrentValue());
    };
    const auto RejectBlock = [&](const FString& Step, const FUnit& TestTarget,
        const FDamageBlockParams& BlockParams, EStatus ExpectedStatus)
    {
        const FUnit Before = TestTarget;
        FRandomStream Stream(67890);
        const int32 InitialSeed = Stream.GetCurrentSeed();
        FDamageBlockResult Result = {true, true, 42.0, 42.0};
        TestEqual(Step + TEXT(" status"), FDamageCalculator::RollBlock(TestTarget, BlockParams, Stream, Result), ExpectedStatus);
        CheckBlock(*this, Step + TEXT(" reset all fields"), Result, {});
        TestEqual(Step + TEXT(" zero samples"), Stream.GetCurrentSeed(), InitialSeed);
        CheckUnitState(*this, Step, TestTarget, Before, Before.Attributes.GetHealth().GetCurrentValue());
    };
    const auto RejectBoth = [&](const FString& Step, const FUnit& TestSource, const FUnit& TestTarget,
        const FDamageCalcRequest& Request, EStatus ExpectedStatus, int32 ExpectedSamples)
    {
        const FUnit SourceBefore = TestSource;
        const FUnit TargetBefore = TestTarget;
        const FDamageCritResult Crit = {false, 0.25, 0.125};
        const FDamageBlockResult Block = {false, false, 0.5, 0.75};
        FDamageCalcResult Evaluated = MakeDirtyResult();
        TestEqual(Step + TEXT(" Evaluate status"), FDamageCalculator::Evaluate(
            TestSource, TestTarget, Request, Crit, Block, Evaluated), ExpectedStatus);
        CheckResult(*this, Step + TEXT(" Evaluate reset all fields"), Evaluated, {});
        CheckCrit(*this, Step + TEXT(" input crit unchanged"), Crit, {false, 0.25, 0.125});
        CheckBlock(*this, Step + TEXT(" input block unchanged"), Block, {false, false, 0.5, 0.75});
        FRandomStream Stream(67890);
        FRandomStream Baseline(67890);
        for (int32 Sample = 0; Sample < ExpectedSamples; ++Sample) (void)Baseline.GetFraction();
        FDamageCalcResult Calculated = MakeDirtyResult();
        TestEqual(Step + TEXT(" Calculate status"), FDamageCalculator::Calculate(
            TestSource, TestTarget, Request, Stream, Calculated), ExpectedStatus);
        CheckResult(*this, Step + TEXT(" Calculate reset all fields"), Calculated, {});
        TestEqual(Step + TEXT(" exact random consumption"), Stream.GetCurrentSeed(), Baseline.GetCurrentSeed());
        CheckUnitState(*this, Step + TEXT(" source"), TestSource, SourceBefore,
            SourceBefore.Attributes.GetHealth().GetCurrentValue());
        CheckUnitState(*this, Step + TEXT(" target"), TestTarget, TargetBefore,
            TargetBefore.Attributes.GetHealth().GetCurrentValue());
    };
    const int32 InvalidIDs[] = {INDEX_NONE, -5, MIN_int32};
    for (const int32 BadID : InvalidIDs)
    {
        FUnit BadSource = Source;
        FUnit BadTarget = Target;
        BadSource.UnitID = BadID;
        BadTarget.UnitID = BadID;
        const FString Step = FString::Printf(TEXT("Invalid ID %d"), BadID);
        RejectCrit(Step + TEXT(" crit"), BadSource, {}, EStatus::InvalidSource);
        RejectBlock(Step + TEXT(" block"), BadTarget, {}, EStatus::InvalidTarget);
        RejectBoth(Step + TEXT(" target"), Source, BadTarget, Valid, EStatus::InvalidTarget, 0);
        RejectBoth(Step + TEXT(" source"), BadSource, Target, Valid, EStatus::InvalidSource, 0);
        RejectBoth(Step + TEXT(" target before source"), BadSource, BadTarget, Valid, EStatus::InvalidTarget, 0);
        FDamageCalcRequest BadRequest = Valid;
        BadRequest.Power = -1.0;
        BadRequest.Crit.ChanceOffset = NaN;
        BadRequest.Block.ChanceOffset = Infinity;
        RejectBoth(Step + TEXT(" target before source before request"), BadSource, BadTarget,
            BadRequest, EStatus::InvalidTarget, 0);
        RejectBoth(Step + TEXT(" source before request"), BadSource, Target, BadRequest, EStatus::InvalidSource, 0);
        FDamageCritParams BadCrit;
        BadCrit.ChanceOffset = NaN;
        RejectCrit(Step + TEXT(" source before crit offset"), BadSource, BadCrit, EStatus::InvalidSource);
        FDamageBlockParams BadBlock;
        BadBlock.ChanceOffset = NaN;
        RejectBlock(Step + TEXT(" target before block offset"), BadTarget, BadBlock, EStatus::InvalidTarget);
    }

    for (const double BadPower : {-1.0, NaN, Infinity, -Infinity})
    {
        FDamageCalcRequest Request = Valid;
        Request.Power = BadPower;
        RejectBoth(FString::Printf(TEXT("Invalid power %g"), BadPower), Source, Target,
            Request, EStatus::InvalidRequest, 0);
        Request.bNegated = true;
        Request.Block.bForcedBlock = true;
        Request.Block.bCannotBlock = false;
        Request.Block.bCompleteBlock = true;
        RejectBoth(FString::Printf(TEXT("Invalid power cannot bypass via negation %g"), BadPower),
            Source, Target, Request, EStatus::InvalidRequest, 0);
    }
    struct FMultiplierField
    {
        const TCHAR* Name;
        double FDamageCalcRequest::* Member;
    };
    const FMultiplierField MultiplierFields[] = {
        {TEXT("CritMultiplier"), &FDamageCalcRequest::CritMultiplier},
        {TEXT("BlockMultiplier"), &FDamageCalcRequest::BlockMultiplier},
        {TEXT("PositionMultiplier"), &FDamageCalcRequest::PositionMultiplier}
    };
    for (const FMultiplierField& Field : MultiplierFields)
    {
        for (const double BadValue : {0.0, -0.5, NaN, Infinity, -Infinity})
        {
            FDamageCalcRequest Request = Valid;
            Request.*(Field.Member) = BadValue;
            const FString Step = FString::Printf(TEXT("Invalid %s %g"), Field.Name, BadValue);
            RejectBoth(Step, Source, Target, Request, EStatus::InvalidRequest, 0);
            // 未触发的暴击/格挡倍率也要校验；零输入与否定均不能跳过请求校验。
            Request.Power = 0.0;
            Request.bNegated = true;
            RejectBoth(Step + TEXT(" zero and negated"), Source, Target, Request, EStatus::InvalidRequest, 0);
        }
    }
    for (const double BadValue : {0.0, -0.5, NaN, Infinity, -Infinity})
    {
        for (int32 Index = 0; Index < 3; ++Index)
        {
            FDamageCalcRequest Request = Valid;
            Request.IndependentModifiers = {0.9, 1.1, 1.25};
            Request.IndependentModifiers[Index] = BadValue;
            const FString Step = FString::Printf(TEXT("Invalid independent %g at %d"), BadValue, Index);
            RejectBoth(Step, Source, Target, Request, EStatus::InvalidRequest, 0);
            Request.bNegated = true;
            RejectBoth(Step + TEXT(" negated"), Source, Target, Request, EStatus::InvalidRequest, 0);
        }
    }
    for (const double BadOffset : {NaN, Infinity, -Infinity})
    {
        FDamageCritParams CritParams;
        CritParams.ChanceOffset = BadOffset;
        CritParams.bForcedCrit = true;
        CritParams.bCannotCrit = true;
        FDamageBlockParams BlockParams;
        BlockParams.ChanceOffset = BadOffset;
        BlockParams.bForcedBlock = true;
        BlockParams.bCannotBlock = true;
        BlockParams.bCompleteBlock = true;
        RejectCrit(FString::Printf(TEXT("Invalid crit offset %g"), BadOffset), Source, CritParams, EStatus::InvalidRequest);
        RejectBlock(FString::Printf(TEXT("Invalid block offset %g"), BadOffset), Target, BlockParams, EStatus::InvalidRequest);
        for (int32 Stage = 0; Stage < 2; ++Stage)
        {
            for (const bool bNegated : {false, true})
            {
                FDamageCalcRequest Request = Valid;
                if (Stage == 0) Request.Crit.ChanceOffset = BadOffset;
                else Request.Block.ChanceOffset = BadOffset;
                Request.bNegated = bNegated;
                const FString Step = FString::Printf(TEXT("Invalid offset %g stage %d negated %d"), BadOffset, Stage, bNegated);
                FRandomStream Stream(67890);
                const int32 InitialSeed = Stream.GetCurrentSeed();
                FDamageCalcResult Result = MakeDirtyResult();
                TestEqual(Step + TEXT(" Calculate status"), FDamageCalculator::Calculate(
                    Source, Target, Request, Stream, Result), EStatus::InvalidRequest);
                CheckResult(*this, Step + TEXT(" reset"), Result, {});
                TestEqual(Step + TEXT(" zero samples even for invalid block offset"), Stream.GetCurrentSeed(), InitialSeed);
                // 第 6.1 节：Evaluate 只消费定稿结果，不再校验或读取判定阶段的 ChanceOffset。
                FDamageCalcResult Evaluated = MakeDirtyResult();
                TestEqual(Step + TEXT(" Evaluate ignores completed params"), FDamageCalculator::Evaluate(
                    Source, Target, Request, {}, {}, Evaluated), EStatus::Succeeded);
                CheckAmount(*this, Step, Evaluated, Source, Request,
                    bNegated ? 0 : 90, bNegated ? EReason::ExplicitNegated : EReason::None);
            }
        }
    }

    // 属性公开 API 拒绝非有限值，不能借 SetBaseValue 注入 NaN/Inf 后误测旧的有效值。
    // 不修改现有属性类、私有布局或通过未定义行为破坏其有限值不变量。
    for (const double NonFinite : {NaN, Infinity, -Infinity})
    {
        FUnit Guarded = MakeUnit(7);
        const FUnit Before = Guarded;
        for (FNumericAttribute* Attribute : {&Guarded.Attributes.GetAttack(), &Guarded.Attributes.GetDefense(),
            &Guarded.Attributes.GetCritChance(), &Guarded.Attributes.GetBlockChance()})
        {
            TestFalse(TEXT("Nonfinite attribute base rejected at public boundary"), Attribute->SetBaseValue(NonFinite));
            TestFalse(TEXT("Nonfinite attribute modifier rejected at public boundary"),
                Attribute->AddModifier(EAttributeModifierType::Flat, NonFinite).IsValid());
        }
        CheckUnitState(*this, TEXT("Attribute finite invariant"), Guarded, Before, 500.0);
    }

    FUnit UnitAttackOne = Source;
    FUnit UnitDefenseOne = Target;
    UnitAttackOne.Attributes.GetAttack() = FNumericAttribute(1.0);
    UnitDefenseOne.Attributes.GetDefense() = FNumericAttribute(1.0);
    for (const double ExtraFraction : {0.0, 0.75})
    {
        FDamageCalcRequest Boundary = Valid;
        Boundary.Power = static_cast<double>(MAX_int32) + ExtraFraction;
        CheckPaths(*this, TEXT("Floor at int32 maximum remains valid"), UnitAttackOne, UnitDefenseOne,
            Boundary, false, false, MAX_int32, EReason::None, 1.0, 1.0, Boundary.Power, 1.0, Boundary.Power);
    }
    FDamageCalcRequest TooLarge = Valid;
    TooLarge.Power = static_cast<double>(MAX_int32) + 1.0;
    RejectBoth(TEXT("Floor exceeds int32 maximum"), UnitAttackOne, UnitDefenseOne, TooLarge, EStatus::NumericOverflow, 2);
    TooLarge.Power = 1.e100;
    RejectBoth(TEXT("Finite huge raw exceeds int32"), Source, Target, TooLarge, EStatus::NumericOverflow, 2);
    FDamageCalcRequest BaseOverflow = Valid;
    BaseOverflow.Power = Maximum;
    RejectBoth(TEXT("Base multiplication becomes infinity"), Source, Target, BaseOverflow, EStatus::NumericOverflow, 2);
    FDamageCalcRequest ProductOverflow = Valid;
    ProductOverflow.PositionMultiplier = Maximum;
    ProductOverflow.IndependentModifiers = {Maximum, 1.e-300};
    RejectBoth(TEXT("Intermediate product infinity cannot recover via tiny later factor"),
        UnitAttackOne, UnitDefenseOne, ProductOverflow, EStatus::NumericOverflow, 2);
    FDamageCalcRequest RawOverflow = Valid;
    RawOverflow.Power = 1.e200;
    RawOverflow.PositionMultiplier = 1.e200;
    RejectBoth(TEXT("Finite base and product overflow at raw multiplication"), Source, Target, RawOverflow,
        EStatus::NumericOverflow, 2);
    // 请求错误优先于读取有效但会在计算中溢出的攻防，且不得掷随机数。
    FUnit HugeAttack = Source;
    TestTrue(TEXT("Huge finite attack setup"), HugeAttack.Attributes.GetAttack().SetBaseValue(Maximum));
    FDamageCalcRequest InvalidBeforeOverflow = Valid;
    InvalidBeforeOverflow.PositionMultiplier = 0.0;
    RejectBoth(TEXT("Invalid request before numeric overflow"), HugeAttack, Target, InvalidBeforeOverflow,
        EStatus::InvalidRequest, 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCalculatorPipelineWithDamageCMDTest,
    "WarChess.DamageCalculator.PipelineWithDamageCMD",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCalculatorPipelineWithDamageCMDTest::RunTest(const FString& Parameters)
{
    (void)Parameters;
    using namespace DamageCalculatorTests;
    const FUnit Source = MakeUnit(7);
    const FUnit SourceBefore = Source;
    const auto CheckPipeline = [&](const FString& Step, double InitialHealth,
        const FDamageCalcRequest& Request, int32 ExpectedAmount, EReason ExpectedReason,
        EDamageApplyStatus ExpectedApplyStatus, const FDamageApplyResult& ExpectedApply)
    {
        FDamageCalcResult Combined;
        FDamageCalcResult Staged;
        FRandomStream CombinedStream(424242);
        FRandomStream StagedStream(424242);
        FRandomStream Baseline(424242);
        (void)Baseline.GetFraction();
        (void)Baseline.GetFraction();
        for (const bool bStaged : {false, true})
        {
            const FString Path = Step + (bStaged ? TEXT(" staged") : TEXT(" combined"));
            FUnit Target = MakeUnit(19, InitialHealth);
            const FUnit TargetBefore = Target;
            FDamageCalcResult& Calculated = bStaged ? Staged : Combined;
            FRandomStream& Stream = bStaged ? StagedStream : CombinedStream;
            if (bStaged)
            {
                FDamageCritResult Crit;
                FDamageBlockResult Block;
                TestEqual(Path + TEXT(" RollCrit"), FDamageCalculator::RollCrit(Source, Request.Crit, Stream, Crit), EStatus::Succeeded);
                TestEqual(Path + TEXT(" RollBlock"), FDamageCalculator::RollBlock(Target, Request.Block, Stream, Block), EStatus::Succeeded);
                TestEqual(Path + TEXT(" Evaluate"), FDamageCalculator::Evaluate(Source, Target, Request, Crit, Block, Calculated), EStatus::Succeeded);
            }
            else
            {
                TestEqual(Path + TEXT(" Calculate"), FDamageCalculator::Calculate(Source, Target, Request, Stream, Calculated), EStatus::Succeeded);
            }
            TestEqual(Path + TEXT(" two samples"), Stream.GetCurrentSeed(), Baseline.GetCurrentSeed());
            CheckAmount(*this, Path, Calculated, Source, Request, ExpectedAmount, ExpectedReason);
            CheckUnitState(*this, Path + TEXT(" target before CMD"), Target, TargetBefore, InitialHealth);
            const FDamageCalcResult CalculationBeforeApply = Calculated;
            FDamageApplyResult Applied = {true, 999.0, 888.0, 777.0, 666.0, true};
            TestEqual(Path + TEXT(" Apply status"), FDamageCMD::Apply(Target, Calculated.Application, Applied), ExpectedApplyStatus);
            TestEqual(Path + TEXT(" applied negated"), Applied.bNegated, ExpectedApply.bNegated);
            TestEqual(Path + TEXT(" previous health"), Applied.PreviousHealth, ExpectedApply.PreviousHealth, 0.0);
            TestEqual(Path + TEXT(" remaining health"), Applied.RemainingHealth, ExpectedApply.RemainingHealth, 0.0);
            TestEqual(Path + TEXT(" applied amount"), Applied.AppliedAmount, ExpectedApply.AppliedAmount, 0.0);
            TestEqual(Path + TEXT(" overkill"), Applied.Overkill, ExpectedApply.Overkill, 0.0);
            TestEqual(Path + TEXT(" killed"), Applied.bKilled, ExpectedApply.bKilled);
            if (ExpectedApplyStatus == EDamageApplyStatus::Applied)
            {
                TestEqual(Path + TEXT(" applied plus overkill"), Applied.AppliedAmount + Applied.Overkill,
                    static_cast<double>(ExpectedAmount), 0.0);
            }
            const double ExpectedHealth = ExpectedApplyStatus == EDamageApplyStatus::Applied
                ? ExpectedApply.RemainingHealth : InitialHealth;
            CheckUnitState(*this, Path + TEXT(" target after CMD"), Target, TargetBefore, ExpectedHealth);
            CheckUnitState(*this, Path + TEXT(" source after CMD"), Source, SourceBefore, 500.0);
            CheckResult(*this, Path + TEXT(" CMD preserves application tags and source"), Calculated, CalculationBeforeApply);
            TestTrue(Path + TEXT(" tags passed through"), Calculated.Application.Tags == Request.Tags);
            TestEqual(Path + TEXT(" source passed through"), Calculated.Application.SourceUnitId, Source.UnitID);
        }
        CheckResult(*this, Step + TEXT(" complete path parity"), Combined, Staged);
    };
    CheckPipeline(TEXT("C1 normal"), 200.0, MakeRequest(), 90, EReason::None, EDamageApplyStatus::Applied,
        {false, 200.0, 110.0, 90.0, 0.0, false});
    CheckPipeline(TEXT("C4 crit block"), 100.0, MakeRequest(true, true), 67, EReason::None, EDamageApplyStatus::Applied,
        {false, 100.0, 33.0, 67.0, 0.0, false});
    CheckPipeline(TEXT("Exact kill"), 90.0, MakeRequest(), 90, EReason::None, EDamageApplyStatus::Applied,
        {false, 90.0, 0.0, 90.0, 0.0, true});
    CheckPipeline(TEXT("Overkill"), 20.0, MakeRequest(), 90, EReason::None, EDamageApplyStatus::Applied,
        {false, 20.0, 0.0, 20.0, 70.0, true});
    FDamageCalcRequest Complete = MakeRequest(true, true);
    Complete.Block.bCompleteBlock = true;
    CheckPipeline(TEXT("Complete block"), 100.0, Complete, 0, EReason::CompleteBlock, EDamageApplyStatus::Negated,
        {true, 100.0, 100.0, 0.0, 0.0, false});
    FDamageCalcRequest Zero = MakeRequest();
    Zero.Power = 0.0;
    CheckPipeline(TEXT("Zero input"), 100.0, Zero, 0, EReason::ZeroInput, EDamageApplyStatus::Negated,
        {true, 100.0, 100.0, 0.0, 0.0, false});
    FDamageCalcRequest Negated = MakeRequest(true);
    Negated.bNegated = true;
    CheckPipeline(TEXT("Explicit negation"), 100.0, Negated, 0, EReason::ExplicitNegated, EDamageApplyStatus::Negated,
        {true, 100.0, 100.0, 0.0, 0.0, false});
    CheckPipeline(TEXT("Dead target calculated then rejected by CMD"), 0.0, MakeRequest(), 90,
        EReason::None, EDamageApplyStatus::TargetAlreadyDead, {});
    return true;
}

#endif
