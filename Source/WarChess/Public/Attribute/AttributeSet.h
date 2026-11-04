#pragma once

#include "Attribute/ResourceAttribute.h"

/** 每单位独立持有的属性集合基类；派生构造函数注册，运行期只查询和修改值。 */
class WARCHESS_API FAttributeSet
{
public:
    virtual ~FAttributeSet() = default;

    FNumericAttribute* FindNumericAttribute(FName Id) { return NumericAttributes.Find(Id); }
    const FNumericAttribute* FindNumericAttribute(FName Id) const { return NumericAttributes.Find(Id); }
    FResourceAttribute* FindResourceAttribute(FName Id) { return ResourceAttributes.Find(Id); }
    const FResourceAttribute* FindResourceAttribute(FName Id) const { return ResourceAttributes.Find(Id); }
    bool HasAttribute(FName Id) const;
    int32 GetAttributeCount() const { return NumericAttributes.Num() + ResourceAttributes.Num(); }

protected:
    // 同一 ID 在两类中不能重复；失败不覆盖原属性。仅在派生构造函数中调用。
    bool RegisterNumericAttribute(FName Id, const FNumericAttribute& Attribute);
    bool RegisterResourceAttribute(FName Id, const FResourceAttribute& Attribute);

private:
    // 值语义，不保存指向派生成员的指针；复制/移动集合不会引用原单位的数据。
    TMap<FName, FNumericAttribute> NumericAttributes;
    TMap<FName, FResourceAttribute> ResourceAttributes;
};
