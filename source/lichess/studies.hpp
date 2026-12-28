#pragma once
#include "services.hpp"
#include <dirent.h>

namespace services {
inline string publicStudy(string id){
    const string prefix="https://lichess.org/study/";
    if(id.rfind(prefix,0)==0)id.erase(0,prefix.size());
    size_t slash=id.find_first_of("/?#");
    if(slash!=string::npos)id.resize(slash);
    return id.size()==8&&puzzleId(id.substr(0,5))&&puzzleId(id.substr(3))?id:string{};
}
inline string studyPath(const Service& s){
    return s.root+"studies/"+s.studyId+".pgn";
}
inline void studyLibrary(Service& s){
    s.items={{"Open public study","ID or link",{}}};
    auto dir=opendir((s.root+"studies").c_str());
    if(!dir)return;
    while(auto ent=readdir(dir)){
        string filename=ent->d_name;
        if(filename.size()!=12||filename.substr(8)!=".pgn")continue;
        string id=publicStudy(filename.substr(0,8));
        if(!id.empty())s.items.push_back({id,"On SD",id});
        if(s.items.size()>100)break;
    }
    closedir(dir);
}
// Index bounded chapters without building every game tree on the UI thread.
inline bool chapters(Service& s,const string& pgn){
    if(pgn.empty()||pgn.size()>256*1024||pgn.find('\0')!=string::npos)return false;
    vector<Item> names;
    vector<size_t> offsets;
    size_t start=pgn.find("[Event \"");
    if(start>3)return false;
    while(start!=string::npos&&names.size()<64){
        size_t end=pgn.find("\n[Event \"",start+1);
        if(end!=string::npos)++end;
        string chunk=pgn.substr(start,end-start);
        auto tag=[&](string key){
            string q="["+key+" \"";
            auto from=chunk.find(q);if(from==string::npos)return string{};
            from+=q.size();auto stop=chunk.find("\"]",from);
            return stop==string::npos?string{}:clean(chunk.substr(from,stop-from),60);
        };
        auto title=tag("ChapterName");if(title.empty())title=tag("Event");
        if(title.empty())return false;
        offsets.push_back(start);
        names.push_back({title,tag("ECO"),{},tag("Orientation")=="black"});
        start=end;
    }
    offsets.push_back(start==string::npos?pgn.size():start);
    s.show(Chapters);s.chapterOffsets=std::move(offsets);s.studyText=pgn;
    s.items=std::move(names);s.message="Choose a chapter";return true;
}
inline bool saveStudy(const Service& s){
    if(publicStudy(s.studyId)!=s.studyId||s.studyId.empty()||s.studyText.empty())return false;
    mkdir((s.root+"studies").c_str(),0777);
    auto dest=studyPath(s);
    // Never replace a previously saved study with an unverified download.
    struct stat data{};if(stat(dest.c_str(),&data)==0)return false;
    auto tmp=dest+".tmp";
    FILE* f=fopen(tmp.c_str(),"wb");if(!f)return false;
    bool ok=fwrite(s.studyText.data(),1,s.studyText.size(),f)==s.studyText.size();
    if(fclose(f)!=0||!ok||rename(tmp.c_str(),dest.c_str())){remove(tmp.c_str());return false;}
    return true;
}
inline bool readStudy(Service& s){
    if(s.studyId.empty()||publicStudy(s.studyId)!=s.studyId)return false;
    auto dest=studyPath(s);
    struct stat data{};
    if(stat(dest.c_str(),&data)||data.st_size<=0||data.st_size>256*1024)return false;
    FILE* f=fopen(dest.c_str(),"rb");if(!f)return false;
    string text(size_t(data.st_size),0);size_t n=fread(text.data(),1,text.size(),f);fclose(f);
    return n==text.size()&&chapters(s,text);
}
inline bool playChapter(Service& s,int i){
    if(i<0||size_t(i+1)>=s.chapterOffsets.size()||size_t(i)>=s.items.size())return false;
    size_t first=s.chapterOffsets[i],bytes=s.chapterOffsets[i+1]-first;
    if(bytes>65536)return false;
    string raw=s.studyText.substr(first,bytes);
    premium::PgnGame p;chess::Position start;int half,move;string error;
    if(!premium::parsePgn(raw,p,error)||p.moves.size()>512||
       !chess::parseFen(p.fen,start,half,move,error)||!tactics::validBoard(start))return false;
    chess::Game game;game.reset(start,move);
    for(auto m:p.moves)if(!game.play(m))return false;
    game.cursor=0;
    s.chapter=i;s.game=std::move(game);s.flipped=s.items[i].value!=0;
    s.selected=-1;s.focus=52;s.summary=s.items[i].title;s.detail.clear();
    s.screen=Chapter;s.message="L / R   Step through moves";
    return true;
}
}
