#pragma once
#include <array>
#include <cstdio>
#include <string>
#include "../../RanLogicClient/Macro/AutoHuntRules.h"

namespace gsautohunt {
enum UiCommandKind { UI_IGNORE, UI_TAB, UI_ROW, UI_ANCHOR, UI_START, UI_PAUSE, UI_STOP, UI_LANGUAGE, UI_TRAY, UI_MINIMIZE };
struct UiCommand {
    UiCommandKind kind;int index;
    UiCommand(UiCommandKind value=UI_IGNORE,int row=-1):kind(value),index(row){}
};
// IDs are relative to the first tab. The native adapter supplies the actual
// hit-test, release flags and control state; unrelated controls return IGNORE.
inline UiCommand ResolveUiClick(int id,bool mouseIn,bool released,bool windowVisible,
    bool controlVisible,bool enabled){
    if(!mouseIn||!released||!windowVisible||!controlVisible||!enabled)return UiCommand();
    if(id==0)return UiCommand(UI_TAB,id);
    if(id>=20&&id<30)return UiCommand(UI_ROW,id-20);
    if(id>=60&&id<72)return UiCommand(UI_TRAY,id-60);
    switch(id){case 5:return UiCommand(UI_ANCHOR);case 6:return UiCommand(UI_START);
        case 7:return UiCommand(UI_PAUSE);case 8:return UiCommand(UI_STOP);
        case 9:return UiCommand(UI_LANGUAGE);case 10:return UiCommand(UI_MINIMIZE);default:return UiCommand();}
}
inline bool EditableUiRow(int tab,int row){
    return tab==0&&row>=0&&row<7;
}
enum { UI_PAGE_COUNT=1, UI_SLIDER_COUNT=2 };
inline Rect TrayRect(int index){return Rect(86.f+(index%4)*66.f,148.f+(index/4)*26.f,62,22);}
inline Rect CompactRowRect(int page,int row){
    if(page!=0)return Rect(0,0,0,0);
    if(row==0)return Rect(16,86,106,22);
    if(row==1)return Rect(128,86,106,22);
    if(row==2)return Rect(240,86,106,22);
    if(row==5)return Rect(16,204,88,22);
    if(row==6)return Rect(108,204,146,22);
    return Rect(0,0,0,0);
}
inline Rect CompactSliderRect(int slider){
    return slider==0?Rect(160,56,186,24):Rect(258,202,88,24);
}
inline bool SliderOnPage(int page,int slider){return page==0&&slider>=0&&slider<UI_SLIDER_COUNT;}
struct UiSliderRange { int low,high,value; };
inline UiSliderRange SliderRange(const Config& config,int slider){
    if(slider==0)return {10,500,config.radius};
    if(slider==1)return {5,95,config.threshold[3]};
    return {0,0,0};
}
inline int SliderValue(double percent,int low,int high){
    if(high<=low||!std::isfinite(percent))return low;
    percent=(std::max)(0.0,(std::min)(1.0,percent));
    return Clamp(low+static_cast<int>(std::floor(percent*(high-low)+0.5)),low,high);
}
inline bool ApplySlider(Config& config,int slider,int value,bool owned){
    if(owned||slider<0||slider>=UI_SLIDER_COUNT)return false;
    const auto range=SliderRange(config,slider);value=Clamp(value,range.low,range.high);
    if(value==range.value)return false;
    if(slider==0)config.radius=value;
    else config.threshold[3]=value;
    config.Sanitize();return true;
}
struct UiSliderGesture {
    bool dragging=false;
    // Drag starts only on a fresh down INSIDE this slider, never on an
    // unrelated broadcast release or a held button entering from elsewhere.
    bool Update(bool inside,bool down,bool held,bool released,bool visible,bool enabled){
        if(!visible||!enabled){dragging=false;return false;}
        if(down&&inside)dragging=true;
        if(released){const bool apply=dragging;dragging=false;return apply;}
        if(dragging&&!down&&!held){dragging=false;return false;}
        return dragging;
    }
};
struct UiButtonGesture {
    bool pressed=false;
    bool Update(bool inside,bool down,bool held,bool released,bool visible,bool enabled){
        if(!visible||!enabled){pressed=false;return false;}
        if(down)pressed=inside;
        if(released){const bool clicked=pressed&&inside;pressed=false;return clicked;}
        if(!down&&!held)pressed=false;
        return false;
    }
};
typedef std::array<std::string,4> UiSummary;
inline UiSummary MakeUiSummary(const std::string& status,bool anchor,double x,double z,int radius,
    unsigned kills,unsigned casts,unsigned consumed,unsigned uses,unsigned buffs){
    UiSummary lines;char text[192];lines[0]=status;
    std::snprintf(text,sizeof(text),"Home: %s (%.0f, %.0f) | radius %d",anchor?"SET":"NOT SET",x,z,radius);lines[1]=text;
    std::snprintf(text,sizeof(text),"Kills observed %u | casts %u | items consumed %u",kills,casts,consumed);lines[2]=text;
    std::snprintf(text,sizeof(text),"Use requests %u | buff casts %u",uses,buffs);lines[3]=text;
    return lines;
}
template<class TextBox,class Color> inline void WriteUiSummary(TextBox& box,const UiSummary& lines,Color color){
    // Native SetText/AddText strip CRLF within one string. Add each logical
    // line separately so status, home and counters cannot concatenate.
    box.ClearText();for(const auto& line:lines)box.AddText(line.c_str(),color);
}
}
