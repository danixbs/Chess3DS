#pragma once
#include "credentials.hpp"
namespace lichess {
// Public names only. Lists belong to the signed-in account on this SD card.
struct PlayerList {
    std::vector<string> names;
    string path;
    void load(const string& root,const string& kind,const string& id){
        path=root+kind+"-"+id+".txt";names.clear();
        string lines=readSmall(path);
        if(lines.empty())lines=readSmall(path+".bak");
        size_t from=0;
        while(from<lines.size()&&names.size()<12){
            size_t end=lines.find('\n',from);if(end==string::npos)break;
            string name=lines.substr(from,end-from);
            if(online::validName(name))names.push_back(name);
            from=end+1;
        }
    }
    bool has(const string& name)const{
        for(auto& n:names)if(premium::lowerText(n)==premium::lowerText(name))return true;
        return false;
    }
    bool put(const string& name,bool drop=false){
        if(!online::validName(name)||path.empty())return false;
        if(!drop&&!names.empty()&&names.front()==name)return true;
        std::vector<string> next;
        if(!drop)next.push_back(name);
        for(auto& n:names)if(next.size()<12&&premium::lowerText(n)!=premium::lowerText(name))next.push_back(n);
        string text;for(auto& n:next)text+=n+"\n";
        string tmp=path+".tmp",bak=path+".bak";
        auto f=fopen(tmp.c_str(),"wb");if(!f)return false;
        bool ok=fwrite(text.data(),1,text.size(),f)==text.size();
        if(fclose(f)||!ok)return false;
        struct stat st{};bool had=!stat(path.c_str(),&st);
        if(had){remove(bak.c_str());if(rename(path.c_str(),bak.c_str()))return false;}
        if(rename(tmp.c_str(),path.c_str())){if(had)rename(bak.c_str(),path.c_str());return false;}
        remove(bak.c_str());names=std::move(next);return true;
    }
};
}
