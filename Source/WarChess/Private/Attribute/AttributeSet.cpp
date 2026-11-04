#include "Attribute/AttributeSet.h"

bool FAttributeSet::HasAttribute(FName Id) const
{
    return NumericAttributes.Contains(Id) || ResourceAttributes.Contains(Id);
}

bool FAttributeSet::RegisterNumericAttribute(FName Id, const FNumericAttribute& Attribute)
{
    if (Id.IsNone() || HasAttribute(Id)) return false;
    NumericAttributes.Add(Id, Attribute);
    return true;
}

bool FAttributeSet::RegisterResourceAttribute(FName Id, const FResourceAttribute& Attribute)
{
    if (Id.IsNone() || HasAttribute(Id)) return false;
    ResourceAttributes.Add(Id, Attribute);
    return true;
}
