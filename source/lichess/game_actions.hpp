#pragma once
#include "data.hpp"
namespace lichess {
struct GameAction {
    Job job=Job::None;
    const char* text="Continue";
    bool yes=true;
    const char* path()const{
        switch(job){
            case Job::Abort:return "abort";
            case Job::Resign:return "resign";
            case Job::Draw:return yes?"draw/yes":"draw/no";
            case Job::Takeback:return yes?"takeback/yes":"takeback/no";
            case Job::ClaimWin:return "claim-victory";
            case Job::ClaimDraw:return "claim-draw";
            default:return "";
        }
    }
};
struct ActionMenu {
    GameAction items[9]{};
    int count=1;
    ActionMenu(const Match& m,Ms now,bool busy){
        if(!m.ready||m.ended||busy||!m.pending.empty())return;
        if(!m.ai&&!m.ownDraw&&(m.otherDraw||m.game.cursor>=2)){
            items[count++]={Job::Draw,m.otherDraw?"Accept draw":"Offer draw"};
            if(m.otherDraw)items[count++]={Job::Draw,"Decline draw",false};
        }
        if(m.game.cursor>=2||m.tournament)items[count++]={Job::Resign,"Resign"};
        else items[count++]={Job::Abort,"Abort game"};
        if(m.otherUndo){
            items[count++]={Job::Takeback,"Accept takeback"};
            items[count++]={Job::Takeback,"Decline takeback",false};
        }else if(!m.tournament&&!m.rated&&!m.ownUndo&&m.game.cursor>=2){
            items[count++]={Job::Takeback,"Request takeback"};
        }
        if(m.gone&&m.claimAt&&now>=m.claimAt&&m.game.current().side!=m.side&&m.game.cursor>=2){
            items[count++]={Job::ClaimWin,"Claim victory"};
            items[count++]={Job::ClaimDraw,"Claim draw"};
        }
    }
};
struct OnlineOptions {
    bool premoves=true,confirmDraw=true,autoFlip=true,latency=true;
    void read(const string& root){
        string v=online::readLink(root+"board-options.txt");
        if(v.size()==4&&v.find_first_not_of("01")==string::npos){
            premoves=v[0]=='1';confirmDraw=v[1]=='1';autoFlip=v[2]=='1';latency=v[3]=='1';
        }
    }
    bool write(const string& root)const{
        string v;for(bool b:{premoves,confirmDraw,autoFlip,latency})v+=b?'1':'0';
        return online::writeLink(root+"board-options.txt",v);
    }
};
}
