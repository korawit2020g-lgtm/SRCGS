#pragma once
// Check all required fields before replacing the native grade table.
namespace itemlevel {
inline bool number(LuaPlus::LuaObject v, bool integer, double maximum) {
    if(integer ? !v.IsInteger() : !v.IsNumber()) return false;
    double x=integer ? static_cast<double>(v.GetInteger()) : static_cast<double>(v.GetNumber());
    return _finite(x) && x>=0 && x<=maximum;
}
inline bool array(LuaPlus::LuaObject row,const char* name,bool integer,int required,int capacity) {
    LuaPlus::LuaObject a=row.GetByName(name);if(!a.IsTable())return false;
    bool seen[GRADE_LIMIT_MAX]={};int count=0;
    for(LuaPlus::LuaTableIterator i(a);i;i.Next()) {
       if(!i.GetKey().IsInteger())return false;const int k=i.GetKey().GetInteger();
       if(k<1 || k>capacity || seen[k-1] || !number(i.GetValue(),integer,integer?65535.0:1.0e10))return false;
       seen[k-1]=true;++count;
    }
    if(count<required)return false;
    for(int k=0;k<required;++k)if(!seen[k])return false;
    return true;
}
inline bool ValidateTier(LuaPlus::LuaObject row) {
    if(!row.IsTable())return false;
    const char* words[]={"wMaxGrade","wDamageByGrade","wDefenceByGrade","wMaxResist","wFireResistByGrade","wIceResistByGrade","wElectricResistByGrade","wPoisonResistByGrade","wSpiritResistByGrade"};
    for(unsigned i=0;i<sizeof(words)/sizeof(words[0]);++i)if(!number(row.GetByName(words[i]),true,65535))return false;
    const int maxGrade=row.GetByName("wMaxGrade").GetInteger();if(maxGrade>=GRADE_LIMIT_MAX)return false;
    if(!number(row.GetByName("fDamageRateByGrade"),false,1.0e10) || !number(row.GetByName("fDefenceRateByGrade"),false,1.0e10) || !row.GetByName("bTerminateItem").IsBoolean())return false;
    const int high=maxGrade>GRADE_HIGH?maxGrade-GRADE_HIGH:0;
    if(!array(row,"wArrUseItemCountByHighGrade",true,high,GRADE_LIMIT_MAX-GRADE_HIGH) ||
       !array(row,"fArrDamageRateByHighGrade",false,high,GRADE_LIMIT_MAX-GRADE_HIGH) ||
       !array(row,"fArrDefenceRateByHighGrade",false,high,GRADE_LIMIT_MAX-GRADE_HIGH))return false;
    const char* grades[]={"fArrSuccessRateByGrade","fArrResetRateByGrade","fArrTerminateRateByGrade","fArrItemOptionIncreaseRateByGrade","fArrItemOptionAntiResetRateByGrade"};
    for(unsigned i=0;i<sizeof(grades)/sizeof(grades[0]);++i)if(!array(row,grades[i],false,maxGrade,GRADE_LIMIT_MAX))return false;
    return true;
}
}
