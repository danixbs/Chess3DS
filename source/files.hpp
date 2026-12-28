#pragma once
#include "library.hpp"
namespace premium {
struct BrowserEntry {std::string name,key;bool directory=false;};
inline std::string lowerText(std::string s){
    for(char& c:s)c=char(std::tolower((unsigned char)c));
    return s;
}
inline bool isPgn(const std::string& s){
    return s.size()>4&&lowerText(s.substr(s.size()-4))==".pgn";
}
inline std::vector<BrowserEntry> browserPage(const std::string& path,const std::string* anchor,bool backwards,bool& more){
    std::vector<BrowserEntry> v;more=false;DIR* d=opendir(path.c_str());if(!d)return v;
    while(auto e=readdir(d)){
        std::string name=e->d_name;if(name=="."||name==".."||name.size()>255)continue;
        std::string full=path+(path.back()=='/'?"":"/")+name;struct stat st{};
        if(stat(full.c_str(),&st)!=0)continue;
        bool dir=S_ISDIR(st.st_mode);if(!dir&&(!S_ISREG(st.st_mode)||!isPgn(name)))continue;
        BrowserEntry b{name,(dir?"0":"1")+lowerText(name)+"\t"+name,dir};
        if(anchor&&(backwards?b.key>=*anchor:b.key<=*anchor))continue;
        v.push_back(b);
        for(size_t i=v.size()-1;i>0;i--){
            if(!(backwards?v[i].key>v[i-1].key:v[i].key<v[i-1].key))break;
            std::swap(v[i],v[i-1]);
        }
        if(v.size()>Library::pageSize+1)v.pop_back();
    }
    closedir(d);if(v.size()>Library::pageSize){more=true;v.pop_back();}
    if(backwards)std::reverse(v.begin(),v.end());
    return v;
}
inline LibraryGame importedGame(const PgnGame& p,const std::string& id,const std::string& raw){
    LibraryGame g;auto& m=g.meta;m.id=id;m.source=Source::Imported;m.date=p.date.empty()?"????.??.??":p.date;
    m.white=p.white.empty()?"White":p.white;m.black=p.black.empty()?"Black":p.black;
    m.event=p.event.empty()?"Chess3DS":p.event;m.site=p.site.empty()?"Unknown":p.site;
    m.round=p.round.empty()?"-":p.round;m.fen=p.fen;m.outcome=p.outcome;
    m.timeControl=p.timeControl;
    m.level=m.control=-1;g.moves=p.moves;m.plies=int(g.moves.size());g.original=raw;return g;
}
}
