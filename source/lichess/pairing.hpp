#pragma once
#include "transport.hpp"
namespace lichess {
struct Control {int min,inc;const char* label;};
inline constexpr Control controls[]={{10,0,"Rapid 10+0"},{10,5,"Rapid 10+5"},{15,10,"Rapid 15+10"},
    {30,0,"Classical 30+0"},{5,3,"Blitz 5+3"},{3,2,"Blitz 3+2"},{30,20,"Classical 30+20"}};
inline constexpr int custom=7;
inline bool validTime(int minutes,int increment,bool direct){
    return minutes>=1&&minutes<=180&&increment>=0&&increment<=(direct?60:180)
        &&minutes*60+40*increment>=(direct?180:480);
}
inline int decimal(const string& s){
    if(s.empty()||s.size()>4||s.find_first_not_of("0123456789")!=string::npos)return -1;
    return atoi(s.c_str());
}
inline bool validRange(const string& range){
    if(range.empty())return true;
    auto i=range.find('-');if(i==string::npos)return false;
    int a=decimal(range.substr(0,i)),b=decimal(range.substr(i+1));
    return a>=400&&a<b&&b<=4000;
}
inline string requestBody(int index,bool rated,bool direct,int color=0,const string& range={},int minutes=0,int increment=0){
    if(index<0||index>custom||color<0||color>2||!validRange(range))return {};
    if(index!=custom){minutes=controls[index].min;increment=controls[index].inc;}
    if(!validTime(minutes,increment,direct))return {};
    auto form=direct?"clock.limit="+std::to_string(minutes*60)+"&clock.increment=":"time="+std::to_string(minutes)+"&increment=";
    form+=std::to_string(increment)+"&variant=standard&rated="+(rated?"true":"false");
    if(color)form+=color==1?"&color=white":"&color=black";
    if(!direct&&!range.empty())form+="&ratingRange="+range;
    return form;
}
struct Pairing {
    int control=0,color=0,minutes=10,increment=0;
    string range,target,sentId,joinId;
    bool rated=false,direct=false;
    Ms started=0;
    string body()const{return requestBody(control,rated,direct,color,range,minutes,increment);}
    string caption()const{return control==custom?std::to_string(minutes)+"+"+std::to_string(increment):controls[control].label;}
    const char* colorName()const{return color==1?"White":color==2?"Black":"Random";}
    void setup(const string& name={}){
        control=color=0;direct=!name.empty();rated=false;target=name;range.clear();
    }
    bool setClock(const string& text){
        auto split=text.find('+');
        int m=decimal(text.substr(0,split)),i=split==string::npos?0:decimal(text.substr(split+1));
        if(!validTime(m,i,direct))return false;
        minutes=m;increment=i;control=custom;return true;
    }
};
}
