#include "english.hpp"
#pragma once
#include "tactics_input.hpp"

namespace tactics {
inline string n(int value){return std::to_string(value);}
inline string compact(int value){
    auto s=n(value);
    for(int k=int(s.size())-3;k>0;k-=3)s.insert(k,".");
    return s;
}
inline string dailyLabel(const App& a){
    auto& d=a.daily;
    if(d.pending)return en::msg_loading_lichess;
    if(d.task.id.empty())return d.offline?en::msg_offline_local_puzzle_ready:en::msg_lichess_no_download_yet;
    string state=a.practice.stats.official.solved(d.task.id)?en::msg_solved:en::msg_unsolved;
    if(a.practice.stats.official.attemptId==d.task.id)
        state+=" · "+std::to_string(a.practice.stats.official.currentAttempts)+en::msg_tries;
    return (d.fresh(osGetTime())?"Lichess · ":"Cache · ")+calendar(DailyCache::date(d.checkedAt))+" · "+state;
}
inline void label(int x,int y,int w,const string& s,float font=.46f,int color=white,bool center=false){
    fitText(x,y,w,font,color,s,center);
}
inline void metric(int x,int y,int w,const string& title,const string& value,int color=green){
    round(x,y,w,57,7,panel);
    label(x+11,y+7,w-22,title,.42f,muted);
    label(x+11,y+25,w-22,value,.63f,color);
}
struct View {
    const Session& p;
    const chess::Game& lesson;
    int selected,focus,hintFrom;
    explicit View(const Session& s):p(s),lesson(s.task.game),selected(s.selected),focus(s.focus),hintFrom(s.hintFrom){}
    int screenSquare(int x,int y)const{return p.square(x,y);}
};
inline void dailyRow(const DailyStats& s,int y,const string& labelText,unsigned today){
    round(12,y,376,62,7,panel);
    label(23,y+5,126,labelText,.5f,white);
    label(153,y+6,218,n(s.wins)+en::msg_solved_alt+n(s.attempts)+en::msg_attempts,.42f,muted);
    label(23,y+31,352,en::msg_streak+n(s.current(today))+en::msg_days_best_streak+n(s.best)+en::msg_days,.46f,green);
}
inline void notes(const string& s,int y,int rows,int width=366,int x=17){
    std::istringstream input(s);string word,row;
    int printed=0;
    while(input>>word){
        if(!row.empty()&&row.size()+word.size()>46){
            label(x,y,width,row,.45f);y+=17;row.clear();
            if(++printed==rows)return;
        }
        if(!row.empty())row+=" ";
        row+=word;
    }
    if(!row.empty())label(x,y,width,row,.45f);
}
inline void dash(const App& a){
    const auto& p=a.practice;auto& s=p.stats;
    rect(0,0,400,240,bg);
    const char* heading=a.page==Days?en::msg_daily_puzzles:a.page==Results?en::msg_your_progress:
        a.page==Summary?en::msg_marathon:a.page==Themes?en::msg_puzzle_themes:en::msg_puzzles;
    ui::icon(ui::Puzzle,12,9,26);
    label(46,8,198,heading,.67f);
    label(252,12,135,"Lichess  /  CC0",.44f,muted,true);
    if(a.page==Days){
        dailyRow(s.official,45,"Lichess",p.day);dailyRow(s.local,114,en::msg_local,p.day);
        label(14,183,376,en::msg_checked+calendar(DailyCache::date(a.daily.attemptedAt))+
              "   /   Cache "+calendar(DailyCache::date(a.daily.checkedAt)),.42f,muted);
        if(!a.daily.task.id.empty())label(14,205,376,"Lichess #"+a.daily.task.id+"   ·   "+n(a.daily.task.rating)+"   ·   "+themeText(a.daily.task.themes),.44f,green);
        else label(14,205,376,en::msg_local_puzzles_count_separately,.44f,green);
        return;
    }
    if(a.page==Summary){
        metric(12,46,184,en::msg_solved,n(p.score));metric(204,46,184,en::msg_mistakes,n(p.misses),0xffbd66);
        label(12,126,376,en::msg_personal_best+n(s.high),.63f,white,true);
        label(12,172,376,en::msg_three_minutes_per_run,.48f,muted,true);return;
    }
    metric(12,45,184,en::msg_chess3ds_rating_local,n(s.rating));
    metric(204,45,184,en::msg_solved_puzzles,compact(s.solved)+" / "+compact(p.bank.size()),white);
    round(12,111,376,6,3,panel);
    if(s.solved&&p.bank.size())round(12,111,std::max(3,int(376*s.solved/p.bank.size())),6,3,green);
    metric(12,128,119,en::msg_attempted,compact(s.attempted),white);
    metric(140,128,119,en::msg_to_review,compact(s.failed),0xffbd66);
    metric(268,128,120,en::msg_marathon,n(s.high),white);
    label(14,194,372,en::msg_daily_streak_lichess+n(s.official.current(p.day))+en::msg_local_alt+n(s.local.current(p.day)),.49f);
    label(14,215,372,s.dirty||a.daily.savingError?en::msg_sd_card_save_failed:
          en::msg_rating_on_this_device_only,.4f,s.dirty||a.daily.savingError?errorRed:muted);
}
}
inline void tacticsTop(const App& a){
    using namespace tactics;
    if(!showing(a.page)){dash(a);return;}
    const auto& p=a.practice;const auto& game=p.task.game;
    rect(0,0,400,240,bg);
    round(81,1,238,238,4,edge);
    exerciseBoard(a,View(p),84,4,29,false);
    ui::icon(ui::Puzzle,9,10,26);
    label(6,42,72,modes[p.mode],.46f,green);
    label(6,67,72,"Lichess",.42f,muted);
    label(6,83,72,"#"+p.task.id,.48f);
    label(6,113,72,en::msg_puzzle,.42f,muted);
    label(6,130,72,n(p.task.rating),.58f);
    label(6,164,72,p.remote()?"Lichess":en::msg_your_rating,.42f,muted);
    label(6,181,72,p.remote()?a.svc.rating:n(p.stats.rating),.53f,green);
    if(p.stats.dirty||a.daily.savingError)label(6,212,72,en::msg_sd_error,.4f,errorRed);
    label(324,12,72,game.current().side>0?en::msg_white:en::msg_black,.5f);
    label(324,33,72,en::msg_to_move,.41f,muted);
    if(p.mode==Sprint){
        int left=p.clockLeft(osGetTime());
        label(324,63,72,n(left/60)+":"+(left%60<10?"0":"")+n(left%60),.62f,left<15?0xffbe67:green);
        label(324,87,72,n(p.score)+en::msg_solved_alt_alt,.43f);
    }else{
        label(324,62,72,en::msg_moves,.41f,muted);
        label(324,82,72,n((game.cursor+1)/2)+" / "+n((game.moves.size()+1)/2),.51f);
    }
    round(324,108,66,5,2,panel);
    if(game.cursor)round(324,108,66*game.cursor/game.moves.size(),5,2,green);
    label(323,125,74,p.replyAt?en::msg_reply:p.reveal?en::msg_solution:p.feedback,.45f,p.finished()?green:0xffcb80);
    if(p.remote()){
        label(323,149,74,a.svc.rated?"Rated":"Practice",.44f,muted);
        label(323,171,74,a.svc.change,.49f,green);
        label(323,191,74,a.svc.awaiting?"":a.svc.pending.empty()?"":"Pending",.41f,muted);
        label(323,212,74,a.svc.message,.41f,green);
        return;
    }
    if(p.reveal||p.finished()||p.hintFrom>=0||p.mode==Theme||p.daily()){
        auto pos=p.motifsText.find(" / ");
        label(323,154,73,p.motifsText.substr(0,pos),.4f,muted);
        if(pos!=string::npos)label(323,171,73,p.motifsText.substr(pos+3,19),.39f,muted);
    }
    if(p.reveal||p.finished()){
        int j=0;
        for(int i=std::max(0,int(game.cursor)-1);i<int(game.moves.size())&&j<3;i++,j++){
            label(323,188+j*15,73,game.moves[i],.41f,i==int(game.cursor)?green:white);
        }
    }
}
inline void puzzleHome(const App& a){
    using namespace tactics;
    const auto& p=a.practice;
    rect(0,0,320,240,bg);
    label(10,4,165,en::msg_puzzles,.6f);
    round(181,1,129,21,5,primaryFill);label(183,2,125,"X   /   Bots",.47f,white,true);
    auto b=homeTile(0);
    round(b.x,b.y,b.w,b.h,7,cool?(a.menu==0?primaryFill:panel):(a.menu==0?0x3a5135:0x303f30));
    ui::icon(ui::Clock,16,31,20);
    label(45,30,175,en::msg_daily_puzzle,.53f);
    round(226,30,77,17,8,cool?navBg:0x214f36);label(227,30,75,"Lichess",.4f,cool?green:0xaff18b,true);
    round(15,52,290,20,5,a.menu==0?green:primaryFill);
    label(16,53,288,en::msg_solve_now,.46f,a.menu==0?ink:white,true);
    const char* labels[]={en::msg_tactics_training,en::msg_puzzle_marathon,en::msg_statistics,"Lichess puzzles"};
    const ui::Icon symbols[]={ui::Puzzle,ui::Clock,ui::Stats,ui::Globe};
    string amounts[]={compact(p.bank.size())+" offline","3 min",n(p.stats.solved)+en::msg_solved_alt_alt,"Online"};
    for(int i=1;i<(a.li.enabled?5:4);i++){
        auto r=homeTile(i);uiBox(r,a.menu==i?activePanel:panel);
        if(a.menu==i)rect(r.x+2,r.y+5,3,r.h-10,green);
        ui::icon(symbols[i-1],r.x+9,r.y+3,22);
        label(45,r.y+6,156,labels[i-1],.46f);
        label(201,r.y+7,93,amounts[i-1],.41f,muted,true);
        txt(298,r.y+5,.47f,green,">");
    }
}
inline void tacticsBottom(const App& a){
    using namespace tactics;
    const auto& p=a.practice;auto& s=p.stats;auto& d=a.daily;
    rect(0,0,320,240,bg);
    if(a.page==PlayBoard){
        exerciseBoard(a,View(p),40,0,30,true);
        const char* names[]={en::msg_back,en::msg_hint,en::msg_show,en::msg_new,p.daily()?en::msg_end:en::msg_next,en::msg_move};
        for(int i=0;i<6;i++){
            if(p.remote()&&a.svc.rated&&i!=0&&i!=4)continue;
            if(p.remote()&&i==4)names[i]=a.svc.rated&&p.scored?"Next":en::msg_end;
            auto b=control(i);trainingButton(b.x,b.y,b.w,b.h,names[i],i==4&&(p.finished()||p.reveal));
        }
        return;
    }
    if(a.page==ChoosePiece){
        label(12,32,300,en::msg_promotion,.6f,green);
        int pieces[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
        for(int i=0;i<4;i++){
            auto b=ui::promotion(i);uiBox(b,a.setting==i?activePanel:panel);
            piece(b.x+5,b.y+12,60,p.task.game.current().side*pieces[i]);
        }
    }else if(a.page==Days){
        label(11,7,300,en::msg_daily_puzzle,.57f);
        for(int i=0;i<3;i++){
            ui::Box b{9,36+53*i,302,48};
            uiBox(b,p.menu==i?activePanel:panel);
            if(p.menu==i)rect(10,b.y+6,3,b.h-12,green);
            label(21,b.y+4,281,i==0?en::msg_lichess_official:i==1?en::msg_local_daily_puzzle:en::msg_refresh,.51f,i?white:green);
            label(21,b.y+24,281,i==0?dailyLabel(a):i==1?en::msg_offline_separate_streak:
                d.pending?en::msg_loading:d.offline?en::msg_offline_saved_puzzle_available:en::msg_a_or_tap_wait_2_min_between_checks,.4f,muted);
        }
    }else if(a.page==Results){
        label(12,7,300,en::msg_training_statistics,.56f);
        for(int i=0;i<2;++i){
            auto& dail=i?s.local:s.official;
            round(10,36+i*62,300,58,5,panel);
            label(20,40+i*62,280,i?en::msg_daily_puzzle_local:en::msg_daily_puzzle_lichess,.45f,green);
            label(20,59+i*62,280,n(dail.attempts)+en::msg_attempts_alt+n(dail.wins)+en::msg_wins,.42f);
            label(20,75+i*62,280,en::msg_streak_alt+n(dail.current(p.day))+"    Best streak "+n(dail.best),.4f,muted);
        }
        trainingButton(10,166,300,35,en::msg_training_progress,true);
    }else if(a.page==Summary){
        label(10,24,300,en::msg_marathon_over,.65f,green,true);
        label(10,72,300,n(p.score)+en::msg_solved_alt_alt,.68f,white,true);
        label(10,103,300,n(p.misses)+en::msg_mistakes_best+n(s.high),.47f,muted,true);
        trainingButton(100,160,210,41,en::msg_play_again,true);
    }else if(a.page==Themes){
        label(10,6,300,en::msg_theme_alt+n(p.theme/5+1)+" / "+n((motifCount+4)/5),.55f);
        for(int i=0;i<5;i++){
            int k=p.theme/5*5+i;
            if(k<motifCount)menuButton(rowBox(i),motifs[k],p.theme==k);
        }
        trainingButton(110,207,95,30,en::msg__back);
        trainingButton(209,207,106,30,en::msg_next_alt);
    }else{
        label(10,6,180,en::msg_tactics_training,.56f);
        label(200,9,109,en::msg_local_alt_alt_alt+n(s.rating),.42f,green,true);
        string captions[]={en::msg_matched_to_your_rating,en::msg_difficulty,en::msg_by_theme,en::msg_retry_mistakes,"7 classic puzzles"};
        for(int i=0;i<5;i++){
            auto b=rowBox(i);uiBox(b,p.menu==i?activePanel:panel);
            if(p.menu==i)rect(b.x+2,b.y+4,3,24,green);
            label(20,b.y+6,i==1?154:210,captions[i],.47f);
            string right=i==1?"< "+string(categories[p.band])+" >":i==3?n(s.failed):i==2?n(motifCount):">";
            label(i==1?176:232,b.y+7,i==1?129:72,right,.42f,green,true);
        }
    }
    trainingButton(6,206,96,31,en::msg_b_back);
    if(a.page==Themes&&!p.notice.empty())label(118,7,190,p.notice,.41f,0xffcb80,true);
    if(a.page!=Themes)label(107,211,205,p.notice.empty()?en::msg_a_select:p.notice,.4f,p.notice.empty()?muted:0xffc575,true);
}
