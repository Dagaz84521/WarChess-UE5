#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Attribute/WarChessAttributeSet.h"
#include "Unit/Unit.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNumericAttributeTest, "WarChess.Attributes.Numeric",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNumericAttributeTest::RunTest(const FString& Parameters)
{
    FNumericAttribute Attack(100.0, 0.0);
    const FGuid Flat = Attack.AddModifier(EAttributeModifierType::Flat, 20.0);
    const FGuid Percent = Attack.AddModifier(EAttributeModifierType::Percent, 0.5);
    TestTrue(TEXT("Each modifier has a distinct valid handle"), Flat.IsValid() && Percent.IsValid() && Flat != Percent);
    TestEqual(TEXT("Flat applies before percentage"), Attack.GetValue(), 180.0);
    TestTrue(TEXT("Change base while modifiers remain"), Attack.SetBaseValue(80.0));
    TestEqual(TEXT("Recompute from new base"), Attack.GetValue(), 150.0);
    TestTrue(TEXT("Remove exact flat modifier"), Attack.RemoveModifier(Flat));
    TestEqual(TEXT("Other modifier remains"), Attack.GetValue(), 120.0);
    TestFalse(TEXT("Cannot remove same handle twice"), Attack.RemoveModifier(Flat));
    TestTrue(TEXT("Remove percentage"), Attack.RemoveModifier(Percent));
    TestEqual(TEXT("Restore new base without numeric drift"), Attack.GetValue(), 80.0);

    FNumericAttribute Chance(0.2, 0.0, 1.0);
    const FGuid Points = Chance.AddModifier(EAttributeModifierType::Flat, 0.1);
    TestTrue(TEXT("Ten percentage points gives thirty percent"), FMath::IsNearlyEqual(Chance.GetValue(), 0.3));
    Chance.RemoveModifier(Points);
    const FGuid Relative = Chance.AddModifier(EAttributeModifierType::Percent, 0.1);
    TestTrue(TEXT("Ten percent relative gives twenty two percent"), FMath::IsNearlyEqual(Chance.GetValue(), 0.22));
    Chance.RemoveModifier(Relative);
    const FGuid OverCap = Chance.AddModifier(EAttributeModifierType::Flat, 2.0);
    TestEqual(TEXT("Probability upper bound"), Chance.GetValue(), 1.0);
    Chance.RemoveModifier(OverCap);
    TestEqual(TEXT("Removing capped modifier restores original"), Chance.GetValue(), 0.2);
    Chance.SetBaseValue(-0.5);
    TestEqual(TEXT("Probability lower bound"), Chance.GetValue(), 0.0);

    const double Before = Attack.GetValue();
    TestFalse(TEXT("Reject NaN"), Attack.SetBaseValue(std::numeric_limits<double>::quiet_NaN()));
    TestFalse(TEXT("Reject infinite modifier"), Attack.AddModifier(
        EAttributeModifierType::Flat, std::numeric_limits<double>::infinity()).IsValid());
    TestFalse(TEXT("Reject invalid modifier type"), Attack.AddModifier(static_cast<EAttributeModifierType>(99), 1.0).IsValid());
    TestEqual(TEXT("Invalid writes leave state unchanged"), Attack.GetValue(), Before);
    FNumericAttribute Large(std::numeric_limits<double>::max());
    TestFalse(TEXT("Reject overflow transactionally"), Large.AddModifier(EAttributeModifierType::Percent, 1.0).IsValid());
    TestEqual(TEXT("Rejected modifier not retained"), Large.GetValue(), std::numeric_limits<double>::max());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResourceAttributeTest, "WarChess.Attributes.Resource",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FResourceAttributeTest::RunTest(const FString& Parameters)
{
    FResourceAttribute Health(100.0, 60.0);
    TestTrue(TEXT("Consume health"), Health.TryConsume(20.0));
    TestEqual(TEXT("Independent remaining health"), Health.GetCurrentValue(), 40.0);
    const FGuid Buff = Health.AddMaximumModifier(EAttributeModifierType::Flat, 50.0, EResourceMaximumChangePolicy::KeepCurrent);
    TestEqual(TEXT("Buff changes maximum"), Health.GetMaximumValue(), 150.0);
    TestEqual(TEXT("Maximum recomputation does not heal"), Health.GetCurrentValue(), 40.0);
    TestTrue(TEXT("Remove maximum buff"), Health.RemoveMaximumModifier(Buff, EResourceMaximumChangePolicy::KeepCurrent));
    TestEqual(TEXT("Damage survives modifier removal"), Health.GetCurrentValue(), 40.0);
    TestFalse(TEXT("Cannot spend more than current"), Health.TryConsume(41.0));
    TestFalse(TEXT("Negative consumption cannot heal"), Health.TryConsume(-1.0));
    TestFalse(TEXT("NaN consumption rejected"), Health.TryConsume(std::numeric_limits<double>::quiet_NaN()));
    TestFalse(TEXT("Infinite assignment rejected"), Health.SetCurrentValue(std::numeric_limits<double>::infinity()));
    TestEqual(TEXT("Failed operations preserve current"), Health.GetCurrentValue(), 40.0);
    TestEqual(TEXT("Negative restoration rejected"), Health.Restore(-10.0), 0.0);
    TestEqual(TEXT("Overheal returns actual restored amount"), Health.Restore(200.0), 60.0);
    TestEqual(TEXT("Full health"), Health.GetCurrentValue(), 100.0);
    TestEqual(TEXT("Full resource restores zero"), Health.Restore(1.0), 0.0);
    TestTrue(TEXT("Exact consumption succeeds"), Health.TryConsume(100.0));
    TestEqual(TEXT("Resource can reach zero"), Health.GetCurrentValue(), 0.0);

    FResourceAttribute Clipped(150.0, 120.0);
    Clipped.SetMaximumBaseValue(100.0, EResourceMaximumChangePolicy::KeepCurrent);
    TestEqual(TEXT("Lower maximum clips current"), Clipped.GetCurrentValue(), 100.0);
    Clipped.SetMaximumBaseValue(150.0, EResourceMaximumChangePolicy::KeepCurrent);
    TestEqual(TEXT("Raising maximum does not refund clipped amount"), Clipped.GetCurrentValue(), 100.0);
    Clipped.SetCurrentValue(-10.0);
    TestEqual(TEXT("Assignment clamps at zero"), Clipped.GetCurrentValue(), 0.0);

    FResourceAttribute Movement(5.0, 3.0);
    const FGuid MovementBuff = Movement.AddMaximumModifier(
        EAttributeModifierType::Flat, 2.0, EResourceMaximumChangePolicy::PreserveSpent);
    TestEqual(TEXT("Keep two spent when maximum increases"), Movement.GetCurrentValue(), 5.0);
    Movement.TryConsume(1.0);
    Movement.RemoveMaximumModifier(MovementBuff, EResourceMaximumChangePolicy::PreserveSpent);
    TestEqual(TEXT("Keep three spent when buff removed"), Movement.GetCurrentValue(), 2.0);
    Movement.SetMaximumBaseValue(1.0, EResourceMaximumChangePolicy::PreserveSpent);
    TestEqual(TEXT("Spent exceeding new maximum saturates at zero"), Movement.GetCurrentValue(), 0.0);
    Movement.Refill();
    TestEqual(TEXT("Explicit refresh refills resource"), Movement.GetCurrentValue(), 1.0);
    Movement.SetMaximumBaseValue(0.0, EResourceMaximumChangePolicy::KeepCurrent);
    TestEqual(TEXT("Zero maximum enforces zero current"), Movement.GetCurrentValue(), 0.0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAttributeRegistrationTest, "WarChess.Attributes.Registration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAttributeRegistrationTest::RunTest(const FString& Parameters)
{
    class FCustomSet : public FAttributeSet
    {
    public:
        using FAttributeSet::RegisterNumericAttribute;
        using FAttributeSet::RegisterResourceAttribute;
    };
    FCustomSet Set;
    const FName Id(TEXT("Attribute.Mana"));
    TestFalse(TEXT("Empty ID rejected"), Set.RegisterNumericAttribute(NAME_None, FNumericAttribute()));
    TestTrue(TEXT("Other games can register mana"), Set.RegisterResourceAttribute(Id, FResourceAttribute(50.0, 20.0)));
    TestFalse(TEXT("Duplicate resource rejected"), Set.RegisterResourceAttribute(Id, FResourceAttribute(90.0, 90.0)));
    TestFalse(TEXT("Cross type duplicate rejected"), Set.RegisterNumericAttribute(Id, FNumericAttribute(7.0)));
    TestEqual(TEXT("Duplicate does not replace data"), Set.FindResourceAttribute(Id)->GetCurrentValue(), 20.0);
    const FAttributeSet& Base = Set;
    TestTrue(TEXT("Base supports const resource lookup"), Base.FindResourceAttribute(Id) != nullptr);
    TestTrue(TEXT("Wrong type lookup returns null"), Base.FindNumericAttribute(Id) == nullptr);
    TestTrue(TEXT("Missing ID returns null"), Base.FindResourceAttribute(TEXT("Missing")) == nullptr);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarChessAttributeSetTest, "WarChess.Attributes.Unit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWarChessAttributeSetTest::RunTest(const FString& Parameters)
{
    FWarChessAttributeConfig Config;
    Config.Health = 60.0;
    Config.MaxHealth = 100.0;
    Config.Attack = 25.0;
    Config.Defense = 10.0;
    Config.CritChance = 0.2;
    Config.BlockChance = 0.3;
    Config.DodgeChance = 0.1;
    Config.HitChance = 0.9;
    Config.CounterChance = 0.4;
    Config.Movement = 5.0;
    Config.MaxMovement = 5.0;
    FUnit First;
    First.Attributes = FWarChessAttributeSet(Config);
    FUnit Second = First;
    TestEqual(TEXT("All nine rules attributes"), First.Attributes.GetAttributeCount(), 9);
    TestFalse(TEXT("Mana not registered by default"), First.Attributes.HasAttribute(TEXT("Attribute.Mana")));
    TestEqual(TEXT("Health configured independently from maximum"), First.Attributes.GetHealth().GetCurrentValue(), 60.0);
    TestEqual(TEXT("Attack configured"), First.Attributes.GetAttack().GetValue(), 25.0);
    TestEqual(TEXT("Defense configured"), First.Attributes.GetDefense().GetValue(), 10.0);
    TestEqual(TEXT("Crit configured"), First.Attributes.GetCritChance().GetValue(), 0.2);
    TestEqual(TEXT("Block configured"), First.Attributes.GetBlockChance().GetValue(), 0.3);
    TestEqual(TEXT("Dodge configured"), First.Attributes.GetDodgeChance().GetValue(), 0.1);
    TestEqual(TEXT("Hit configured"), First.Attributes.GetHitChance().GetValue(), 0.9);
    TestEqual(TEXT("Counter configured"), First.Attributes.GetCounterChance().GetValue(), 0.4);
    First.Attributes.GetHealth().TryConsume(20.0);
    First.Attributes.GetAttack().AddModifier(EAttributeModifierType::Flat, 10.0);
    First.Attributes.GetMovement().TryConsume(2.0);
    TestEqual(TEXT("Copied unit health isolated"), Second.Attributes.GetHealth().GetCurrentValue(), 60.0);
    TestEqual(TEXT("Copied unit modifiers isolated"), Second.Attributes.GetAttack().GetValue(), 25.0);
    TestEqual(TEXT("Move adapter reads resource"), First.GetMovePoint(), 3);
    TestEqual(TEXT("Movement consumption does not reduce movement power"), First.Attributes.GetMovement().GetMaximumValue(), 5.0);
    TestEqual(TEXT("Copied unit movement isolated"), Second.GetMovePoint(), 5);
    First.Attributes.GetMovement().Refill();
    TestEqual(TEXT("New action can explicitly refill"), First.GetMovePoint(), 5);
    First.Attributes.GetMovement().SetCurrentValue(3.75);
    TestEqual(TEXT("Integer search adapter rounds down"), First.GetMovePoint(), 3);

    FWarChessAttributeSet Third;
    Third = Second.Attributes;
    Second.Attributes.GetHealth().TryConsume(10.0);
    TestEqual(TEXT("Assignment also owns independent values"), Third.GetHealth().GetCurrentValue(), 60.0);
    return true;
}

#endif
