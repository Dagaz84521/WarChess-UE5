#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Commands/DamageCMD.h"
#include "Unit/Unit.h"

namespace DamageCMDTests
{
using EStatus = EDamageApplyStatus;

FUnit MakeUnit(int32 UnitID, double Health)
{
    FWarChessAttributeConfig Config;
    Config.Health = Health;
    Config.MaxHealth = 100.0;
    Config.Attack = 32.0;
    Config.Defense = 16.0;
    Config.CritChance = 0.125;
    Config.BlockChance = 0.25;
    Config.DodgeChance = 0.375;
    Config.HitChance = 0.5;
    Config.CounterChance = 0.0625;
    Config.Movement = 3.75;
    Config.MaxMovement = 7.0;

    FUnit Unit;
    Unit.UnitID = UnitID;
    Unit.TeamID = 2;
    Unit.FacingDirection = EHexDirection::BottomLeft;
    Unit.Attributes = FWarChessAttributeSet(Config);
    return Unit;
}

void CheckUnitState(FAutomationTestBase& Test, const FString& Step, const FUnit& Unit,
    const FUnit& Before, double ExpectedHealth)
{
    using namespace WarChessAttributeIds;
    Test.TestEqual(Step + TEXT(" unit ID"), Unit.UnitID, Before.UnitID);
    Test.TestEqual(Step + TEXT(" team ID"), Unit.TeamID, Before.TeamID);
    Test.TestTrue(Step + TEXT(" facing"), Unit.FacingDirection == Before.FacingDirection);
    Test.TestEqual(Step + TEXT(" attribute count"), Unit.Attributes.GetAttributeCount(),
        Before.Attributes.GetAttributeCount());
    for (const FName Id : {Attack, Defense, CritChance, BlockChance, DodgeChance, HitChance, CounterChance})
    {
        const FString Field = Step + TEXT(" ") + Id.ToString();
        const FNumericAttribute* Actual = Unit.Attributes.FindNumericAttribute(Id);
        if (Test.TestNotNull(Field, Actual))
        {
            const FNumericAttribute& Original = *Before.Attributes.FindNumericAttribute(Id);
            Test.TestEqual(Field + TEXT(" value"), Actual->GetValue(), Original.GetValue(), 0.0);
            Test.TestEqual(Field + TEXT(" base"), Actual->GetBaseValue(), Original.GetBaseValue(), 0.0);
        }
    }
    for (const FName Id : {Health, Movement})
    {
        const FString Field = Step + TEXT(" ") + Id.ToString();
        const FResourceAttribute* Actual = Unit.Attributes.FindResourceAttribute(Id);
        if (Test.TestNotNull(Field, Actual))
        {
            const FResourceAttribute& Original = *Before.Attributes.FindResourceAttribute(Id);
            Test.TestEqual(Field + TEXT(" current"), Actual->GetCurrentValue(),
                Id == Health ? ExpectedHealth : Original.GetCurrentValue(), 0.0);
            Test.TestEqual(Field + TEXT(" maximum"), Actual->GetMaximumValue(), Original.GetMaximumValue(), 0.0);
            Test.TestEqual(Field + TEXT(" maximum base"), Actual->GetMaximum().GetBaseValue(),
                Original.GetMaximum().GetBaseValue(), 0.0);
            if (Id == Movement)
            {
                Test.TestEqual(Field + TEXT(" move points"), Unit.GetMovePoint(), Before.GetMovePoint());
            }
        }
    }
}

FDamageApplyResult MakeDirtyResult()
{
    return {true, 999.0, 555.0, 77.0, 88.0, true};
}

void CheckApply(FAutomationTestBase& Test, const FString& Step, FUnit& Unit,
    const FDamageApplication& Application, EStatus ExpectedStatus, const FDamageApplyResult& Expected)
{
    const FUnit Before = Unit;
    const FDamageApplication Original = Application;
    FDamageApplyResult Result = MakeDirtyResult();
    const EStatus Status = FDamageCMD::Apply(Unit, Application, Result);

    Test.TestEqual(Step + TEXT(" status"), Status, ExpectedStatus);
    Test.TestEqual(Step + TEXT(" negated"), Result.bNegated, Expected.bNegated);
    Test.TestEqual(Step + TEXT(" previous health"), Result.PreviousHealth, Expected.PreviousHealth, 0.0);
    Test.TestEqual(Step + TEXT(" remaining health"), Result.RemainingHealth, Expected.RemainingHealth, 0.0);
    Test.TestEqual(Step + TEXT(" applied"), Result.AppliedAmount, Expected.AppliedAmount, 0.0);
    Test.TestEqual(Step + TEXT(" overkill"), Result.Overkill, Expected.Overkill, 0.0);
    Test.TestEqual(Step + TEXT(" killed"), Result.bKilled, Expected.bKilled);
    if (ExpectedStatus == EStatus::Applied)
    {
        Test.TestEqual(Step + TEXT(" applied + overkill"), Result.AppliedAmount + Result.Overkill,
            static_cast<double>(Original.Amount), 0.0);
    }
    CheckUnitState(Test, Step, Unit, Before, ExpectedStatus == EStatus::Applied
        ? Expected.RemainingHealth : Before.Attributes.GetHealth().GetCurrentValue());
    Test.TestEqual(Step + TEXT(" input source"), Application.SourceUnitId, Original.SourceUnitId);
    Test.TestEqual(Step + TEXT(" input amount"), Application.Amount, Original.Amount);
    Test.TestEqual(Step + TEXT(" input negated"), Application.bNegated, Original.bNegated);
    Test.TestTrue(Step + TEXT(" input tags"), Application.Tags == Original.Tags);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCMDApplyDamageAndDeathTest, "WarChess.DamageCMD.ApplyDamageAndDeath",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCMDApplyDamageAndDeathTest::RunTest(const FString& Parameters)
{
    using namespace DamageCMDTests;
    FUnit Target = MakeUnit(0, 100.0);
    CheckApply(*this, TEXT("Tagged hit"), Target, {1, 30, false, {TEXT("Burn")}}, EStatus::Applied,
        {false, 100.0, 70.0, 30.0, 0.0, false});
    CheckApply(*this, TEXT("Minimum damage"), Target, {1, 1}, EStatus::Applied,
        {false, 70.0, 69.0, 1.0, 0.0, false});

    FUnit Exact = MakeUnit(1, 30.0);
    CheckApply(*this, TEXT("Exact lethal hit"), Exact, {0, 30}, EStatus::Applied,
        {false, 30.0, 0.0, 30.0, 0.0, true});
    FUnit Excess = MakeUnit(1, 10.0);
    CheckApply(*this, TEXT("ADR-005 overkill"), Excess, {0, 30}, EStatus::Applied,
        {false, 10.0, 0.0, 10.0, 20.0, true});

    FUnit Repeated = MakeUnit(1, 50.0);
    CheckApply(*this, TEXT("First hit from environment"), Repeated, {INDEX_NONE, 20}, EStatus::Applied,
        {false, 50.0, 30.0, 20.0, 0.0, false});
    CheckApply(*this, TEXT("Second hit from self"), Repeated, {Repeated.UnitID, 40}, EStatus::Applied,
        {false, 30.0, 0.0, 30.0, 10.0, true});
    CheckApply(*this, TEXT("Third hit after death"), Repeated, {0, 10}, EStatus::TargetAlreadyDead, {});

    FUnit Full = MakeUnit(1, 100.0);
    CheckApply(*this, TEXT("Maximum integer damage"), Full, {0, MAX_int32}, EStatus::Applied,
        {false, 100.0, 0.0, 100.0, static_cast<double>(MAX_int32) - 100.0, true});
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCMDFractionalHealthAndModifiersTest, "WarChess.DamageCMD.FractionalHealthAndModifiers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCMDFractionalHealthAndModifiersTest::RunTest(const FString& Parameters)
{
    using namespace DamageCMDTests;
    FUnit UnitA = MakeUnit(1, 10.5);
    const FUnit Snapshot = UnitA;
    CheckApply(*this, TEXT("Fractional nonlethal hit"), UnitA, {0, 4}, EStatus::Applied,
        {false, 10.5, 6.5, 4.0, 0.0, false});
    CheckUnitState(*this, TEXT("Isolated copy"), Snapshot, MakeUnit(1, 10.5), 10.5);

    FUnit Fractional = MakeUnit(1, 0.25);
    CheckApply(*this, TEXT("Fractional overkill"), Fractional, {0, 1}, EStatus::Applied,
        {false, 0.25, 0.0, 0.25, 0.75, true});

    FUnit Modified = MakeUnit(1, 100.0);
    const FUnit Unmodified = Modified;
    FResourceAttribute& Health = Modified.Attributes.GetHealth();
    const auto Policy = EResourceMaximumChangePolicy::KeepCurrent;
    const FGuid HealthHandle = Health.AddMaximumModifier(EAttributeModifierType::Flat, 20.0, Policy);
    TestTrue(TEXT("Health modifier installed"), HealthHandle.IsValid());
    Health.Refill();
    TestEqual(TEXT("Modified health maximum"), Health.GetMaximumValue(), 120.0, 0.0);
    TestEqual(TEXT("Modified health maximum base"), Health.GetMaximum().GetBaseValue(), 100.0, 0.0);
    CheckApply(*this, TEXT("Hit with maximum modifier"), Modified, {0, 30}, EStatus::Applied,
        {false, 120.0, 90.0, 30.0, 0.0, false});
    TestTrue(TEXT("Original health handle still removable"), Health.RemoveMaximumModifier(HealthHandle, Policy));
    CheckUnitState(*this, TEXT("After modifier removal"), Modified, Unmodified, 90.0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCMDNegatedDamageTest, "WarChess.DamageCMD.NegatedDamage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCMDNegatedDamageTest::RunTest(const FString& Parameters)
{
    using namespace DamageCMDTests;
    FUnit Target = MakeUnit(1, 63.0);
    const FDamageApplyResult Unharmed = {true, 63.0, 63.0, 0.0, 0.0, false};
    CheckApply(*this, TEXT("Negated zero"), Target, {0, 0, true}, EStatus::Negated, Unharmed);
    CheckApply(*this, TEXT("Negated positive"), Target, {0, 90, true}, EStatus::Negated, Unharmed);
    CheckApply(*this, TEXT("Negated environmental poison"), Target, {INDEX_NONE, 25, true, {TEXT("Poison")}},
        EStatus::Negated, Unharmed);
    FUnit Low = MakeUnit(1, 10.0);
    CheckApply(*this, TEXT("Negated lethal hit"), Low, {0, 999, true}, EStatus::Negated,
        {true, 10.0, 10.0, 0.0, 0.0, false});
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageCMDValidationAndPrecedenceTest, "WarChess.DamageCMD.ValidationAndPrecedence",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamageCMDValidationAndPrecedenceTest::RunTest(const FString& Parameters)
{
    using namespace DamageCMDTests;
    const auto Reject = [&](int32 TargetID, double Health, int32 SourceID, int32 Amount, bool bNegated, EStatus Status)
    {
        const FString Step = FString::Printf(TEXT("Target %d, health %g, source %d, amount %d, negated %d"),
            TargetID, Health, SourceID, Amount, bNegated);
        FUnit Target = MakeUnit(TargetID, Health);
        CheckApply(*this, Step, Target, {SourceID, Amount, bNegated, {TEXT("Counter")}}, Status, {});
    };

    const int32 InvalidTargetIDs[] = {INDEX_NONE, -5};
    for (const int32 TargetID : InvalidTargetIDs)
    {
        Reject(TargetID, 63.0, 0, 10, false, EStatus::InvalidTarget);
    }
    for (const int32 SourceID : {-2, MIN_int32})
    {
        Reject(1, 63.0, SourceID, 10, false, EStatus::InvalidSource);
    }
    for (const int32 Amount : {0, -1, MIN_int32})
    {
        Reject(1, 63.0, 0, Amount, false, EStatus::InvalidAmount);
    }
    Reject(1, 63.0, 0, -1, true, EStatus::InvalidAmount);

    Reject(1, 0.0, 0, 10, false, EStatus::TargetAlreadyDead);
    Reject(1, 0.0, 0, 0, true, EStatus::TargetAlreadyDead);
    Reject(1, 0.0, 0, 10, true, EStatus::TargetAlreadyDead);

    Reject(INDEX_NONE, 0.0, -2, -5, false, EStatus::InvalidTarget);
    Reject(1, 0.0, -2, -5, false, EStatus::InvalidSource);
    Reject(1, 0.0, 0, 0, false, EStatus::InvalidAmount);
    Reject(1, 0.0, 0, -1, true, EStatus::InvalidAmount);
    return true;
}

#endif
