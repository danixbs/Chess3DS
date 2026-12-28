#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <string>
#include <sstream>
#include "clock_core.hpp"

namespace premium {
struct Preferences {
    int coords=1,hints=1,flip=0,games=0,level=2,color=0;
    int sound=1,volume=60,animation=1,control=2,theme=0;
    std::string name="Player";
    int pieces=1,menu=1,warnings=1,extended=0;

    static bool number(std::istream& line,int& value,int maximum){
        std::string token;
        if(!(line>>token))return false;
        char* end=nullptr;
        errno=0;
        long v=std::strtol(token.c_str(),&end,10);
        if(errno||*end||v<0||v>maximum)return false;
        value=int(v);
        return true;
    }
    bool decode(FILE* f){
        char buffer[128];
        if(!fgets(buffer,sizeof(buffer),f))return false;
        std::istringstream first(buffer);
        if(!number(first,coords,1)||!number(first,hints,1)||!number(first,flip,1)||
           !number(first,games,2147483647))return false;
        first>>std::ws;
        if(!first.eof()&&(!number(first,level,7)||!number(first,color,2)))return false;
        first>>std::ws;
        if(!first.eof())return false;
        if(!fgets(buffer,sizeof(buffer),f))return feof(f);
        std::istringstream second(buffer);
        if(!number(second,sound,1)||!number(second,volume,100)||!number(second,animation,1)||
           !number(second,control,controlCount-1)||!number(second,theme,1))return false;
        if(!fgets(buffer,sizeof(buffer),f))return false;
        name=std::string(buffer, strcspn(buffer,"\r\n"));
        if(name.empty()||name.size()>31)return false;
        if(!fgets(buffer,sizeof(buffer),f))return feof(f);
        std::istringstream audio(buffer);
        std::string tag;
        if(!(audio>>tag)||tag!="audio-v1"||!number(audio,pieces,1)||
           !number(audio,menu,1)||!number(audio,warnings,1))return false;
        if(!fgets(buffer,sizeof(buffer),f))return feof(f);
        std::istringstream engine(buffer);
        return (engine>>tag)&&tag=="bot-v1"&&number(engine,extended,1);
    }
    bool read(const std::string& path){
        FILE* f=fopen(path.c_str(),"r");
        if(!f)return false;
        Preferences candidate;
        bool ok=candidate.decode(f)&&!ferror(f);
        fclose(f);
        if(ok)*this=candidate;
        return ok;
    }
    bool restore(const std::string& path){
        return read(path)||read(path+".bak")||read(path+".tmp");
    }
    bool write(const std::string& path)const{
        auto tmp=path+".tmp",bak=path+".bak";
        FILE* f=fopen(tmp.c_str(),"w");
        if(!f)return false;
        bool ok=fprintf(f,"%d %d %d %d %d %d\n%d %d %d %d %d\n%s\naudio-v1 %d %d %d\nbot-v1 %d\n",
            coords,hints,flip,games,level,color,sound,volume,animation,control,theme,
            name.c_str(),pieces,menu,warnings,extended)>0;
        if(fflush(f)!=0)ok=false;
        if(fclose(f)!=0)ok=false;
        Preferences check;
        if(!ok||!check.read(tmp)){remove(tmp.c_str());return false;}
        bool valid=check.read(path);
        if(valid){
            remove(bak.c_str());
            if(rename(path.c_str(),bak.c_str())!=0)return false;
        }else remove(path.c_str());
        if(rename(tmp.c_str(),path.c_str())==0)return true;
        if(valid)rename(bak.c_str(),path.c_str());
        return false;
    }
};
}
