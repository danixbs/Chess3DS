#include "english.hpp"
#pragma once
#include <cctype>
std::string shortLabel(const std::string& s,size_t max=21){
    if(s.size()<=max)return s;
    size_t n=max;while(n&&((unsigned char)s[n]&0xc0)==0x80)n--;
    return s.substr(0,n)+"...";
}
std::string initials(const std::string& s){
    auto letter=[&](size_t i){
        if(i>=s.size())return std::string{};
        unsigned char c=s[i];
        if(c<128)return std::isalnum(c)?std::string(1,char(std::toupper(c))):std::string{};
        size_t n=c>=0xf0?4:c>=0xe0?3:c>=0xc0?2:0;
        if(!n||i+n>s.size())return std::string{};
        for(size_t j=1;j<n;j++)if(((unsigned char)s[i+j]&0xc0)!=0x80)return std::string{};
        return s.substr(i,n);
    };
    std::string first,second;
    for(size_t i=0;i<s.size();i++)if(i==0||s[i-1]==' '){
        auto ch=letter(i);if(ch.empty())continue;
        if(first.empty())first=ch;else{second=ch;break;}
    }
    if(first.empty())return "P";
    if(second.empty())second=letter(first.size());
    return first+second;
}
void menuButton(ui::Box b,const std::string& label,bool selected,bool primary=false){
    round(b.x,b.y,b.w,b.h,ui::corner,primary?(selected?pressed:primaryActive):(selected?activePanel:panel));
    if(selected&&!primary)rect(b.x+5,b.y+5,3,b.h-10,green);
    fitText(b.x+16,b.y+(b.h-18)/2,b.w-24,.54f,selected||primary?white:muted,label);
}
void menuButton(int y,int h,const std::string& label,bool selected,bool primary=false){
    menuButton({12,y,296,h},label,selected,primary);
}
void backFooter(){
    auto b=ui::footer;round(b.x,b.y,b.w,b.h,5,panel);ui::icon(ui::Back,b.x+6,b.y+3,16);txt(b.x+29,b.y+2,.48f,white,"Back");
    txt(179,219,.43f,muted,"A  Select");
}
std::string outcomeName(int o){return o==1?"White wins":o==2?"Black wins":o==3?"Draw":"Unknown result";}
std::string libraryResult(const premium::LibraryMeta& m){
    if(m.active)return "Playing";
    if(m.source==premium::Source::External&&!m.outcome)return "No result";
    return outcomeName(m.outcome);
}
// Measure with the native font so narrow numeric columns and long usernames
// stay inside their touch targets.
void fitText(int x,int y,int width,float scale,int color,const std::string& value,bool center){
    C2D_Text text;
    C2D_TextParse(&text,tb,value.c_str());C2D_TextOptimize(&text);
    float w=0;C2D_TextGetDimensions(&text,scale,scale,&w,nullptr);
    if(w>width){scale*=width/w;w=width;}
    C2D_DrawText(&text,C2D_WithColor,center?x+(width-w)*.5f:x,y,0,scale,scale,rgb(color));
}




#include "training_ui.hpp"
#include "hub_ui.hpp"
#include "tactics_ui.hpp"
#include "ui/table.hpp"
#include "ui/bots.hpp"
#include "ui/lichess.hpp"
void bottomScreen(const App& a){
    if(a.page==services::page){serviceBottom(a);return;}
    if(a.page==lichess::Session::page){liui::bottom(a);return;}
    if(a.page==App::Table){tableScreen(a);return;}
    if(a.page==App::Info){infoScreen(a);return;}
    if(a.page==App::ConfirmRestart){
        txt(14,26,titleFont,white,"Restart this game?");
        txt(14,49,detailFont,warning,"Current moves will be lost.");
        actionCard(ui::option(1),ui::Back,"Cancel","",a.setting==0);
        actionCard(ui::option(2),ui::Play,"Restart game","",a.setting==1);return;
    }
    if(a.page==6){botPicker(a);return;}
    if(a.page>=tactics::Options){tacticsBottom(a);return;}
    if(a.page==0){hubScreen(a);return;}
    if(a.page==1){
        rect(0,0,320,240,navBg);
        const auto& g=a.boardGame();const auto& p=g.current();
        const bool checked=a.boardCacheCheck(p);
        const bool animating=a.animation()<1;
        for(int y=0;y<8;y++)for(int x=0;x<8;x++){
            constexpr int z=ui::touchSize;
            int sq=a.screenSquare(x,y),xx=ui::board.x+z*x,yy=ui::board.y+z*y;
            int col=((x+y)&1)?(a.theme?teal:dark):light;
            if(sq==p.last.from)col=pastTile;
            if(sq==p.last.to)col=lastTile;
            bool kingInCheck=checked&&p.board[sq]==p.side*chess::King;
            if(kingInCheck)col=checkTile;
            if(sq==a.selected&&!a.replaying&&!kingInCheck)col=selection;
            rect(xx,yy,z,z,col);
            if(!a.replaying&&(a.premove.from==sq||a.premove.to==sq))frame(xx+1,yy+1,z-2,0x569ce8,3);
            if(p.board[sq]&&!(a.drag.dragging&&a.drag.origin==sq)&&!(animating&&sq==a.animationMove.to))piece(xx+1,yy+1,z-2,p.board[sq]);
            if(!a.replaying&&a.hints&&a.selected>=0&&std::any_of(a.targets.begin(),a.targets.end(),[&](chess::Move m){return m.to==sq;}))
                squareHint(xx,yy,z,p.board[sq]!=0);
            if(kingInCheck)frame(xx+1,yy+1,z-2,checkOutline,2);
            else if(sq==a.selected&&!a.replaying)frame(xx,yy,z,hintBorder);
            else if(sq==a.focus&&!a.replaying)frame(xx,yy,z,green,1);
        }
        movingPiece(a,ui::board.x,ui::board.y,ui::touchSize);
        auto side=[&](int i,const std::string& label,bool accent=false){
            auto b=ui::sideButton(i);uiBox(b,accent?primaryActive:panel);
            fitText(b.x+2,b.y+(b.h-17)/2,b.w-4,.44f,white,label,true);
        };
        side(0,a.replaying?"Back":"Menu");side(1,"Prev");
        if(a.replaying){
            side(2,"Next");side(3,a.replayAuto?"Pause":"Run");side(4,"First");side(5,"Last");side(6,"List");
            if(a.trainer.allowed(a))side(7,"Eval",true);
        }else{
            side(3,a.result.empty()?"Undo":"Home",!a.result.empty());
            fitText(281,75,38,.44f,green,"Move",true);fitText(281,93,38,.52f,white,std::to_string(g.moveNumber(g.cursor)),true);
            if(!a.result.empty())fitText(281,119,38,.44f,warning,"End",true);
            else if(a.timed()){
                fitText(281,119,38,.43f,green,"Time",true);fitText(281,135,38,.45f,a.clock.remaining[p.side==1?0:1]<=10000?lowTime:white,clockText(a.clock.remaining[p.side==1?0:1]),true);
            }
        }
        return;
    }
    rect(0,0,320,240,bg);
    if(a.page==training::Board){trainingScreen(a);return;}
    logo(12,9,27);
    txt(46,8,.75f,white,C3_APP);



    if(a.saveError||a.settingsError)txt(179,28,.42f,0xffbb75,"Save failed");
    rect(12,42,296,1,edge);
    if(a.page>=training::PuzzleList){trainingScreen(a);return;}



    if(a.page==15){
        fitText(14,44,167,.58f,green,a.result.empty()?"Game paused":a.result);
        if(!a.drawClaim.empty())menuButton(ui::entry(15,6),a.drawClaim,6==a.setting);
        else if(a.result.empty())fitText(186,47,120,.43f,muted,"START  Resume",true);
        if(!a.result.empty())fitText(183,46,124,detailFont,muted,
            a.timedOut?"Time expired":a.result=="Draw"?"Draw":"Checkmate",true);
        const char* labels[]={a.result.empty()?"Resume":"View final board",a.result.empty()?"Undo move":"My games","New game setup","Restart game","Home","Settings"};
        for(int i=0;i<6;i++)menuButton(ui::entry(a.page,i),labels[i],i==a.setting,i==0);
        return;
    }
    if(a.page==27||a.page==28){
        const char* filters[]={"My Wins","My Losses","Draws","Games vs Computer","Imported Games"};
        const char* storage[]={"Edit player name","Save profile and settings"};
        txt(14,46,.55f,green,a.page==27?"Game Filters":"Profile and storage");
        for(int i=0;i<(a.page==27?5:2);i++)
            menuButton(ui::entry(a.page,i),a.page==27?filters[i]:storage[i],a.setting==i);
        backFooter();return;
    }
    if(a.page==16){
        const auto& r=a.chosen.meta;
        txt(14,46,.6f,green,"Game details");
        txt(16,65,.48f,white,"White  "+shortLabel(r.white,28));
        txt(16,82,.48f,white,"Black   "+shortLabel(r.black,28));
        txt(16,99,.45f,muted,r.date+"  /  "+App::timeLabel(r));
        txt(16,115,.45f,muted,r.source==premium::Source::Lichess?"Lichess":
            (r.level>=0?std::string(App::levelName(r.level)):"Unknown level")+"  /  "+timeText(r.duration));
        txt(16,130,.48f,green,libraryResult(r)+"  /  "+std::to_string((r.plies+1)/2)+" moves");
        menuButton(ui::entry(a.page,0),"View move list",a.setting==0);
        menuButton(ui::entry(a.page,1),"Game actions",a.setting==1,true);backFooter();return;
    }
    if(a.page==21){
        txt(14,46,.6f,green,a.nav==6?"Game Analysis":"My Games");
        const char* filters[]={"All Games","My Wins","My Losses","Draws","Games vs Computer","Imported Games","Completed games"};
        fitText(151,47,155,detailFont,muted,filters[int(a.filter)],true);
        if(a.entries.empty())txt(16,100,.55f,muted,a.nav==6?"No completed games to analyze":"No games in this category");
        for(size_t i=0;i<a.entries.size();i++){
            const auto& r=a.entries[i];auto b=ui::entry(a.page,i);int y=b.y;
            round(b.x,y,b.w,b.h,5,int(i)==a.libraryIndex?activePanel:panel);
            if(int(i)==a.libraryIndex)rect(b.x+2,y+5,3,b.h-10,tabAccent);
            fitText(22,y,205,listFont,white,shortLabel(r.white,16)+" / "+shortLabel(r.black,16));
            fitText(230,y+1,72,listDetail,green,libraryResult(r),true);
            std::string source=r.level>=0?App::levelName(r.level):
                r.source==premium::Source::Lichess?"Lichess":"Imported";
            fitText(22,y+15,277,listDetail,muted,r.date+"   /   "+source+"   /   "+App::timeLabel(r)+
                "   /   "+std::to_string((r.plies+1)/2)+" moves");
        }
        const char* buttons[]={"Back","< Prev","Next >","Import"};
        for(int i=0;i<(a.nav==6?3:4);i++){
            auto b=ui::libraryBar(i);
            bool enabled=i==1?a.hasPrevious:i==2?a.moreGames:true;
            uiBox(b,i==3?primaryActive:enabled?panel:navBg);
            fitText(b.x+3,b.y+4,b.w-6,detailFont,enabled?white:muted,buttons[i],true);
        }
        return;
    }
    if(a.page==22){
        txt(14,46,.6f,green,"Game actions");
        const char* labels[]={"Replay Game","Continue Game","Export PGN","Delete Game"};
        for(int i=0;i<4;i++)menuButton(ui::entry(a.page,i),labels[i],i==a.detailAction,i==0);
        backFooter();return;
    }
    if(a.page==23){
        txt(14,45,.55f,green,"PGN file browser");
        txt(16,62,.42f,muted,"< "+shortLabel(a.browserPath,37));
        if(a.files.empty())txt(16,104,.5f,muted,"No folders or PGN files");
        for(size_t i=0;i<a.files.size();i++){
            int y=80+int(i)*32;const auto& f=a.files[i];
            menuButton({12,y,296,29},(f.directory?"[Dir] ":"[PGN] ")+shortLabel(f.name,34),int(i)==a.fileIndex);
        }
        const char* labels[]={"Back","< Prev","Next >","Up dir"};
        int xs[]={2,80,150,220},ws[]={76,68,68,98};
        for(int i=0;i<4;i++){round(xs[i],216,ws[i],23,4,panel);txt(xs[i]+8,217,.46f,white,labels[i]);}
        return;
    }
    if(a.page==24){
        txt(14,46,.6f,green,"PGN import");
        if(a.importStage){
            txt(16,85,.52f,white,a.importStage==1?"Validating file...":"Saving games...");
            txt(16,110,.48f,muted,std::to_string(a.importStage==1?a.validatedCount:a.importCount)+" games");
        }else txt(16,85,.48f,white,shortLabel(a.notice,43));
        backFooter();return;
    }
    if(a.page==25){
        txt(14,46,.6f,green,"Delete game?");
        txt(16,82,.5f,white,"This removes the saved game.");
        menuButton({12,130,296,44},"Confirm deletion",true);
        backFooter();return;
    }
    if(a.page==26){
        txt(14,46,.6f,green,"Library");
        fitText(16,85,288,.47f,white,shortLabel(a.notice,43));
        if(a.notice.size()>43)fitText(16,106,288,.45f,muted,a.notice.substr(43));
        backFooter();return;
    }
    if(a.page==9){
        txt(14,46,.6f,green,"Move list");
        for(int i=0;i<7&&a.moveOffset+i<(int)a.replay.moves.size();i++){
            int n=a.moveOffset+i;
            if(n+1==int(a.replay.cursor))round(12,70+i*20,296,20,4,activePanel);
            txt(18,70+i*20,.5f,white,std::to_string(a.replay.moveNumber(n))+
                (a.replay.whiteMove(n)?". ":"... ")+a.replay.moves[n]);
        }
        auto b=ui::footer;round(b.x,b.y,b.w,b.h,5,panel);ui::icon(ui::Back,b.x+6,b.y+3,16);txt(b.x+29,b.y+2,.48f,white,"Back");
        round(110,216,90,23,5,primaryActive);txt(120,217,.48f,white,"Replay");
        round(205,216,49,23,5,panel);round(259,216,49,23,5,panel);
        txt(222,217,.48f,white,"<");txt(276,217,.48f,white,">");return;
    }
    if(a.page==19){
        txt(14,46,.6f,green,"Game History");
        txt(16,87,.55f,white,a.replayLoadFailed?"Unable to read move":"Preparing replay...");
        if(!a.replayLoadFailed)
            txt(16,112,.48f,muted,std::to_string(a.previewLoading?a.previewIndex:a.replayLoadIndex)+" / "+
                std::to_string(a.chosen.moves.size()));
        backFooter();return;
    }
    if(a.page==18){
        txt(14,44,.53f,green,"Results by opponent");
        for(int i=0;i<8;++i){
            int x=10+153*(i%2),y=64+27*(i/2);
            round(x,y,146,24,4,panel);
            fitText(x+5,y+4,44,.44f,engine::profiles[i].color,engine::profiles[i].name);
            fitText(x+52,y+4,90,.41f,white,botRecord(a,i),true);
        }
        txt(14,173,.41f,muted,"Previous levels   W / D / L / Total");
        for(int i=0;i<4;i++){
            int x=12+151*(i%2),y=188+13*(i/2);
            fitText(x,y,144,.36f,white,std::string(App::levelName(i))+"  "+std::to_string(a.stats.levelWins[i])+" / "+
                std::to_string(a.stats.levelDraws[i])+" / "+std::to_string(a.stats.levelLosses[i])+" / "+
                std::to_string(a.stats.levelPlayed[i]));
        }
        backFooter();return;
    }
    if(a.page==10){
        txt(14,46,.6f,green,"Promote pawn");
        const int pieces[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
        for(int i=0;i<4;i++){
            auto b=ui::promotion(i);round(b.x,b.y,b.w,b.h,7,i==a.promotionChoice?primaryActive:panel);
            piece(b.x+6,b.y+4,58,a.humanSide*pieces[i]);
            constexpr const char* names[]={"Queen","Rook","Bishop","Knight"};
            fitText(b.x+2,b.y+68,b.w-4,detailFont,white,names[i],true);
        }
        backFooter();return;
    }
    if(a.page==13){
        txt(14,44,.57f,green,"Time Control");
        for(int i=0;i<premium::controlCount;i++){
            auto b=ui::entry(a.page,i);
            menuButton(b,App::controlName(i),i==a.setting);
            if(i==a.control)circle(b.x+b.w-15,b.y+16,4,green);
        }
        backFooter();return;
    }
    if(a.page==7){
        txt(14,46,.6f,green,"Choose Color");
        for(int i=0;i<3;i++){
            menuButton(ui::entry(a.page,i),App::colorName(i),i==a.setting);
        }
        backFooter();return;
    }
    if(a.page==14){
        const char* names[]={"Sound","Volume","Chess sounds","Menu sounds","Time warnings","Play test tone"};
        const auto& audio=a.audio;
        const char* vals[]={audio.enabled?"On":"Off","",audio.chessSounds?"On":"Off",
                            audio.menu?"On":"Off",audio.warnings?"On":"Off",audio.ready?"Play":"Unavailable"};
        for(int i=0;i<6;i++){
            auto b=ui::soundRow(i);
            uiBox(b,i==a.setting?activePanel:panel);
            fitText(b.x+12,b.y+2,126,.49f,white,names[i]);
            if(i!=1)fitText(231,b.y+2,66,.45f,audio.ready||i!=5?green:warning,vals[i],true);
            else{
                const auto slider=ui::volumeTouch;
                round(slider.x,b.y+9,slider.w,5,2,edge);
                if(audio.volume)rect(slider.x,b.y+9,std::max(1,slider.w*audio.volume/100),5,green);
                fitText(263,b.y+2,38,.44f,white,std::to_string(audio.volume)+"%",true);
            }
        }
        if(!audio.ready){
            char reason[32];
            snprintf(reason,sizeof(reason),"Audio error %08lX",(unsigned long)audio.initResult);
            fitText(110,217,198,.43f,warning,reason);
            auto b=ui::footer;uiBox(b,panel);ui::icon(ui::Back,b.x+6,b.y+3,16);txt(b.x+29,b.y+2,.48f,white,"Back");
        }else backFooter();
        return;
    }
    if(a.page==5){
        txt(14,46,.6f,green,"Board preferences");
        const char* names[]={"Coordinates","Legal moves","Flip board","Board theme"};
        std::string vals[]={a.coords?"On":"Off",a.hints?"On":"Off",a.flipped?"On":"Off",art::cool?(a.theme?"Walnut":"Sand"):(a.theme?"Teal":"Green")};
        for(int i=0;i<4;i++){actionCard(ui::entry(a.page,i),i==0?ui::History:i==1?ui::Search:i==2?ui::Back:ui::Play,names[i],vals[i],i==a.setting);}
        backFooter();
    }
}
