#include "english.hpp"
#pragma once
#include "tactics_daily.hpp"
#include <cmath>

namespace tactics {
enum Page { Options=60, Days, Results, PlayBoard, ChoosePiece, Summary, Themes };
inline const char* motifs[]={en::msg_mate_in_1,en::msg_mate_in_2,en::msg_mate_in_3,en::msg_mate_in_4,en::msg_mate_in_5,en::msg_fork,en::msg_pin,
    en::msg_discovered_attack,en::msg_sacrifice,en::msg_endgame,en::msg_skewer,en::msg_promotion,en::msg_back_rank_mate,en::msg_deflection,en::msg_hanging_piece,
    en::msg_middlegame,en::msg_opening,en::msg_double_check,en::msg_intermezzo,en::msg_quiet_move,en::msg_attraction,en::msg_defense,
    en::msg_trapped_piece,en::msg_clearance,en::msg_exposed_king,en::msg_kingside_attack,en::msg_advanced_pawn,en::msg_castling,"En passant",en::msg_underpromotion,en::msg_mate};
inline constexpr int motifCount=sizeof(motifs)/sizeof(*motifs);
inline const char* categories[]={en::msg_all,en::msg_below_1200,"1200 - 1599","1600 - 1999",en::msg_2000_and_up};
inline const char* modes[]={"Training",en::msg_difficulty,en::msg_theme,en::msg_marathon,en::msg_mistakes,"Lichess",en::msg_local,"Online"};
inline string themeText(const string& s){
    std::istringstream input(s);string result;
    for(string token;input>>token;){
        static const char* codes[]={"mateIn1","mateIn2","mateIn3","mateIn4","mateIn5","fork","pin","discoveredAttack",
          "sacrifice","endgame","skewer","promotion","backRankMate","deflection","hangingPiece","middlegame","opening",
          "doubleCheck","intermezzo","quietMove","attraction","defensiveMove","trappedPiece","clearance","exposedKing",
          "kingsideAttack","advancedPawn","castling","enPassant","underPromotion","mate"};
        int j=0;while(j<motifCount&&token!=codes[j])j++;
        if(!result.empty())result+=" / ";
        result+=j<motifCount?motifs[j]:token;
    }
    return result;
}
struct Session {
    Bank bank;
    Stats stats;
    bool loaded=false;
    int row=-1,previous=-1,band=0,theme=0,menu=0;
    int selected=-1,focus=52,hintFrom=-1,promotionTo=-1;
    unsigned day=0,taskDay=0;
    Mode mode=Adaptive;
    uint64_t replyAt=0,deadline=0,advanceAt=0;
    int score=0,misses=0,attempts=0;
    bool scored=false,assisted=false,counted=false,reveal=false;
    Task task;
    string feedback,notice,motifsText;
    void init(const string& file,const string& base){
        if(loaded)return;
        bank.open(file);
        stats.restore(base,bank);
        loaded=true;
    }
    bool remote()const{return mode==Remote;}
    bool daily()const{return mode==Official||mode==Local;}
    bool finished()const{return task.game.cursor==task.game.moves.size();}
    int square(int x,int y)const{return task.game.positions.front().side==1?y*8+x:63-y*8-x;}
    int clockLeft(uint64_t now)const{return now<deadline?int((deadline-now+999)/1000):0;}
    bool expired(uint64_t now)const{return mode==Sprint&&!clockLeft(now);}
    int choose(Mode which){
        int n=bank.size();if(!n)return -1;
        if(which==Local)return int((uint64_t(day)*7919+bank.version())%n);
        int a=0,b=n;
        if(which==Range&&band){
            const int limits[]={0,1200,1600,2000,6000};
            a=bank.lower(limits[band-1]);b=bank.lower(limits[band]);
        }else if(which==Adaptive||which==Sprint){
            a=bank.lower(stats.rating-180);b=bank.lower(stats.rating+181);
            if(a==b){a=std::max(0,a-32);b=std::min(n,b+32);}
        }
        if(a<0||b<=a)return -1;
        int offset=stats.random()%(b-a),fallback=-1;
        uint32_t mask=1u<<theme;
        for(int i=0;i<b-a;i++){
            int k=a+(offset+i)%(b-a);
            if(which==Review){if(stats.states[k]!=1)continue;}
            else if(which==Theme&&!(bank.tags(k)&mask))continue;
            if(k!=previous&&stats.states[k]!=2)return k;
            if(fallback<0||fallback==previous)fallback=k;
        }
        return fallback;
    }
    bool load(Mode which,const Task& onlineTask,uint64_t now,bool next=false){
        notice.clear();
        int ix=-1;Task puzzle;
        if(which==Official){
            if(onlineTask.id.empty()){notice=en::msg_no_download_yet_play_offline;return false;}
            puzzle=onlineTask;
        }else{
            if(!bank.size()){notice=en::msg_data_missing_check_sd_package;return false;}
            if(which==Review&&!stats.failed){notice=en::msg_no_mistakes_left;return false;}
            ix=choose(which);
            if(ix<0){notice=en::msg_no_matching_puzzles;return false;}
            Record r;
            if(!bank.read(ix,r)||!line(r,puzzle.game)){notice=en::msg_cannot_read_puzzle;return false;}
            puzzle.id=string(r.id,5);puzzle.rating=r.rating;puzzle.themes=bank.themes(r);
        }
        if(!puzzle.game.moves.size())return false;
        if(which==Sprint&&!next){deadline=now+180000;score=misses=0;}
        mode=which;row=ix;if(ix>=0)previous=ix;
        task=std::move(puzzle);taskDay=day;
        if(daily()&&(mode==Official?stats.official:stats.local).solved(task.id))notice=en::msg_already_solved;
        motifsText=themeText(task.themes);
        assisted=scored=reveal=false;attempts=0;
        resetLine();
        if(!notice.empty())feedback=notice;
        return true;
    }
    void resetLine(){
        auto& g=task.game;g.cursor=0;
        focus=square(4,6);selected=promotionTo=hintFrom=-1;
        replyAt=advanceAt=0;feedback.clear();counted=false;reveal=false;
    }
    void record(bool success){
        if(mode==Remote){scored=counted=true;return;}
        if(daily()){
            const bool local=mode==Local;
            if(!counted)stats.push(Stats::DayTry,-1,0,taskDay,local,task.id);
            if(success&&!assisted&&!(local?stats.local:stats.official).solved(task.id))
                stats.push(Stats::DayWin,-1,0,taskDay,local,task.id);
        }else if(!scored){
            if(mode!=Review&&stats.states[row]==0){
                stats.push(success?Stats::Correct:Stats::Wrong,row,task.rating);
            }else if(stats.states[row]==1&&success)stats.push(Stats::Clear,row);
            if(mode==Sprint){
                if(success){score++;if(unsigned(score)>stats.high)stats.push(Stats::RecordScore,-1,score);}
                else misses++;
            }
        }else if(success&&!assisted&&stats.states[row]==1){
            stats.push(Stats::Clear,row);
        }
        if(!counted)attempts++;
        counted=scored=true;
    }
    void assist(bool show){
        if(finished()||replyAt)return;
        if(!assisted)record(false);
        assisted=true;
        if(show)reveal=true;
        else{hintFrom=task.game.positions[task.game.cursor+1].last.from;feedback=en::msg_hint;}
    }
    bool attempt(chess::Move m,uint64_t now){
        auto& g=task.game;
        if(expired(now)||replyAt||finished()||reveal||!legal(g.current(),m))return false;
        auto expected=g.positions[g.cursor+1].last;
        if(encode(m)!=encode(expected)){
            auto after=g.current();after.apply(m);
            if(g.cursor+1==g.moves.size()&&mate(after)){
                if(!g.play(m))return false;
            }else{
                record(false);counted=false;feedback=en::msg_try_again;hintFrom=-1;return false;
            }
        }else g.cursor++;
        hintFrom=-1;feedback.clear();
        if(finished()){
            if(!assisted)record(true);
            if(mode==Sprint)advanceAt=now+650;
            feedback=assisted?en::msg_practiced:en::msg_solved;
        }else replyAt=now+300;
        return true;
    }
    void tick(uint64_t now){
        if(!expired(now)&&replyAt&&now>=replyAt){
            replyAt=0;task.game.cursor++;
        }
    }
};
}
