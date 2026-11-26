#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Board/Board.h"
#include "Grid/HexGridDataAsset.h"
#include "Commands/MovementCMD.h"
#include "Unit/Unit.h"

namespace MovementCMDTests
{
    void AddCell(UHexGridDataAsset& Asset, const FHexCoord& Cell, bool bStandable = true)
    {
        FHexCellData Definition;
        Definition.Coordinate = Cell;
        Definition.bStandable = bStandable;
        Asset.GridData.Add(FVector2D(Cell.Q, Cell.R), Definition);
    }

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementCMDMoveToTest, "WarChess.MovementCMD.MoveTo",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMovementCMDMoveToTest::RunTest(const FString& Parameters)
{
    const FHexCoord A(0, 0), B(1, 0), C(5, 0);
    UHexGridDataAsset* Asset = NewObject<UHexGridDataAsset>();
    MovementCMDTests::AddCell(*Asset, A);
    MovementCMDTests::AddCell(*Asset, B);
    MovementCMDTests::AddCell(*Asset, C, false);
    UBoard* Board = NewObject<UBoard>();
    TestTrue(TEXT("Initialize"), Board->Initialize(Asset));
    TestTrue(TEXT("Place unit zero"), Board->PlaceUnit(0, A));
    FUnit Unit;
    Unit.UnitID = 0;
    Unit.FacingDirection = EHexDirection::Left;
    Unit.Attributes.GetMovement().SetMaximumBaseValue(5.0, EResourceMaximumChangePolicy::KeepCurrent);
    Unit.Attributes.GetMovement().Refill();
    TestTrue(TEXT("First path step"), FMovementCMD::MoveTo(*Board, Unit, B));
    TestTrue(TEXT("First step immediately updates facing"), Unit.FacingDirection == EHexDirection::Right);
    TestEqual(TEXT("First source freed"), Board->GetOccupant(A), INDEX_NONE);
    TestEqual(TEXT("First destination occupied"), Board->GetOccupant(B), 0);
    TestTrue(TEXT("Same command accepts non-adjacent target; caller decides terrain legality"),
        FMovementCMD::MoveTo(*Board, Unit, C));
    TestTrue(TEXT("Non-adjacent move also updates facing"), Unit.FacingDirection == EHexDirection::Right);
    TestEqual(TEXT("Second source freed"), Board->GetOccupant(B), INDEX_NONE);
    TestEqual(TEXT("Second destination occupied"), Board->GetOccupant(C), 0);
    FHexCoord Current;
    TestTrue(TEXT("Position agrees with occupancy"), Board->GetUnitCell(0, Current) && Current == C);
    TestTrue(TEXT("Return to original cell"), FMovementCMD::MoveTo(*Board, Unit, A));
    TestTrue(TEXT("Return reverses facing"), Unit.FacingDirection == EHexDirection::Left);
    TestEqual(TEXT("Move command does not consume resource"), Unit.GetMovePoint(), 5);
    TestEqual(TEXT("Final occupancy"), Board->GetOccupant(A), 0);
    TestEqual(TEXT("Previous cell freed"), Board->GetOccupant(C), INDEX_NONE);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementCMDFailureTest, "WarChess.MovementCMD.FailedMoves",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMovementCMDFailureTest::RunTest(const FString& Parameters)
{
    const FHexCoord A(0, 0), B(1, 0), C(2, 0), Missing(99, 99);
    UHexGridDataAsset* Asset = NewObject<UHexGridDataAsset>();
    for (const FHexCoord& Cell : {A, B, C})
    {
        MovementCMDTests::AddCell(*Asset, Cell);
    }
    UBoard* Board = NewObject<UBoard>();
    TestTrue(TEXT("Initialize"), Board->Initialize(Asset));
    TestTrue(TEXT("Place mover"), Board->PlaceUnit(0, A));
    TestTrue(TEXT("Place blocker"), Board->PlaceUnit(1, B));
    FUnit Unit;
    Unit.UnitID = 0;
    Unit.FacingDirection = EHexDirection::BottomLeft;
    TestFalse(TEXT("Same-cell move fails"), FMovementCMD::MoveTo(*Board, Unit, A));
    TestTrue(TEXT("Same-cell failure preserves facing"), Unit.FacingDirection == EHexDirection::BottomLeft);
    TestFalse(TEXT("Occupied target fails"), FMovementCMD::MoveTo(*Board, Unit, B));
    TestTrue(TEXT("Occupied target failure preserves facing"), Unit.FacingDirection == EHexDirection::BottomLeft);
    TestFalse(TEXT("Missing target fails"), FMovementCMD::MoveTo(*Board, Unit, Missing));
    TestTrue(TEXT("Missing target failure preserves facing"), Unit.FacingDirection == EHexDirection::BottomLeft);
    FUnit Absent;
    Absent.UnitID = 2;
    Absent.FacingDirection = EHexDirection::TopLeft;
    TestFalse(TEXT("Absent unit fails"), FMovementCMD::MoveTo(*Board, Absent, C));
    TestTrue(TEXT("Absent unit failure preserves facing"), Absent.FacingDirection == EHexDirection::TopLeft);
    Absent.UnitID = -2;
    TestFalse(TEXT("Negative ID fails"), FMovementCMD::MoveTo(*Board, Absent, C));
    Absent.UnitID = INDEX_NONE;
    TestFalse(TEXT("Unset ID fails"), FMovementCMD::MoveTo(*Board, Absent, C));
    TestTrue(TEXT("Invalid ID failures preserve facing"), Absent.FacingDirection == EHexDirection::TopLeft);
    TestEqual(TEXT("Mover remains at source"), Board->GetOccupant(A), 0);
    TestEqual(TEXT("Blocker is unchanged"), Board->GetOccupant(B), 1);
    TestEqual(TEXT("Free target is unchanged"), Board->GetOccupant(C), INDEX_NONE);
    FHexCoord Current;
    TestTrue(TEXT("Mover still has one authoritative position"),
        Board->GetUnitCell(0, Current) && Current == A);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementCMDFacingTest, "WarChess.MovementCMD.Facing",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMovementCMDFacingTest::RunTest(const FString& Parameters)
{
    const FHexCoord Origin(0, 0);
    // 独立列出旧项目约定的六方向与坐标，避免由被测算法生成期望值。
    const FHexCoord Neighbors[] = {{1, 0}, {1, -1}, {0, -1}, {-1, 0}, {-1, 1}, {0, 1}};
    const EHexDirection Expected[] = {EHexDirection::Right, EHexDirection::TopRight, EHexDirection::TopLeft,
        EHexDirection::Left, EHexDirection::BottomLeft, EHexDirection::BottomRight};
    const EHexDirection Opposite[] = {EHexDirection::Left, EHexDirection::BottomLeft, EHexDirection::BottomRight,
        EHexDirection::Right, EHexDirection::TopRight, EHexDirection::TopLeft};
    UHexGridDataAsset* Asset = NewObject<UHexGridDataAsset>();
    MovementCMDTests::AddCell(*Asset, Origin);
    for (const FHexCoord& Cell : Neighbors) MovementCMDTests::AddCell(*Asset, Cell);
    UBoard* Board = NewObject<UBoard>();
    TestTrue(TEXT("Initialize facing board"), Board->Initialize(Asset));
    FUnit Unit;
    Unit.UnitID = 7;
    TestTrue(TEXT("Default matches old project"), Unit.FacingDirection == EHexDirection::Right);
    TestTrue(TEXT("Place facing unit"), Board->PlaceUnit(Unit.UnitID, Origin));
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Neighbors); ++Index)
    {
        TestTrue(TEXT("Move outward"), FMovementCMD::MoveTo(*Board, Unit, Neighbors[Index]));
        TestTrue(TEXT("Each axial direction matches enum"), Unit.FacingDirection == Expected[Index]);
        TestTrue(TEXT("Move back"), FMovementCMD::MoveTo(*Board, Unit, Origin));
        TestTrue(TEXT("Return updates opposite facing"), Unit.FacingDirection == Opposite[Index]);
    }
    TestTrue(TEXT("Path first segment"), FMovementCMD::MoveTo(*Board, Unit, Neighbors[0]));
    TestTrue(TEXT("Path second segment turns"), FMovementCMD::MoveTo(*Board, Unit, Neighbors[1]));
    TestTrue(TEXT("Facing follows latest segment, not overall path"), Unit.FacingDirection == EHexDirection::TopLeft);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHexFacingDirectionTest, "WarChess.HexGrid.FacingDirection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHexFacingDirectionTest::RunTest(const FString& Parameters)
{
    const FHexCoord Origin;
    // 六条平分线沿用旧项目的取向，包括方向编号 5/0 的交界。
    const FHexCoord Boundaries[] = {{2, -1}, {1, -2}, {-1, -1}, {-2, 1}, {-1, 2}, {1, 1}};
    const EHexDirection Expected[] = {EHexDirection::TopRight, EHexDirection::TopLeft, EHexDirection::Left,
        EHexDirection::BottomLeft, EHexDirection::BottomRight, EHexDirection::Right};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Boundaries); ++Index)
    {
        TestTrue(TEXT("Non-adjacent boundary matches legacy convention"),
            UHexMathLibrary::GetFacingDirection(Origin, Boundaries[Index]) == Expected[Index]);
    }
    TestTrue(TEXT("Same-cell helper uses legacy fallback"),
        UHexMathLibrary::GetFacingDirection(Origin, Origin) == EHexDirection::Right);
    TestTrue(TEXT("Arbitrary displacement uses closest direction"),
        UHexMathLibrary::GetFacingDirection(FHexCoord(-10, 5), FHexCoord(10, 3)) == EHexDirection::Right);
    TestTrue(TEXT("Extreme int32 difference does not overflow"),
        UHexMathLibrary::GetFacingDirection(FHexCoord(MIN_int32, 0), FHexCoord(MAX_int32, 0)) == EHexDirection::Right);
    TestTrue(TEXT("Extreme reverse difference does not overflow"),
        UHexMathLibrary::GetFacingDirection(FHexCoord(MAX_int32, 0), FHexCoord(MIN_int32, 0)) == EHexDirection::Left);
    TestTrue(TEXT("Extreme cube S difference also uses wide integers"),
        UHexMathLibrary::GetFacingDirection(FHexCoord(MIN_int32, MIN_int32), FHexCoord(MAX_int32, MAX_int32)) == EHexDirection::Right);
    return true;
}

#endif
