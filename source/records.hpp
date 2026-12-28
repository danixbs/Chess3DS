#pragma once
#include "chess.hpp"
#include "clock_core.hpp"
#include <cstdio>
#include <cstring>
#include <ctime>
namespace premium {
struct Record {
    std::string name="Player",date="Unknown";
    int humanSide=1,level=2,control=0,outcome=0;
    std::vector<chess::Move> moves;
};
struct PlayerData {
    static constexpr int limit=20, maxPly=16384;
    std::string name="Player";
    int games=0,wins=0,losses=0,draws=0;
    std::array<int,12> levelWins{},levelPlayed{},levelLosses{},levelDraws{};
    std::vector<Record> history;
    bool record(Record r){
        if(r.outcome<1||r.outcome>3||r.level<0||r.level>11)return false;
        games++;levelPlayed[r.level]++;
        bool won=(r.outcome==1&&r.humanSide==1)||(r.outcome==2&&r.humanSide==-1);
        if(r.outcome==3){draws++;levelDraws[r.level]++;}
        else if(won){wins++;levelWins[r.level]++;}
        else{losses++;levelLosses[r.level]++;}
        history.insert(history.begin(),std::move(r));
        if(history.size()>limit)history.resize(limit);
        return true;
    }
    bool save(FILE* f)const{
        if(!f)return false;
        if(fprintf(f,"CHESS3DS4\n%s\n%d %d %d %d\n",name.c_str(),games,wins,losses,draws)<0)return false;
        for(int i=0;i<12;i++)if(fprintf(f,"%d %d %d %d\n",levelWins[i],levelPlayed[i],levelLosses[i],levelDraws[i])<0)return false;
        if(fprintf(f,"%zu\n",history.size())<0)return false;
        for(const auto& r:history){
            if(fprintf(f,"%s\n%s\n%d %d %d %d %zu\n",r.name.c_str(),r.date.c_str(),r.humanSide,r.level,r.control,r.outcome,r.moves.size())<0)return false;
            for(auto m:r.moves)if(fprintf(f,"%d %d %d\n",m.from,m.to,m.promotion)<0)return false;
        }
        return !ferror(f);
    }
    bool load(FILE* f){
        if(!f)return false;
        PlayerData p;char line[128];
        auto readLine=[&](std::string& s){if(!fgets(line,sizeof(line),f))return false;
            size_t n=strcspn(line,"\r\n");if(n==sizeof(line)-1)return false;s.assign(line,n);return !s.empty();};
        std::string magic;
        if(!readLine(magic)||(magic!="CHESS3DS2"&&magic!="CHESS3DS3"&&magic!="CHESS3DS4")||!readLine(p.name)||p.name.size()>31)return false;
        if(fscanf(f,"%d %d %d %d",&p.games,&p.wins,&p.losses,&p.draws)!=4||
           p.games<0||p.wins<0||p.losses<0||p.draws<0||
           int64_t(p.wins)+p.losses+p.draws!=p.games)return false;
        int c;while((c=fgetc(f))!='\n'&&c!=EOF){}
        for(int i=0;i<(magic=="CHESS3DS4"?12:4);i++){
            std::string row;if(!readLine(row))return false;
            int n=sscanf(row.c_str(),"%d %d %d %d",&p.levelWins[i],&p.levelPlayed[i],&p.levelLosses[i],&p.levelDraws[i]);
            if(n!=(magic=="CHESS3DS2"?2:4)||p.levelWins[i]<0||p.levelLosses[i]<0||p.levelDraws[i]<0||
               int64_t(p.levelWins[i])+p.levelLosses[i]+p.levelDraws[i]>p.levelPlayed[i])return false;
        }
        int count=0;if(fscanf(f,"%d",&count)!=1||count<0||count>limit)return false;
        while((c=fgetc(f))!='\n'&&c!=EOF){}
        for(int i=0;i<count;i++){
            Record r;int n=0;
            if(!readLine(r.name)||r.name.size()>31||!readLine(r.date)||r.date.size()>32)return false;
            if(fscanf(f,"%d %d %d %d %d",&r.humanSide,&r.level,&r.control,&r.outcome,&n)!=5||
               (r.humanSide!=1&&r.humanSide!=-1)||r.level<0||r.level>11||
               r.control<0||r.control>=controlCount||r.outcome<0||r.outcome>3||n<0||n>maxPly)return false;
            for(int j=0;j<n;j++){
                chess::Move m;if(fscanf(f,"%d %d %d",&m.from,&m.to,&m.promotion)!=3||
                    m.from<0||m.from>=64||m.to<0||m.to>=64||m.promotion<chess::Knight||m.promotion>chess::Queen)return false;
                r.moves.push_back(m);
            }
            while((c=fgetc(f))!='\n'&&c!=EOF){}
            p.history.push_back(std::move(r));
        }
        *this=std::move(p);return true;
    }
};
}
