#include "Grid/HexMathLibrary.h"

EHexDirection UHexMathLibrary::GetFacingDirection(const FHexCoord& From, const FHexCoord& To)
{
    // 先提升再相减，两个合法 int32 坐标之差可能超出 int32。
    const int64 DQ = static_cast<int64>(To.Q) - From.Q;
    const int64 DR = static_cast<int64>(To.R) - From.R;
    const int64 DS = -DQ - DR;
    if (DQ == 0 && DR == 0) return EHexDirection::Right;

    static constexpr int32 Directions[6][3] = {
        {1, 0, -1}, {1, -1, 0}, {0, -1, 1},
        {-1, 0, 1}, {-1, 1, 0}, {0, 1, -1}
    };
    int64 MaxDot = MIN_int64;
    int32 BestIndex = 0;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Directions); ++Index)
    {
        const int64 Dot = DQ * Directions[Index][0] + DR * Directions[Index][1] + DS * Directions[Index][2];
        if (Dot > MaxDot)
        {
            MaxDot = Dot;
            BestIndex = Index;
        }
        else if (Dot == MaxDot && Index == (BestIndex + 1) % 6)
        {
            // 沿用旧项目：相邻两方向等距时取后一个；5/0 交界取 Right。
            BestIndex = Index;
        }
    }
    return static_cast<EHexDirection>(BestIndex);
}

FVector2D UHexMathLibrary::HexToLocalSpace(const FHexCoord& Hex, float HexSize)
{
    const float SQRT3 = FMath::Sqrt(3.0f);
    float x = HexSize * SQRT3 * (Hex.Q + Hex.R / 2.0f);
    float y = HexSize * 1.5f * Hex.R;
    return FVector2D(x, y);
}

FHexCoord UHexMathLibrary::WorldToHex(const FVector2D& Point, float HexSize)
{
    if (!FMath::IsFinite(HexSize) || HexSize <= KINDA_SMALL_NUMBER)
    {
        return FHexCoord();
    }

    const float SQRT3 = FMath::Sqrt(3.0f);
    float q = (SQRT3 / 3.0f * Point.X - 1.0f / 3.0f * Point.Y) / HexSize;
    float r = (2.0f / 3.0f * Point.Y) / HexSize;

    float s = -q - r;

    int32 rx = FMath::RoundToInt(q);
    int32 ry = FMath::RoundToInt(r);
    int32 rz = FMath::RoundToInt(s);

    float xDiff = FMath::Abs(rx - q);
    float yDiff = FMath::Abs(ry - r);
    float zDiff = FMath::Abs(rz - s);

    if (xDiff > yDiff && xDiff > zDiff)
    {
        rx = -ry - rz;
    }
    else if (yDiff > zDiff)
    {
        ry = -rx - rz;
    }

    return FHexCoord(rx, ry);
}
