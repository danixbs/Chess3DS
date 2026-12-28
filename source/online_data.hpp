#include "edition.hpp"
#pragma once
#include "files.hpp"
#include <jansson.h>
#include <memory>

namespace online {
using std::string;
inline bool validName(const string& s){
    return !s.empty()&&s.size()<=32&&s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==string::npos;
}
inline bool validMonth(const string& s){
    return s.size()==7&&s[4]=='/'&&s.substr(0,4).find_first_not_of("0123456789")==string::npos
        &&s.substr(5).find_first_not_of("0123456789")==string::npos&&s.substr(5)>="01"&&s.substr(5)<="12";
}
inline string readLink(const string& path){
    FILE* f=fopen(path.c_str(),"rb");
    if(!f)f=fopen((path+".bak").c_str(),"rb");
    if(!f)return {};
    char buf[34]{};size_t n=fread(buf,1,sizeof(buf),f);fclose(f);
    string name(buf,n);return validName(name)?name:"";
}
inline bool writeLink(const string& path,const string& name){
    if(!name.empty()&&!validName(name))return false;
    string tmp=path+".tmp",bak=path+".bak";
    FILE* f=fopen(tmp.c_str(),"wb");if(!f)return false;
    bool ok=fwrite(name.data(),1,name.size(),f)==name.size();
    if(fclose(f)||!ok){remove(tmp.c_str());return false;}
    struct stat st{};
    bool had=stat(path.c_str(),&st)==0;
    if(had){remove(bak.c_str());if(rename(path.c_str(),bak.c_str())){remove(tmp.c_str());return false;}}
    if(rename(tmp.c_str(),path.c_str())){
        if(had)rename(bak.c_str(),path.c_str());
        remove(tmp.c_str());return false;
    }
    remove(bak.c_str());return true;
}
using Json=std::unique_ptr<json_t,decltype(&json_decref)>;
inline Json parse(const string& s){
    // Bound recursive descent even on damaged cache files.
    int depth=0;bool quoted=false,escape=false;
    for(char c:s){
        if(escape){escape=false;continue;}
        if(quoted&&c=='\\'){escape=true;continue;}
        if(c=='"')quoted=!quoted;
        if(!quoted){
            if((c=='['||c=='{')&&++depth>24)return Json(nullptr,json_decref);
            if(c==']'||c=='}')--depth;
        }
    }
    return Json(json_loadb(s.data(),s.size(),JSON_REJECT_DUPLICATES,nullptr),json_decref);
}
inline json_t* get(json_t* obj,const char* key){return json_object_get(obj,key);}
inline string str(json_t* obj,const char* key){
    const char* p=json_string_value(get(obj,key));return p?p:"";
}
inline string num(json_t* obj,const char* key){
    auto v=get(obj,key);return json_is_integer(v)?std::to_string(json_integer_value(v)):"-";
}
inline string date(json_t* obj,const char* key){
    auto v=get(obj,key);if(!json_is_integer(v))return "-";
    time_t ts=json_integer_value(v);std::tm t{};char out[16];
    if(!gmtime_r(&ts,&t)||!strftime(out,sizeof(out),"%Y-%m-%d",&t))return "-";
    return out;
}
inline string timeLabel(const string& raw){
    if(raw.empty()||raw=="?")return "-";
    if(raw=="-")return "Unlimited";
    auto digits=[](const string& s){
        return !s.empty()&&s.size()<=8&&s.find_first_not_of("0123456789")==string::npos;
    };
    if(raw.find("1/")==0&&digits(raw.substr(2))){
        int seconds=atoi(raw.c_str()+2);
        if(seconds>0&&seconds%86400==0)return std::to_string(seconds/86400)+" d/move";
    }
    auto split=raw.find('+');
    auto base=raw.substr(0,split);
    if(!digits(base)||(split!=string::npos&&!digits(raw.substr(split+1))))return raw.substr(0,20);
    int seconds=atoi(base.c_str());
    string label=seconds%60==0?std::to_string(seconds/60)+" min":base+" s";
    return split==string::npos?label:label+" + "+raw.substr(split+1)+" s";
}








































































inline bool saved(const premium::Library& lib,const string& id){
    auto file=lib.path(id);
    return lib.exists(file)||lib.exists(file+".bak");
}
inline string saveGame(premium::Library& lib,const premium::LibraryGame& g){
    if(saved(lib,g.meta.id))return "Already in My Games";
    return lib.save(g)?"Saved to My Games":"SD card write failed";
}

// The monthly endpoint has one array. Index byte ranges in the uncompressed
// response, tracking JSON strings across arbitrary curl callback boundaries.





















































}
