#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Attribute/WarChessAttributeSet.h"
#include "Commands/AttributeCMD.h"
#include "Unit/Unit.h"
#include <limits>

namespace AttributeCMDTests
{
using namespace WarChessAttributeIds;
using EType = EAttributeModifierType;

FUnit MakeUnit(int32 UnitID, double BaseAttack = 32.0)
{
    FWarChessAttributeConfig Config;
    Config.Attack = BaseAttack;
    Config.Defense = 16.0;
    Config.CritChance = 0.125;
    Config.BlockChance = 0.25;
    Config.DodgeChance = 0.375;
    Config.HitChance = 0.5;
    Config.CounterChance = 0.0625;
    Config.Health = 63.0;
    Config.MaxHealth = 100.0;
    Config.Movement = 3.75;
    Config.MaxMovement = 7.0;

    FUnit Unit;
    Unit.UnitID = UnitID;
    Unit.FacingDirection = EHexDirection::BottomLeft;
    Unit.Attributes = FWarChessAttributeSet(Config);
    return Unit;
}

// Only the listed effective values may differ from the snapshot.
void CheckState(FAutomationTestBase& Test, const FString& Step, const FUnit& Unit,
    const FUnit& Before, const TMap<FName, double>& ExpectedValues = {})
{
    const auto CheckNumber = [&](const FString& Field, double Actual, double Expected)
    {
        // The fixtures and expected results are exactly representable binary fractions.
        Test.TestTrue(FString::Printf(TEXT("%s %s: expected %.17g, got %.17g"),
            *Step, *Field, Expected, Actual), FMath::IsNearlyEqual(Actual, Expected, 0.0));
    };

    Test.TestEqual(Step + TEXT(" attribute count"), Unit.Attributes.GetAttributeCount(),
        Before.Attributes.GetAttributeCount());
    for (const FName Id : {Attack, Defense, CritChance, BlockChance, DodgeChance, HitChance, CounterChance})
    {
        const FNumericAttribute* Actual = Unit.Attributes.FindNumericAttribute(Id);
        if (Test.TestNotNull(Step + TEXT(" has ") + Id.ToString(), Actual))
        {
            const FNumericAttribute& Original = *Before.Attributes.FindNumericAttribute(Id);
            const double* Expected = ExpectedValues.Find(Id);
            CheckNumber(Id.ToString() + TEXT(" value"), Actual->GetValue(),
                Expected ? *Expected : Original.GetValue());
            CheckNumber(Id.ToString() + TEXT(" base"), Actual->GetBaseValue(), Original.GetBaseValue());
        }
    }
    for (const FName Id : {Health, Movement})
    {
        const FResourceAttribute* Actual = Unit.Attributes.FindResourceAttribute(Id);
        if (Test.TestNotNull(Step + TEXT(" has ") + Id.ToString(), Actual))
        {
            const FResourceAttribute& Original = *Before.Attributes.FindResourceAttribute(Id);
            CheckNumber(Id.ToString() + TEXT(" current"), Actual->GetCurrentValue(), Original.GetCurrentValue());
            CheckNumber(Id.ToString() + TEXT(" maximum"), Actual->GetMaximumValue(), Original.GetMaximumValue());
            CheckNumber(Id.ToString() + TEXT(" maximum base"), Actual->GetMaximum().GetBaseValue(),
                Original.GetMaximum().GetBaseValue());
            if (Id == Movement)
            {
                Test.TestEqual(Step + TEXT(" move points"), Unit.GetMovePoint(), Before.GetMovePoint());
            }
        }
    }
    Test.TestTrue(Step + TEXT(" facing"), Unit.FacingDirection == Before.FacingDirection);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAttributeCMDModifyNumericAttributesTest, "WarChess.AttributeCMD.ModifyNumericAttributes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAttributeCMDModifyNumericAttributesTest::RunTest(const FString& Parameters)
{
    using namespace AttributeCMDTests;
    FUnit Unit = MakeUnit(0);
    const FUnit Before = Unit;
    for (const FName Id : {Attack, Defense, CritChance, BlockChance, DodgeChance, HitChance, CounterChance})
    {
        const double Base = Before.Attributes.FindNumericAttribute(Id)->GetBaseValue();
        const auto Add = [&](const TCHAR* Label, EType Type, double Amount, double Expected)
        {
            const FString Step = Id.ToString() + TEXT(" add ") + Label;
            const FGuid Handle = FAttributeCMD::AddModifier(Unit, Id, Type, Amount);
            TestTrue(Step + TEXT(" returns a valid handle"), Handle.IsValid());
            CheckState(*this, Step, Unit, Before, {{Id, Expected}});
            return Handle;
        };
        const auto Remove = [&](const TCHAR* Label, const FGuid& Handle, double Expected)
        {
            const FString Step = Id.ToString() + TEXT(" remove ") + Label;
            TestTrue(Step, FAttributeCMD::RemoveModifier(Unit, Id, Handle));
            CheckState(*this, Step, Unit, Before, {{Id, Expected}});
        };

        const FGuid Slow = Add(TEXT("-25%"), EType::Percent, -0.25, Base * 0.75);
        const FGuid Flat = Add(TEXT("flat bonus"), EType::Flat, Base / 4.0, Base * 1.25 * 0.75);
        const FGuid Boost = Add(TEXT("+50%"), EType::Percent, 0.5, Base * 1.25 * 1.25);
        Remove(TEXT("first percentage"), Slow, Base * 1.25 * 1.5);
        Remove(TEXT("last percentage"), Boost, Base * 1.25);
        Remove(TEXT("flat bonus"), Flat, Base);

        const FGuid ZeroFlat = Add(TEXT("zero flat"), EType::Flat, 0.0, Base);
        const FGuid ZeroPercent = Add(TEXT("zero percent"), EType::Percent, 0.0, Base);
        TestTrue(TEXT("Zero modifiers have independent handles"), ZeroFlat != ZeroPercent);
        Remove(TEXT("zero percent"), ZeroPercent, Base);
        Remove(TEXT("zero flat"), ZeroFlat, Base);

        const FGuid Below = Add(TEXT("below minimum"), EType::Flat, -2.0 * Base, 0.0);
        Remove(TEXT("below minimum"), Below, Base);
        if (Id != Attack && Id != Defense)
        {
            const FGuid Above = Add(TEXT("above probability cap"), EType::Flat, 1.0, 1.0);
            Remove(TEXT("above probability cap"), Above, Base);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAttributeCMDRejectResourceAndInvalidIdsTest, "WarChess.AttributeCMD.RejectResourceAndInvalidIds",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAttributeCMDRejectResourceAndInvalidIdsTest::RunTest(const FString& Parameters)
{
    using namespace AttributeCMDTests;
    FUnit Unit = MakeUnit(1);
    const FGuid AttackHandle = FAttributeCMD::AddModifier(Unit, Attack, EType::Flat, 4.0);
    TestTrue(TEXT("Seed a removable attack modifier"), AttackHandle.IsValid());
    const auto Policy = EResourceMaximumChangePolicy::KeepCurrent;
    const FGuid HealthHandle = Unit.Attributes.GetHealth().AddMaximumModifier(EType::Flat, 20.0, Policy);
    const FGuid MovementHandle = Unit.Attributes.GetMovement().AddMaximumModifier(EType::Flat, 2.0, Policy);
    TestTrue(TEXT("Both resource maxima have live handles"), HealthHandle.IsValid() && MovementHandle.IsValid());
    const FUnit Before = Unit;

    const auto Reject = [&](FName Id, const FGuid& Handle)
    {
        const FString Step = Id.ToString();
        TestFalse(Step + TEXT(" rejects add"), FAttributeCMD::AddModifier(Unit, Id, EType::Flat, 3.0).IsValid());
        CheckState(*this, Step + TEXT(" after rejected add"), Unit, Before);
        TestFalse(Step + TEXT(" rejects remove"), FAttributeCMD::RemoveModifier(Unit, Id, Handle));
        CheckState(*this, Step + TEXT(" after rejected remove"), Unit, Before);
    };
    Reject(Health, HealthHandle);
    Reject(Movement, MovementHandle);
    Reject(NAME_None, AttackHandle);
    Reject(TEXT("Attribute.Mana"), AttackHandle);
    Reject(TEXT("Unknown"), AttackHandle);

    TestTrue(TEXT("Health maximum modifier survived"), Unit.Attributes.GetHealth().RemoveMaximumModifier(HealthHandle, Policy));
    TestTrue(TEXT("Movement maximum modifier survived"), Unit.Attributes.GetMovement().RemoveMaximumModifier(MovementHandle, Policy));
    TestTrue(TEXT("Attack modifier survived"), FAttributeCMD::RemoveModifier(Unit, Attack, AttackHandle));
    CheckState(*this, TEXT("After removing original modifiers"), Unit, MakeUnit(1));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAttributeCMDHandleIsolationAndInvariantsTest, "WarChess.AttributeCMD.HandleIsolationAndInvariants",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAttributeCMDHandleIsolationAndInvariantsTest::RunTest(const FString& Parameters)
{
    using namespace AttributeCMDTests;
    FUnit A = MakeUnit(10);
    const FUnit Before = A;
    const FGuid First = FAttributeCMD::AddModifier(A, Attack, EType::Flat, 8.0);
    const FGuid Second = FAttributeCMD::AddModifier(A, Attack, EType::Flat, 4.0);
    const FGuid Armor = FAttributeCMD::AddModifier(A, Defense, EType::Percent, -0.25);
    TestTrue(TEXT("Seed attack and defense handles"), First.IsValid() && Second.IsValid() && Armor.IsValid());
    const TMap<FName, double> Active = {{Attack, 44.0}, {Defense, 12.0}};
    CheckState(*this, TEXT("Modifiers active on A"), A, Before, Active);

    for (const FGuid& Handle : {FGuid(), FGuid::NewGuid()})
    {
        TestFalse(TEXT("Reject missing attack handle"), FAttributeCMD::RemoveModifier(A, Attack, Handle));
        CheckState(*this, TEXT("After missing handle"), A, Before, Active);
    }
    TestFalse(TEXT("Defense rejects attack handle"), FAttributeCMD::RemoveModifier(A, Defense, First));
    CheckState(*this, TEXT("After cross-attribute removal"), A, Before, Active);

    FUnit B = MakeUnit(11);
    const FGuid OwnB = FAttributeCMD::AddModifier(B, Attack, EType::Flat, 2.0);
    TestTrue(TEXT("B owns an attack handle"), OwnB.IsValid());
    TestFalse(TEXT("B rejects A's handle"), FAttributeCMD::RemoveModifier(B, Attack, First));
    CheckState(*this, TEXT("Independent B"), B, Before, {{Attack, 34.0}});
    CheckState(*this, TEXT("A after removal on B"), A, Before, Active);

    // Independent unit copied from initial state rejects A's handle.
    FUnit FromTemplate = Before;
    FromTemplate.UnitID = 12;
    TestFalse(TEXT("Independent copy rejects A's handle"), FAttributeCMD::RemoveModifier(FromTemplate, Attack, First));
    CheckState(*this, TEXT("Independent copy unchanged"), FromTemplate, Before);
    CheckState(*this, TEXT("A unchanged after independent copy"), A, Before, Active);

    // Value-semantics snapshot with live modifiers stays isolated from A.
    FUnit Snapshot = A;
    const FGuid OwnSnapshot = FAttributeCMD::AddModifier(Snapshot, Attack, EType::Flat, -2.0);
    TestTrue(TEXT("Snapshot owns a new attack handle"), OwnSnapshot.IsValid());
    CheckState(*this, TEXT("Snapshot after own modifier"), Snapshot, Before, {{Attack, 42.0}, {Defense, 12.0}});
    CheckState(*this, TEXT("Source after snapshot modifier"), A, Before, Active);

    TestTrue(TEXT("First removal succeeds"), FAttributeCMD::RemoveModifier(A, Attack, First));
    CheckState(*this, TEXT("Second attack modifier remains"), A, Before, {{Attack, 36.0}, {Defense, 12.0}});
    TestFalse(TEXT("Repeated removal fails"), FAttributeCMD::RemoveModifier(A, Attack, First));
    CheckState(*this, TEXT("After repeated removal"), A, Before, {{Attack, 36.0}, {Defense, 12.0}});
    TestTrue(TEXT("Second attack modifier removable"), FAttributeCMD::RemoveModifier(A, Attack, Second));
    TestTrue(TEXT("Defense modifier removable"), FAttributeCMD::RemoveModifier(A, Defense, Armor));
    CheckState(*this, TEXT("A restored"), A, Before);
    TestTrue(TEXT("Snapshot can remove its own modifier"), FAttributeCMD::RemoveModifier(Snapshot, Attack, OwnSnapshot));
    CheckState(*this, TEXT("Snapshot kept inherited values"), Snapshot, Before, Active);
    TestTrue(TEXT("Snapshot can remove inherited handle independently"), FAttributeCMD::RemoveModifier(Snapshot, Attack, First));
    CheckState(*this, TEXT("Snapshot after removing inherited handle"), Snapshot, Before, {{Attack, 36.0}, {Defense, 12.0}});
    CheckState(*this, TEXT("A unaffected by snapshot removal"), A, Before);
    TestTrue(TEXT("B can remove its own modifier"), FAttributeCMD::RemoveModifier(B, Attack, OwnB));
    CheckState(*this, TEXT("B restored"), B, Before);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAttributeCMDInvalidInputsAndUnitValidationTest, "WarChess.AttributeCMD.InvalidInputsAndUnitValidation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAttributeCMDInvalidInputsAndUnitValidationTest::RunTest(const FString& Parameters)
{
    using namespace AttributeCMDTests;
    FUnit Unit = MakeUnit(20);
    const FUnit Before = Unit;
    const FGuid Existing = FAttributeCMD::AddModifier(Unit, Attack, EType::Flat, 8.0);
    TestTrue(TEXT("Seed existing modifier"), Existing.IsValid());
    const TMap<FName, double> Active = {{Attack, 40.0}};
    CheckState(*this, TEXT("Before invalid inputs"), Unit, Before, Active);
    const int32 InvalidUnitIDs[] = {INDEX_NONE, -5};
    for (const int32 InvalidID : InvalidUnitIDs)
    {
        Unit.UnitID = InvalidID;
        const FString Step = FString::Printf(TEXT("UnitID %d"), InvalidID);
        TestFalse(Step + TEXT(" rejects add"), FAttributeCMD::AddModifier(Unit, Attack, EType::Flat, 4.0).IsValid());
        CheckState(*this, Step + TEXT(" after add"), Unit, Before, Active);
        TestFalse(Step + TEXT(" rejects live handle"), FAttributeCMD::RemoveModifier(Unit, Attack, Existing));
        CheckState(*this, Step + TEXT(" after remove"), Unit, Before, Active);
    }
    Unit.UnitID = Before.UnitID;

    const double Infinity = std::numeric_limits<double>::infinity();
    for (const EType Type : {EType::Flat, EType::Percent})
    {
        for (const double Amount : {std::numeric_limits<double>::quiet_NaN(), Infinity, -Infinity})
        {
            const FString Step = FString::Printf(TEXT("Type %d, amount %g"), static_cast<int32>(Type), Amount);
            TestFalse(Step, FAttributeCMD::AddModifier(Unit, Attack, Type, Amount).IsValid());
            CheckState(*this, Step, Unit, Before, Active);
        }
    }
    TestFalse(TEXT("Reject unknown type"),
        FAttributeCMD::AddModifier(Unit, Attack, static_cast<EType>(99), 1.0).IsValid());
    CheckState(*this, TEXT("After unknown type"), Unit, Before, Active);
    TestTrue(TEXT("Original modifier remains removable"), FAttributeCMD::RemoveModifier(Unit, Attack, Existing));
    CheckState(*this, TEXT("After removing original modifier"), Unit, Before);

    const double Max = std::numeric_limits<double>::max();
    FUnit Large = MakeUnit(21, Max);
    const FUnit LargeBefore = Large;
    TestFalse(TEXT("Doubling max overflows"), FAttributeCMD::AddModifier(Large, Attack, EType::Percent, 1.0).IsValid());
    CheckState(*this, TEXT("Rejected overflowing add"), Large, LargeBefore);

    // Half of max is exact. (max / 2) * 1.5 is finite, but max * 1.5 overflows.
    const double Half = Max / 2.0;
    const FGuid Offset = FAttributeCMD::AddModifier(Large, Attack, EType::Flat, -Half);
    TestTrue(TEXT("Offset accepted after failed add"), Offset.IsValid());
    CheckState(*this, TEXT("Offset active"), Large, LargeBefore, {{Attack, Half}});
    const FGuid Multiplier = FAttributeCMD::AddModifier(Large, Attack, EType::Percent, 0.5);
    TestTrue(TEXT("Multiplier accepted while offset active"), Multiplier.IsValid());
    CheckState(*this, TEXT("Both modifiers active"), Large, LargeBefore, {{Attack, Half * 1.5}});
    TestFalse(TEXT("Removing offset would overflow"), FAttributeCMD::RemoveModifier(Large, Attack, Offset));
    CheckState(*this, TEXT("Rejected overflowing removal"), Large, LargeBefore, {{Attack, Half * 1.5}});
    TestTrue(TEXT("Multiplier survived failed removal"), FAttributeCMD::RemoveModifier(Large, Attack, Multiplier));
    CheckState(*this, TEXT("Offset still active"), Large, LargeBefore, {{Attack, Half}});
    TestTrue(TEXT("Offset handle can now be removed"), FAttributeCMD::RemoveModifier(Large, Attack, Offset));
    CheckState(*this, TEXT("Max base restored"), Large, LargeBefore);
    return true;
}

#endif
