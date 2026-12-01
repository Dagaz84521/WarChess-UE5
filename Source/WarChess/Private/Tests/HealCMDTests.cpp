#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Commands/DamageCMD.h"
#include "Commands/HealCMD.h"
#include "Unit/Unit.h"

namespace HealCMDTests
{
using EStatus = EHealApplyStatus;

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

FHealApplyResult MakeDirtyResult()
{
    return {true, 999.0, 555.0, 77.0, 88.0};
}

void CheckApply(FAutomationTestBase& Test, const FString& Step, FUnit& Unit,
    const FHealApplication& Application, EStatus ExpectedStatus, const FHealApplyResult& Expected)
{
    const FUnit Before = Unit;
    const FHealApplication Original = Application;
    FHealApplyResult Result = MakeDirtyResult();
    const EStatus Status = FHealCMD::Apply(Unit, Application, Result);

    Test.TestEqual(Step + TEXT(" status"), Status, ExpectedStatus);
    Test.TestEqual(Step + TEXT(" negated"), Result.bNegated, Expected.bNegated);
    Test.TestEqual(Step + TEXT(" previous health"), Result.PreviousHealth, Expected.PreviousHealth, 0.0);
    Test.TestEqual(Step + TEXT(" current health"), Result.CurrentHealth, Expected.CurrentHealth, 0.0);
    Test.TestEqual(Step + TEXT(" applied"), Result.AppliedAmount, Expected.AppliedAmount, 0.0);
    Test.TestEqual(Step + TEXT(" overheal"), Result.Overheal, Expected.Overheal, 0.0);
    if (ExpectedStatus == EStatus::Applied)
    {
        Test.TestEqual(Step + TEXT(" applied + overheal"), Result.AppliedAmount + Result.Overheal,
            static_cast<double>(Original.Amount), 0.0);
    }
    CheckUnitState(Test, Step, Unit, Before, ExpectedStatus == EStatus::Applied
        ? Expected.CurrentHealth : Before.Attributes.GetHealth().GetCurrentValue());
    Test.TestEqual(Step + TEXT(" input source"), Application.SourceUnitId, Original.SourceUnitId);
    Test.TestEqual(Step + TEXT(" input amount"), Application.Amount, Original.Amount);
    Test.TestEqual(Step + TEXT(" input negated"), Application.bNegated, Original.bNegated);
    Test.TestTrue(Step + TEXT(" input tags"), Application.Tags == Original.Tags);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealCMDApplyHealAndOverhealTest, "WarChess.HealCMD.ApplyHealAndOverheal",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHealCMDApplyHealAndOverhealTest::RunTest(const FString& Parameters)
{
    using namespace HealCMDTests;
    FUnit Target = MakeUnit(0, 40.0);
    CheckApply(*this, TEXT("Tagged heal"), Target, {1, 30, false, {TEXT("PoisonHeal")}}, EStatus::Applied,
        {false, 40.0, 70.0, 30.0, 0.0});
    CheckApply(*this, TEXT("Minimum heal"), Target, {1, 1}, EStatus::Applied,
        {false, 70.0, 71.0, 1.0, 0.0});

    FUnit Exact = MakeUnit(1, 70.0);
    CheckApply(*this, TEXT("Exact full heal"), Exact, {0, 30}, EStatus::Applied,
        {false, 70.0, 100.0, 30.0, 0.0});
    FUnit Excess = MakeUnit(1, 90.0);
    CheckApply(*this, TEXT("Overheal"), Excess, {0, 30}, EStatus::Applied,
        {false, 90.0, 100.0, 10.0, 20.0});
    CheckApply(*this, TEXT("Heal at full health"), Excess, {0, 25}, EStatus::Applied,
        {false, 100.0, 100.0, 0.0, 25.0});

    FUnit Repeated = MakeUnit(1, 50.0);
    CheckApply(*this, TEXT("First heal from environment"), Repeated, {INDEX_NONE, 20, false, {TEXT("Rest")}},
        EStatus::Applied, {false, 50.0, 70.0, 20.0, 0.0});
    CheckApply(*this, TEXT("Second heal from self with overheal"), Repeated, {Repeated.UnitID, 40, false, {TEXT("Lifesteal")}},
        EStatus::Applied, {false, 70.0, 100.0, 30.0, 10.0});

    FDamageApplyResult LethalResult;
    TestEqual(TEXT("Kill unit before heal check"), FDamageCMD::Apply(Repeated, {0, 120}, LethalResult),
        EDamageApplyStatus::Applied);
    TestTrue(TEXT("Unit killed"), LethalResult.bKilled);
    CheckApply(*this, TEXT("Heal after death does not revive"), Repeated, {0, 10}, EStatus::TargetAlreadyDead, {});

    FUnit Low = MakeUnit(1, 10.0);
    CheckApply(*this, TEXT("Maximum integer heal"), Low, {0, MAX_int32}, EStatus::Applied,
        {false, 10.0, 100.0, 90.0, static_cast<double>(MAX_int32) - 90.0});
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealCMDFractionalHealthAndModifiersTest, "WarChess.HealCMD.FractionalHealthAndModifiers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHealCMDFractionalHealthAndModifiersTest::RunTest(const FString& Parameters)
{
    using namespace HealCMDTests;
    FUnit UnitA = MakeUnit(1, 10.5);
    const FUnit Snapshot = UnitA;
    CheckApply(*this, TEXT("Fractional heal"), UnitA, {0, 4}, EStatus::Applied,
        {false, 10.5, 14.5, 4.0, 0.0});
    CheckUnitState(*this, TEXT("Isolated copy"), Snapshot, MakeUnit(1, 10.5), 10.5);

    FUnit Fractional = MakeUnit(1, 99.75);
    CheckApply(*this, TEXT("Fractional overheal"), Fractional, {0, 1}, EStatus::Applied,
        {false, 99.75, 100.0, 0.25, 0.75});

    FUnit Modified = MakeUnit(1, 90.0);
    const FUnit Unmodified = Modified;
    FResourceAttribute& Health = Modified.Attributes.GetHealth();
    const auto Policy = EResourceMaximumChangePolicy::KeepCurrent;
    const FGuid HealthHandle = Health.AddMaximumModifier(EAttributeModifierType::Flat, 20.0, Policy);
    TestTrue(TEXT("Health modifier installed"), HealthHandle.IsValid());
    TestEqual(TEXT("Modified health maximum"), Health.GetMaximumValue(), 120.0, 0.0);
    TestEqual(TEXT("Modified health maximum base"), Health.GetMaximum().GetBaseValue(), 100.0, 0.0);
    CheckApply(*this, TEXT("Heal with maximum modifier"), Modified, {0, 40}, EStatus::Applied,
        {false, 90.0, 120.0, 30.0, 10.0});
    TestTrue(TEXT("Original health handle still removable"), Health.RemoveMaximumModifier(HealthHandle, Policy));
    CheckUnitState(*this, TEXT("After modifier removal"), Modified, Unmodified, 100.0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealCMDNegatedHealTest, "WarChess.HealCMD.NegatedHeal",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHealCMDNegatedHealTest::RunTest(const FString& Parameters)
{
    using namespace HealCMDTests;
    FUnit Target = MakeUnit(1, 63.0);
    const FHealApplyResult Unhealed = {true, 63.0, 63.0, 0.0, 0.0};
    CheckApply(*this, TEXT("Negated zero"), Target, {0, 0, true}, EStatus::Negated, Unhealed);
    CheckApply(*this, TEXT("Negated positive"), Target, {0, 90, true}, EStatus::Negated, Unhealed);
    CheckApply(*this, TEXT("Negated environmental regen"), Target, {INDEX_NONE, 25, true, {TEXT("Regen")}},
        EStatus::Negated, Unhealed);

    FUnit Full = MakeUnit(1, 100.0);
    CheckApply(*this, TEXT("Negated heal at full health"), Full, {0, 50, true}, EStatus::Negated,
        {true, 100.0, 100.0, 0.0, 0.0});
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealCMDValidationAndPrecedenceTest, "WarChess.HealCMD.ValidationAndPrecedence",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHealCMDValidationAndPrecedenceTest::RunTest(const FString& Parameters)
{
    using namespace HealCMDTests;
    const auto Reject = [&](int32 TargetID, double Health, int32 SourceID, int32 Amount, bool bNegated, EStatus Status)
    {
        const FString Step = FString::Printf(TEXT("Target %d, health %g, source %d, amount %d, negated %d"),
            TargetID, Health, SourceID, Amount, bNegated);
        FUnit Target = MakeUnit(TargetID, Health);
        CheckApply(*this, Step, Target, {SourceID, Amount, bNegated, {TEXT("Lifesteal")}}, Status, {});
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
