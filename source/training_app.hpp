#include "edition.hpp"
#pragma once
#include "analysis.hpp"
#include "ui/layout.hpp"

namespace training {
enum Screen { PuzzleList=40, OpeningList, Lesson, Board, Solution, Statistics, Analysis, Promotion };
struct Session {
    Progress progress;
    Analyzer analyzer;
    chess::Game lesson;
    int practiceSide=0; // 0 = both, 1 = white, 2 = black
    bool opening=false, assisted=false, failedSave=false;
    int index=0, focus=52, selected=-1, hintFrom=-1, promotionTo=-1;
    int analysisReturn=0;
    bool reviewQueued=false, showLegend=false;
    u64 replyAt=0;
    std::string feedback, analysisNotice;
    const std::string path;
    explicit Session(std::string file=C3_ROOT "/training.txt"):path(std::move(file)){}

    int level=0;
    int puzzleTotal()const{

        if(!level)return int(puzzleCount);
        return std::count_if(std::begin(puzzles),std::end(puzzles),[&](const Puzzle& p){return p.difficulty+1==level;});
    }
    int total()const{return opening?int(openingCount):puzzleTotal();}
    int itemAt(int row)const{
        if(opening||!level)return row;
        for(int i=0;i<int(puzzleCount);++i)if(puzzles[i].difficulty+1==level&&row--==0)return i;
        return 0;
    }
    int listRow()const{for(int i=0;i<total();++i)if(itemAt(i)==index)return i;return 0;}
    bool finished()const{return lesson.cursor==lesson.moves.size();}
    bool flipped()const{return opening?practiceSide==2:!lesson.positions.empty()&&lesson.positions.front().side==-1;}
    int screenSquare(int x,int y)const{return flipped()?63-(y*8+x):y*8+x;}
    bool boardVisible(int page)const{
        return page==Board||page==Lesson||page==Solution||page==Promotion||(page==Analysis&&analysisReturn==Board);
    }
    const char* title()const{return opening?openings[index].name:puzzles[index].name;}
    const char* line()const{return opening?openings[index].line:puzzles[index].line;}
    int listPage()const{return opening?OpeningList:PuzzleList;}
    void save(){
        mkdir("sdmc:/3ds",0777);mkdir(C3_ROOT,0777);
        failedSave=!progress.save(path);
    }
    template<class App> void openList(App& app,bool studyOpening){
        opening=studyOpening;
        app.go(listPage());
    }
    template<class App> void loadLesson(App& app,int item,int destination){
        index=item;
        if(!loadLine(opening?chess::initialFen:puzzles[index].fen,line(),lesson)){
            feedback="Cannot load this exercise";app.go(listPage());return;
        }
        selected=hintFrom=promotionTo=-1;
        focus=screenSquare(4,6);
        replyAt=0;assisted=false;feedback.clear();
        if(opening&&practiceSide==2&&destination==Board)replyAt=osGetTime()+320;
        app.go(destination);
    }
    void complete(){
        feedback=assisted?"Practice complete":"Complete";
        if(opening){
            if(!progress.opening[index]||failedSave){progress.opening[index]=1;save();}
        }else if(!assisted&&(progress.puzzle[index]!=Solved||failedSave)){
            progress.puzzle[index]=Solved;save();
        }
    }
    void attempt(chess::Move move){
        if(!opening&&(progress.puzzle[index]==Unseen||failedSave)){
            if(progress.puzzle[index]==Unseen)progress.puzzle[index]=Attempted;
            save();
        }
        auto expected=lesson.positions[lesson.cursor+1].last;
        if(!sameMove(move,expected)){
            // Accept alternative mates on the final ply.
            auto after=lesson.current();after.apply(move);
            if(!opening&&puzzles[index].goal==Mate&&lesson.cursor+1==lesson.moves.size()&&checkmate(after)){
                lesson.play(move);
                complete();return;
            }
            feedback=opening?"Try the move in the line":"Try another move";
            return;
        }
        lesson.cursor++;
        hintFrom=-1;
        if(finished()){complete();return;}
        feedback.clear();
        if(!opening||practiceSide)replyAt=osGetTime()+280;
    }
    void tick(int page){
        analyzer.poll();
        if(page!=Board||!replyAt||osGetTime()<replyAt)return;
        replyAt=0;lesson.cursor++;
        if(finished())complete();
    }
    template<class App> bool allowed(const App& app)const{
        return !app.li.restricted()&&app.replaying&&!app.reviewLive&&!app.chosen.meta.active&&app.chosen.meta.outcome!=0;
    }
    template<class App> void openAnalysis(App& app){
        if(app.page!=Board&&!allowed(app))return;
        showLegend=false;
        analysisReturn=app.page;analysisNotice.clear();
        analyzer.cancel();reviewQueued=true;app.replayAuto=false;app.go(Analysis);
    }
    static bool bookMove(const chess::Game& replay){
        if(!replay.cursor||replay.cursor>replay.moves.size())return false;
        const auto& initial=replay.positions.front();
        chess::Position standard;
        if(initial.side!=standard.side||initial.board!=standard.board||initial.rights!=standard.rights||initial.ep>=0)
            return false;
        for(const auto& opening:openings){
            std::istringstream line(opening.line);
            size_t i=0;
            for(std::string san;i<replay.cursor&&line>>san&&san==replay.moves[i];i++){}
            if(i==replay.cursor)return true;
        }
        return false;
    }
    void startAnalysis(const chess::Game& replay){
        analysisNotice.clear();
        const auto& game=analysisReturn==Board?lesson:replay;
        // The cursor counts completed plies. Compare the last move from its
        // parent position with history ending immediately before that parent.
        bool review=analysisReturn!=Board&&game.cursor>0;
        size_t rewind=review?1:0;
        auto move=review?game.current().last:chess::Move{};
        if(!analyzer.start(game.positions[game.cursor-rewind],move,review&&bookMove(game),&game,rewind))
            analysisNotice="Cannot start analysis";
    }
    void launchQueuedReview(int page,const chess::Game& replay){
        if(page!=Analysis||!reviewQueued||analyzer.busy())return;
        reviewQueued=false;startAnalysis(replay);
    }
    template<class App> void input(App& app,u32 down,u32 keys,touchPosition t){
        bool touch=down&KEY_TOUCH;
        bool footer=touch&&t.py>=216;
        bool back=(down&KEY_B)||(footer&&t.px<102);
        int page=app.page;
        auto hit=[&](int x,int y,int w,int h){
            return touch&&t.px>=x&&t.px<x+w&&t.py>=y&&t.py<y+h;
        };
        if(page==Analysis){
            if(showLegend){
                if(back||touch||(down&(KEY_X|KEY_A)))showLegend=false;
                return;
            }
            if(analysisReturn!=Board&&((down&KEY_X)||hit(12,44,138,39)||hit(264,40,48,42))){
                showLegend=true;
                return;
            }
            if(back){reviewQueued=false;analyzer.cancel();app.go(analysisReturn);return;}
            if(analysisReturn!=Board){
                int delta=0;
                if((keys&(KEY_L|KEY_LEFT))||hit(112,216,90,24))delta=-1;
                if((keys&(KEY_R|KEY_RIGHT))||hit(208,216,100,24))delta=1;
                if(delta){
                    auto old=app.replay.cursor;app.step(delta);
                    if(old!=app.replay.cursor){
                        analyzer.cancel();analysisNotice.clear();reviewQueued=true;
                    }
                    return;
                }
            }
            if((down&KEY_A)||hit(12,181,296,29)){
                if(analyzer.busy()||reviewQueued){
                    reviewQueued=false;analyzer.cancel();analysisNotice="Cancelled";
                }else{analysisNotice.clear();reviewQueued=true;}
            }
            return;
        }
        if(page==Statistics){if(back)app.openHub(app.nav);return;}
        if(page==PuzzleList||page==OpeningList){
            if(back){app.openHub(app.nav);return;}
            int count=total();
            if(keys&KEY_UP)app.setting=(app.setting+count-1)%count;
            if(keys&KEY_DOWN)app.setting=(app.setting+1)%count;
            if(opening&&((keys&(KEY_L|KEY_R|KEY_LEFT|KEY_RIGHT))||hit(172,38,144,26)))
                app.setting=(app.setting+7)%count;
            int first=app.setting/7*7;
            for(int i=first;i<std::min(count,first+7);i++)if(touch&&ui::lesson(i-first).contains(t.px,t.py)){app.setting=i;down|=KEY_A;}
            if(down&KEY_A)loadLesson(app,itemAt(app.setting),Lesson);
            return;
        }
        if(page==Lesson||page==Solution){
            if(back){app.go(page==Lesson?listPage():Board);if(page==Lesson)app.setting=listRow();return;}
            if(page==Lesson&&opening&&((down&KEY_X)||hit(12,145,296,28))){
                practiceSide=(practiceSide+1)%3;focus=screenSquare(4,6);return;
            }
            if(down&KEY_A||hit(12,174,296,34)){
                if(page==Lesson&&opening&&practiceSide==2)replyAt=osGetTime()+320;
                app.go(Board);
            }
            return;
        }
        if(page==Promotion){
            if(back){app.go(Board);return;}
            const int types[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
            if(keys&KEY_LEFT)app.setting=(app.setting+3)%4;
            if(keys&KEY_RIGHT)app.setting=(app.setting+1)%4;
            for(int i=0;i<4;i++)if(touch&&ui::promotion(i).contains(t.px,t.py)){app.setting=i;down|=KEY_A;}
            if(down&KEY_A){
                chess::Move move{selected,promotionTo,types[app.setting]};
                selected=-1;app.go(Board);attempt(move);
            }
            return;
        }
        if(page!=Board)return;
        if((down&KEY_START)||hit(0,0,40,44)){app.go(listPage());app.setting=listRow();return;}
        if((down&KEY_Y)||hit(280,54,40,43)){loadLesson(app,index,Board);return;}
        if((down&KEY_R)||hit(280,105,40,43)){loadLesson(app,itemAt((listRow()+1)%total()),Lesson);return;}
        if((down&KEY_L)||hit(280,156,40,43)){openAnalysis(app);return;}
        if((down&KEY_X)||hit(0,102,40,43)){
            if(!opening&&!finished()){
                assisted=true;
                if(progress.puzzle[index]==Unseen){progress.puzzle[index]=Attempted;save();}
            }
            app.go(Solution);return;
        }
        if((down&KEY_SELECT)||hit(0,53,40,43)){
            if(!replyAt&&!finished()){
                hintFrom=lesson.positions[lesson.cursor+1].last.from;
                feedback=opening?lesson.moves[lesson.cursor]:"Hint shown";
            }
            return;
        }
        if(down&KEY_B){
            if(selected!=-1)selected=-1;
            else{app.go(listPage());app.setting=listRow();}
            return;
        }
        if(replyAt||finished())return;
        int view=flipped()?63-focus:focus;
        int x=view%8,y=view/8;
        if(keys&KEY_LEFT)x=std::max(0,x-1);
        if(keys&KEY_RIGHT)x=std::min(7,x+1);
        if(keys&KEY_UP)y=std::max(0,y-1);
        if(keys&KEY_DOWN)y=std::min(7,y+1);
        if(hit(40,0,240,240)){x=(t.px-40)/30;y=t.py/30;down|=KEY_A;}
        focus=screenSquare(x,y);
        if(!(down&KEY_A))return;
        auto& p=lesson.current();
        if(p.board[focus]*p.side>0){selected=focus;return;}
        if(selected<0)return;
        for(auto move:p.legal(selected)){
            if(move.to!=focus)continue;
            if(promotes(p,move)){promotionTo=focus;app.go(Promotion);return;}
            selected=-1;attempt(move);return;
        }
        feedback="Choose a legal move";
    }
};
}
