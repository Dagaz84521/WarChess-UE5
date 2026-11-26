#include "Commands/AttributeCMD.h"

#include "Unit/Unit.h"

namespace
{
FNumericAttribute* FindTargetAttribute(FUnit& Unit, FName AttributeId)
{
    if (Unit.UnitID < 0)
    {
        return nullptr;
    }
    return Unit.Attributes.FindNumericAttribute(AttributeId);
}
}

FGuid FAttributeCMD::AddModifier(
    FUnit& Unit,
    FName AttributeId,
    EAttributeModifierType Type,
    double Amount
)
{
    FNumericAttribute* Attribute = FindTargetAttribute(Unit, AttributeId);
    return Attribute ? Attribute->AddModifier(Type, Amount) : FGuid();
}

bool FAttributeCMD::RemoveModifier(
    FUnit& Unit,
    FName AttributeId,
    const FGuid& Handle
)
{
    if (!Handle.IsValid())
    {
        return false;
    }
    FNumericAttribute* Attribute = FindTargetAttribute(Unit, AttributeId);
    return Attribute ? Attribute->RemoveModifier(Handle) : false;
}
