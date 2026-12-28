#include "edition.hpp"
#pragma once
#ifdef _WIN32
#include <direct.h>
#endif
#include "pgn.hpp"
#include "clock_core.hpp"
#include <dirent.h>
#include <sys/stat.h>
#include <ctime>
#include <cstdint>
#include <cstring>

namespace premium {
enum class Source { Own=0, Imported=1, External=2, Legacy=3, Lichess=4 };
enum class Filter { All, Wins, Losses, Draws, Computer, Imported, Completed };
struct LibraryMeta {
    std::string id,date="????.??.??",white="White",black="Black";
    std::string event="Chess3DS",site="Local",round="-",fen=chess::initialFen,timeControl;
    Source source=Source::Own;
    int outcome=0,humanSide=1,level=-1,control=-1,plies=0;
    bool active=false;
    uint64_t duration=0,remaining[2]{};
};
struct LibraryGame {
    LibraryMeta meta;
    std::vector<chess::Move> moves;
    std::vector<std::array<uint64_t,2>> clocks;
    std::string original;
};
inline bool validId(const std::string& id){
    if(id.empty()||id.size()>48)return false;
    for(char c:id)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return false;
    return true;
}
inline std::string hexText(const std::string& s){
    const char* h="0123456789abcdef";std::string r;r.reserve(s.size()*2);
    for(unsigned char c:s){r+=h[c>>4];r+=h[c&15];}return r;
}
inline bool unhexText(const std::string& s,std::string& out){
    if(s.size()%2||s.size()>1024)return false;
    auto digit=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
    out.clear();for(size_t i=0;i<s.size();i+=2){int a=digit(s[i]),b=digit(s[i+1]);
        if(a<0||b<0||!(a*16+b))return false;
        out+=char(a*16+b);
    }
    return true;
}
inline int personalResult(const LibraryMeta& m){
    if(!m.outcome)return 0;
    if(m.outcome==3)return 3;
    return (m.outcome==1&&m.humanSide==1)||(m.outcome==2&&m.humanSide==-1)?1:2;
}
inline bool matches(const LibraryMeta& m,Filter f){
    switch(f){
    case Filter::Wins:return (m.source==Source::Own||m.source==Source::Legacy)&&personalResult(m)==1;
    case Filter::Losses:return (m.source==Source::Own||m.source==Source::Legacy)&&personalResult(m)==2;
    case Filter::Draws:return (m.source==Source::Own||m.source==Source::Legacy)&&personalResult(m)==3;
    case Filter::Computer:return m.source==Source::Own||(m.source==Source::Legacy&&m.outcome!=0);
    case Filter::Imported:return m.source==Source::Imported||m.source==Source::External||m.source==Source::Lichess;
    case Filter::Completed:return !m.active&&m.outcome!=0&&m.plies>0;
    default:return true;
    }
}
inline bool newer(const LibraryMeta& a,const LibraryMeta& b){
    auto dateKey=[](const std::string& s){
        return s.size()>=4&&s[0]>='0'&&s[0]<='9'?s:std::string{};
    };
    auto ad=dateKey(a.date),bd=dateKey(b.date);
    if(ad!=bd)return ad>bd;
    return a.id>b.id;
}
inline PgnGame asPgn(const LibraryGame& g){
    PgnGame p;p.event=g.meta.event;p.site=g.meta.site;p.date=g.meta.date;p.round=g.meta.round;
    p.white=g.meta.white;p.black=g.meta.black;p.fen=g.meta.fen;p.timeControl=g.meta.timeControl;
    p.outcome=g.meta.outcome;p.moves=g.moves;return p;
}
struct Library {
    std::string root;
    static constexpr size_t maxMoves=16384,maxRaw=1048576,pageSize=4;
    explicit Library(std::string path=C3_ROOT "/games"):root(std::move(path)){}
    void ensure()const{
#ifdef _WIN32
        _mkdir(root.c_str());
#else
        mkdir(root.c_str(),0777);
#endif
    }
    std::string path(const std::string& id)const{return root+"/"+id+".c3g";}
    bool exists(const std::string& p)const{FILE* f=fopen(p.c_str(),"rb");if(!f)return false;fclose(f);return true;}
    std::string newId()const{
        unsigned long long t=(unsigned long long)time(nullptr);
        static unsigned counter=0;
        for(unsigned tries=0;tries<100000;tries++){unsigned i=counter++%100000;char b[48];snprintf(b,sizeof(b),"g%012llu-%05u",t,i);
            std::string id=b;if(!exists(path(id))&&!exists(path(id)+".bak")&&!exists(path(id)+".tmp"))return id;}
        return {};
    }
    static bool line(FILE* f,std::string& s){
        char b[1100];if(!fgets(b,sizeof(b),f))return false;
        size_t n=strcspn(b,"\r\n");if(n==sizeof(b)-1)return false;s.assign(b,n);return true;
    }
    static bool readMeta(FILE* f,LibraryMeta& m,size_t& raw,bool& clocks){
        std::string s;if(!line(f,s)||(s!="CHESS3DS-GAME1"&&s!="CHESS3DS-GAME2"&&s!="CHESS3DS-GAME3"))return false;
        bool v2=s!="CHESS3DS-GAME1",v3=s=="CHESS3DS-GAME3";
        if(!line(f,m.id)||!validId(m.id))return false;
        std::string* fields[]={&m.date,&m.white,&m.black,&m.event,&m.site,&m.round,&m.fen};
        for(auto ptr:fields){if(!line(f,s)||!unhexText(s,*ptr))return false;}
        if(v2&&(!line(f,s)||!unhexText(s,m.timeControl)))return false;
        clocks=false;
        if(v3){if(!line(f,s)||(s!="0"&&s!="1"))return false;clocks=s=="1";}
        int src,active;unsigned long long dur,r0,r1,bytes;int used=0;
        if(!line(f,s)||sscanf(s.c_str(),"%d %d %d %d %d %d %d %llu %llu %llu %llu %n",
           &src,&active,&m.outcome,&m.humanSide,&m.level,&m.control,&m.plies,&dur,&r0,&r1,&bytes,&used)!=11||
           s.find_first_not_of(" \t",used)!=std::string::npos||src<0||src>4||active<0||active>1||
           m.outcome<0||m.outcome>3||(m.humanSide!=1&&m.humanSide!=-1)||m.level < -1||m.level>11||
           m.control < -1||m.control>=controlCount||m.plies<0||size_t(m.plies)>maxMoves||bytes>maxRaw||
           (active&&m.outcome))return false;
        m.source=Source(src);m.active=active;m.duration=dur;m.remaining[0]=r0;m.remaining[1]=r1;raw=bytes;return true;
    }
    bool loadFile(const std::string& p,const std::string& id,LibraryGame& out,bool metadataOnly)const{
        FILE* f=fopen(p.c_str(),"rb");
        if(!f)return false;
        LibraryGame g;size_t raw=0;bool clocks=false;bool ok=readMeta(f,g.meta,raw,clocks)&&g.meta.id==id;
        // For listings, validate the minimum remaining length without reading
        // or allocating the PGN. A truncated file must not shadow its backup.
        if(ok&&metadataOnly){
            long start=ftell(f);
            const long minimum=long(raw)+g.meta.plies*(clocks?10:6);
            ok=start>=0&&fseek(f,0,SEEK_END)==0&&ftell(f)>=start+minimum;
        }
        if(ok&&!metadataOnly){
            for(int i=0;i<g.meta.plies;i++){
                chess::Move m;unsigned long long a=0,b=0;
                int count=clocks?fscanf(f,"%d %d %d %llu %llu",&m.from,&m.to,&m.promotion,&a,&b):
                    fscanf(f,"%d %d %d",&m.from,&m.to,&m.promotion);
                if(count!=(clocks?5:3)||
                    m.from<0||m.from>=64||m.to<0||m.to>=64||m.promotion<chess::Knight||m.promotion>chess::Queen){ok=false;break;}
                int c;while((c=fgetc(f))!='\n'&&c!=EOF){}g.moves.push_back(m);
                if(clocks)g.clocks.push_back({a,b});
            }
            if(ok&&raw){g.original.resize(raw);ok=fread(&g.original[0],1,raw,f)==raw;}
        }
        fclose(f);if(ok)out=std::move(g);return ok;
    }
    bool load(const std::string& id,LibraryGame& out,bool metadataOnly=false)const{
        if(!validId(id))return false;
        std::string p=path(id);
        return loadFile(p,id,out,metadataOnly)||loadFile(p+".bak",id,out,metadataOnly);
    }
    bool save(const LibraryGame& g)const{
        const auto& m=g.meta;if(!validId(m.id)||g.moves.size()>maxMoves||g.original.size()>maxRaw)return false;
        const std::string* fields[]={&m.date,&m.white,&m.black,&m.event,&m.site,&m.round,&m.fen};
        for(auto s:fields)if(s->empty()||s->size()>255)return false;
        ensure();std::string p=path(m.id),tmp=p+".tmp",bak=p+".bak";
        FILE* f=fopen(tmp.c_str(),"wb");if(!f)return false;
        fprintf(f,"CHESS3DS-GAME3\n%s\n",m.id.c_str());
        for(auto s:fields)fprintf(f,"%s\n",hexText(*s).c_str());
        if(m.timeControl.size()>255){fclose(f);remove(tmp.c_str());return false;}
        fprintf(f,"%s\n",hexText(m.timeControl).c_str());
        bool clocks=!g.moves.empty()&&g.clocks.size()==g.moves.size();
        fprintf(f,"%d\n",int(clocks));
        fprintf(f,"%d %d %d %d %d %d %zu %llu %llu %llu %zu\n",int(m.source),int(m.active),
            m.outcome,m.humanSide,m.level,m.control,g.moves.size(),(unsigned long long)m.duration,
            (unsigned long long)m.remaining[0],(unsigned long long)m.remaining[1],g.original.size());
        for(size_t i=0;i<g.moves.size();i++){
            auto x=g.moves[i];fprintf(f,"%d %d %d",x.from,x.to,x.promotion);
            if(clocks)fprintf(f," %llu %llu",(unsigned long long)g.clocks[i][0],(unsigned long long)g.clocks[i][1]);
            fputc('\n',f);
        }
        bool ok=g.original.empty()||fwrite(g.original.data(),1,g.original.size(),f)==g.original.size();
        if(ferror(f))ok=false;
        if(fflush(f)!=0)ok=false;
        if(fclose(f)!=0)ok=false;
        if(!ok){remove(tmp.c_str());return false;}
        bool had=exists(p);
        LibraryGame check;
        if(had&&exists(bak)&&!loadFile(p,m.id,check,false)&&loadFile(bak,m.id,check,false)){
            if(remove(p.c_str())!=0){remove(tmp.c_str());return false;}
            had=false;
        }
        if(had){remove(bak.c_str());if(rename(p.c_str(),bak.c_str())!=0){remove(tmp.c_str());return false;}}
        if(rename(tmp.c_str(),p.c_str())!=0){if(had)rename(bak.c_str(),p.c_str());return false;}
        return true;
    }
    bool erase(const std::string& id)const{
        if(!validId(id))return false;
        std::string p=path(id);
        if(exists(p)&&remove(p.c_str())!=0)return false;
        if(exists(p+".bak")&&remove((p+".bak").c_str())!=0)return false;
        remove((p+".tmp").c_str());return true;
    }
    template<class F> void scan(F visit)const{
        DIR* d=opendir(root.c_str());if(!d)return;
        while(auto e=readdir(d)){
            std::string n=e->d_name;
            bool backup=n.size()>8&&n.substr(n.size()-8)==".c3g.bak";
            bool normal=n.size()>4&&n.substr(n.size()-4)==".c3g";
            if(!backup&&!normal)continue;
            std::string id=n.substr(0,n.size()-(backup?8:4));
            if(!validId(id)||(backup&&exists(path(id))))continue;
            LibraryGame g;if(load(id,g,true))visit(g.meta);
        }closedir(d);
    }
    // Keep at most one page plus a sentinel, regardless of library size.
    std::vector<LibraryMeta> page(Filter filter,const LibraryMeta* anchor,bool backwards,bool& more)const{
        std::vector<LibraryMeta> v;more=false;
        scan([&](const LibraryMeta& m){
            if(!matches(m,filter)||(anchor&&(backwards?!newer(m,*anchor):!newer(*anchor,m))))return;
            v.push_back(m);
            for(size_t i=v.size()-1;i>0;i--){
                bool before=backwards?newer(v[i-1],v[i]):newer(v[i],v[i-1]);
                if(!before)break;
                std::swap(v[i],v[i-1]);
            }
            if(v.size()>pageSize+1)v.pop_back();
        });
        if(v.size()>pageSize){more=true;v.pop_back();}
        if(backwards)std::reverse(v.begin(),v.end());
        return v;
    }
};
}
