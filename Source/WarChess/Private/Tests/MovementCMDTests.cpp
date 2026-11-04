#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Board/Board.h"
#include "Grid/HexGridDataAsset.h"
#include "Movement/MovementCMD.h"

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
    TestTrue(TEXT("First path step"), FMovementCMD::MoveTo(*Board, 0, B));
    TestEqual(TEXT("First source freed"), Board->GetOccupant(A), INDEX_NONE);
    TestEqual(TEXT("First destination occupied"), Board->GetOccupant(B), 0);
    TestTrue(TEXT("Same command accepts non-adjacent target; caller decides terrain legality"),
        FMovementCMD::MoveTo(*Board, 0, C));
    TestEqual(TEXT("Second source freed"), Board->GetOccupant(B), INDEX_NONE);
    TestEqual(TEXT("Second destination occupied"), Board->GetOccupant(C), 0);
    FHexCoord Current;
    TestTrue(TEXT("Position agrees with occupancy"), Board->GetUnitCell(0, Current) && Current == C);
    TestTrue(TEXT("Return to original cell"), FMovementCMD::MoveTo(*Board, 0, A));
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
    TestFalse(TEXT("Same-cell move fails"), FMovementCMD::MoveTo(*Board, 0, A));
    TestFalse(TEXT("Occupied target fails"), FMovementCMD::MoveTo(*Board, 0, B));
    TestFalse(TEXT("Missing target fails"), FMovementCMD::MoveTo(*Board, 0, Missing));
    TestFalse(TEXT("Absent unit fails"), FMovementCMD::MoveTo(*Board, 2, C));
    TestFalse(TEXT("Negative ID fails"), FMovementCMD::MoveTo(*Board, -2, C));
    TestFalse(TEXT("Unset ID fails"), FMovementCMD::MoveTo(*Board, INDEX_NONE, C));
    TestEqual(TEXT("Mover remains at source"), Board->GetOccupant(A), 0);
    TestEqual(TEXT("Blocker is unchanged"), Board->GetOccupant(B), 1);
    TestEqual(TEXT("Free target is unchanged"), Board->GetOccupant(C), INDEX_NONE);
    FHexCoord Current;
    TestTrue(TEXT("Mover still has one authoritative position"),
        Board->GetUnitCell(0, Current) && Current == A);
    return true;
}

#endif
