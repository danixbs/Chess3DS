#include "english.hpp"
#pragma once
void uiBox(ui::Box b,int color){round(b.x,b.y,b.w,b.h,ui::corner,color);}
void actionCard(ui::Box b,ui::Icon symbol,const std::string& title,const std::string& value,bool selected,bool primary=false){
    int fill=primary?(selected?green:primaryFill):(selected?activePanel:panel);
    int color=primary&&selected?ink:white;
    uiBox(b,fill);
    if(selected&&!primary)round(b.x+2,b.y+6,4,b.h-12,2,tabAccent);
    int mid=b.y+b.h/2;
    int size=b.h>=44?32:ui::iconSize;
    if(primary&&selected)round(b.x+6,mid-size/2-2,size+4,size+4,7,navBg);
    ui::icon(symbol,b.x+8,mid-size/2,size);
    int x=b.x+49;
    fitText(x,mid-10,value.empty()?b.w-56:b.w-160,cardFont,color,title);
    if(!value.empty())fitText(b.x+b.w-113,mid-8,105,detailFont,primary&&selected?ink:selected?white:muted,value,true);
}
std::string valueFor(const App& a,const ui::Card& c){
    switch(c.action){
        case ui::Computer:return a.li.enabled?"Online / offline":"Offline game";
        case ui::Palette:case ui::Appearance:return art::cool?en::classic:en::greenTheme;



        case ui::Live:if(a.li.enabled)return !a.li.games.empty()?en::msg_resume:a.li.connected()?"Lichess":en::msg_sign_in;return c.subtitle;
        case ui::Public:if(a.li.enabled)return a.li.connected()?a.li.me.name:en::msg_find_player;return c.subtitle;
        case ui::ThinkTime:return a.bot.extended?"Extended":"Normal";
        case ui::Level:return engine::profiles[a.bot.level].name;
        case ui::Side:return App::colorName(a.colorChoice);
        case ui::Time:return App::controlName(a.control);
        case ui::LocalStart:if(a.web.client.busy()||a.trainer.analyzer.busy())return "Please wait";return c.subtitle;
        case ui::LocalTime:return App::controlName(a.table.control);
        case ui::PickLevel:return a.trainer.level?training::difficulties[a.trainer.level-1]:"All levels";
        case ui::OpenPuzzles:return std::to_string(a.trainer.puzzleTotal())+" puzzles";
        case ui::Personal:return shortLabel(a.player.name,13);



        case ui::About:return C3_VERSION;
        default:return c.subtitle;
    }
}
void puzzleHome(const App& a);
void hubScreen(const App& a){
    if(a.nav==hub::Puzzles){puzzleHome(a);}else{
    rect(0,0,320,240,bg);
    if(hub::root(a.nav)!=a.nav){
        uiBox(ui::back,panel);ui::icon(ui::Back,ui::back.x+6,ui::back.y+4);
        fitText(49,7,160,titleFont,white,hub::names[a.nav]);
    }else if(a.nav==hub::Home){
        round(9,5,28,28,7,activePanel);
        fitText(10,9,26,.51f,green,initials(a.player.name),true);
        fitText(44,7,156,titleFont,white,shortLabel(a.player.name,18));
    }else fitText(11,7,181,titleFont,white,hub::names[a.nav]);
    if(a.saveError||a.settingsError)fitText(206,10,106,.44f,errorRed,"Save failed",true);
    else if(a.nav==hub::Training&&a.li.enabled){
        round(181,4,129,25,5,primaryFill);fitText(183,7,125,.48f,white,"X   /   Studies",true);
    }



    else if(a.nav==hub::ProfilePage)fitText(188,10,124,detailFont,green,std::to_string(a.stats.games)+" games",true);
    else{
        bool lab=a.nav==hub::TestSetup;
        circle(233,18,3,lab?warning:muted);
        fitText(242,9,70,.46f,lab?warning:muted,lab?"Local only":a.li.enabled?"Lichess":"Offline");
    }
    auto cards=a.cards();
    for(int i=0;i<cards.count;i++){
        auto c=cards.data[i];
        bool primary=c.action==ui::Start||c.action==ui::LocalStart||
            (i==0&&(a.nav==hub::Home||a.nav==hub::Puzzles));
        const char* title=!a.li.enabled&&c.action==ui::Live?"Public games":a.li.enabled&&c.action==ui::Archive?"Lichess games":a.li.enabled&&c.action==ui::Public?"Lichess":c.action==ui::Resume&&!a.result.empty()?"View game":c.title;
        actionCard(ui::card(i,cards.count),c.icon,title,valueFor(a,c),a.menu==i,primary);
    }
    }
    rect(0,ui::tabY,320,240-ui::tabY,navBg);
    constexpr ui::Icon tabs[]={ui::Play,ui::Puzzle,ui::Learn,ui::History,ui::More};
    for(int i=0;i<hub::count;i++){
        auto b=ui::tab(i);int id=hub::order[i];bool active=i==hub::slot(a.nav);
        if(active){
            round(b.x+2,b.y+1,b.w-4,b.h-2,ui::corner,activePanel);
            rect(b.x+12,b.y,b.w-24,3,tabAccent);
        }
        ui::icon(tabs[id==hub::Home?0:id==hub::Puzzles?1:id==hub::Training?2:id==hub::Games?3:4],
            b.x+(b.w-ui::tabIcon)/2,b.y+4,ui::tabIcon);
        fitText(b.x+2,b.y+26,b.w-4,tabFont,active?tabAccent:muted,hub::names[id],true);
    }
}
void infoScreen(const App& a){
    (void)a;
    ui::icon(ui::Play,14,12,32);
    fitText(56,15,250,.63f,white,C3_APP "   " C3_VERSION);
    const char* about[]={C3_EDITION,en::independent,

        "Lichess games via the Board API.",



        "L / R change tabs. START opens options.","GPL-3.0-or-later    /    Stockfish 8"};
    for(int i=0;i<5;i++)fitText(15,57+i*26,290,.49f,i==0?green:muted,about[i]);
    actionCard(ui::cancel,ui::Back,"Back","",true);
}
