#pragma once
#include "session.hpp"
#include "../ui/layout.hpp"
namespace live {
enum Mode { Board,Options,Promote,Resign,Offer,Abort,Result };
struct TableUI {
    LocalTable provider;
    Controller controller;
    Mode mode=Board;
    Millis resultAt=0;
    int control=5,focus=52,selected=-1,choice=0;
    bool saved=false,saveError=false;
    void start(Millis now){
        provider.start(control,now);controller.begin(provider);
        resultAt=0;mode=Board;focus=52;selected=-1;choice=0;saved=saveError=false;
    }
    void tick(Millis now){
        controller.update(provider,now);
        if(controller.status!=Status::Finished||mode==Result)return;
        if(!resultAt){
            choice=0;selected=-1;
            if(!controller.view.outcome){mode=Result;return;}
            mode=Board;
            resultAt=now+premium::finalBoardMs;
        }
        if(now>=resultAt){resultAt=0;mode=Result;}
    }
    std::string claim;
    int rows()const{return mode==Options?4:mode==Result&&(!controller.view.outcome||!controller.view.game.cursor||saved)?1:2;}
    bool input(u32 down,u32 keys,touchPosition t,Millis now,premium::Library& lib){
        const auto& view=controller.view;
        bool touch=down&KEY_TOUCH,back=down&KEY_B;
        auto hit=[&](ui::Box b){return touch&&b.contains(t.px,t.py);};
        if(mode==Board){
            if(back&&selected>=0){selected=-1;return false;}
            if(back||(down&KEY_START)||hit(ui::localMenu)){mode=Options;claim=view.game.claimLabel();choice=0;return false;}
            if(controller.status!=Status::Playing)return false;
            int x=focus%8,y=focus/8;
            x=std::clamp(x+int(bool(keys&KEY_RIGHT))-int(bool(keys&KEY_LEFT)),0,7);
            y=std::clamp(y+int(bool(keys&KEY_DOWN))-int(bool(keys&KEY_UP)),0,7);
            focus=y*8+x;
            if(hit(ui::board))focus=(t.py-ui::board.y)/ui::touchSize*8+(t.px-ui::board.x)/ui::touchSize;
            else if(!(down&KEY_A))return false;
            const auto& p=view.game.current();
            if(p.board[focus]*p.side>0){selected=focus;return false;}
            if(selected<0)return false;
            for(auto move:p.legal(selected))if(move.to==focus){
                if(std::abs(p.board[selected])==chess::Pawn&&(focus<8||focus>=56)){mode=Promote;choice=0;return false;}
                controller.submit(provider,move,now);selected=-1;break;
            }
            return false;
        }
        if(mode==Promote){
            if(back||hit(ui::cancel)){mode=Board;selected=-1;return false;}
            if(keys&KEY_LEFT)choice=(choice+3)%4;
            if(keys&KEY_RIGHT)choice=(choice+1)%4;
            for(int i=0;i<4;i++)if(hit(ui::promotion(i))){choice=i;down|=KEY_A;}
            if(down&KEY_A){
                const int types[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
                controller.submit(provider,{selected,focus,types[choice]},now);mode=Board;selected=-1;
            }
            return false;
        }
        if(back||hit(ui::cancel)){
            if(mode==Result)return true;
            mode=Board;choice=0;return false;
        }
        int count=rows();
        if(keys&KEY_UP)choice=(choice+count-1)%count;
        if(keys&KEY_DOWN)choice=(choice+1)%count;
        for(int i=0;i<count;i++)if(hit(ui::option(i))){choice=i;down|=KEY_A;}
        if(!(down&KEY_A))return false;
        int i=choice;choice=0;
        if(mode==Result){
            if(!i)return true;
            saved=archive(view,control,lib);saveError=!saved;return false;
        }
        if(mode==Options){
            if(!i)mode=Board;
            else if(i==1&&!claim.empty()&&controller.status==Status::Playing&&!view.game.claimLabel().empty()){
                provider.poll(now);provider.finish(End::Draw,3);mode=Board;
            }
            else if(i==3)mode=Abort;
            else if(controller.status==Status::Playing)mode=i==1?Offer:Resign;
        }else{
            if(i==1){
                if(mode==Abort)provider.finish(End::Aborted,0);
                if(mode==Resign)provider.finish(End::Resigned,view.game.current().side==1?2:1);
                if(mode==Offer)provider.finish(End::Draw,3);
                controller.reconnect(now);
            }
            mode=Board;selected=-1;
        }
        return false;
    }
};
}
