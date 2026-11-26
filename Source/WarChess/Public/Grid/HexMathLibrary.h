#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Grid/HexCoord.h"
#include "HexMathLibrary.generated.h"

// 与 HexagonalGridGame 的六方向命名及编号一致，基于棋盘局部坐标。
UENUM(BlueprintType)
enum class EHexDirection : uint8
{
    Right,       // ( 1,  0)
    TopRight,    // ( 1, -1)
    TopLeft,     // ( 0, -1)
    Left,        // (-1,  0)
    BottomLeft,  // (-1,  1)
    BottomRight  // ( 0,  1)
};

// Pointy-top axial coordinate conversions used by grid generation.
UCLASS()
class WARCHESS_API UHexMathLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    // 非相邻坐标取最接近的六方向，平分边界沿用旧项目取向；相同坐标返回 Right。
    // 只计算逻辑方向，不依赖世界位置、模型偏移或棋盘旋转。
    UFUNCTION(BlueprintPure, Category = "Hex|Math")
    static EHexDirection GetFacingDirection(const FHexCoord& From, const FHexCoord& To);

    UFUNCTION(BlueprintPure, Category = "Hex|Math")
    static FVector2D HexToLocalSpace(const FHexCoord& Hex, float HexSize);

    // Point is in the grid's unscaled local XY space.
    UFUNCTION(BlueprintPure, Category = "Hex|Math")
    static FHexCoord WorldToHex(const FVector2D& Point, float HexSize);
};
