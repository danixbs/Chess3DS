#pragma once
// Included by liui, after the common board and label renderers.
inline bool publicTop(const App& a){
    auto& l=a.li;auto& t=l.eventsData;
    if(l.screen==Spectate){
        if(t.received)board(a,ui::topX,ui::topY,ui::topSize);
        else label(84,101,232,l.notice,.51f,white,true);
        for(int i=0;i<2;++i){
            int x=i?322:6;
            piece(x+18,60,32,(i?-1:1)*chess::King);
            label(x,100,70,i?"Black":"White",.48f,muted,true);
            if(t.received)label(x,124,70,t.watchClock[i]+" s",.51f,white,true);
        }
        return true;
    }
    if(l.screen==Leaders){
        hero("LICHESS     /     TOP 20","Leaderboards","Select a player to open their profile.",
             "Use X to change the time control.",l.notice.empty()?t.modes[t.speed]:l.notice);return true;
    }
    if(l.screen!=Schedule&&l.screen!=Standings&&l.screen!=EventGames)return false;
    bool list=l.screen==Schedule;
    if(list&&(rows(l)==0||l.row>=rows(l))){
        hero("LICHESS     /     ARENA","Tournaments",l.notice.empty()?"No events on this page":l.notice,
             "Use X to switch lists or Y for Swiss.","Spectator mode");return true;
    }
    auto& e=list?t.schedule[t.group][t.offset+l.row]:t.selected;
    label(14,9,230,e.swiss?"LICHESS   /   SWISS":"LICHESS   /   ARENA",.47f,green);
    label(237,9,146,"Spectator",.44f,muted,true);
    label(14,35,371,e.name,.64f);
    round(11,70,378,42,6,panel);
    label(16,81,91,e.clock,.54f,white,true);
    label(107,82,130,e.players+" players",.46f,muted,true);
    label(238,82,143,e.timing(nowMs()),.46f,green,true);
    if(list){
        label(18,134,355,"Select an event for standings and games.",.46f);
        label(18,162,355,"X   Change list        Y   Swiss by ID",.45f,muted);
    }else{
        for(int i=0;i<4&&i+t.rankPage<int(t.standings.size());i++){
            auto& player=t.standings[i+t.rankPage];int y=119+i*23;
            label(15,y,46,"#"+player.number,.47f,green,true);
            label(77,y,203,player.name,.47f);
            label(290,y,93,player.score+" pts",.46f,white,true);
        }
        if(t.standings.empty())label(15,144,370,"No standings yet",.48f,muted,true);
    }
    label(12,214,376,!l.notice.empty()?l.notice:list?"Standard chess":e.group==2?"Results":"Standings at last refresh",.43f,l.notice.empty()?muted:warning,true);
    return true;
}
inline bool publicBottom(const Session& l){
    auto& t=l.eventsData;auto s=l.screen;
    if(s==Spectate){
        label(10,24,300,t.selected.name,.5f,green,true);
        label(10,72,300,t.watchNames,.59f,white,true);
        label(10,114,300,l.notice,.48f,muted,true);
        menuButton(ui::cancel,"B   Back",false);return true;
    }
    if(s!=Schedule&&s!=Leaders&&s!=EventGames&&s!=Standings)return false;
    string middle=s==Schedule?"X  "+string(t.tabs[t.group]):s==Leaders?"X  "+string(t.modes[t.speed]):s==Standings?"Standings":"Replays";
    for(int i=0;i<3;i++){
        auto b=publicTab(i);
        uiBox(b,i==1?primaryFill:panel);label(b.x+3,11,b.w-6,i==0?"<   L":i==2?"R   >":middle,.47f,white,true);
    }
    for(int i=0;i<rows(l);i++){
        auto b=s==Standings?lineBox(i,rows(l)):publicItem(i);
        int y=b.y+b.h/2-9;
        uiBox(b,l.row==i?activePanel:panel);
        if(l.row==i)rect(12,b.y+5,3,b.h-10,green);
        int j=t.offset+i;string name,value;
        if(s==Schedule){auto& e=t.schedule[t.group][j];name=e.name;value=e.clock;}
        if(s==Leaders){auto& u=t.leaders[j];name=u.number+"   "+u.name;value=u.score;}
        if(s==EventGames){name=t.exports[j].label;value="Replay";}
        if(s==Standings)name=i==0?"Finished games":i==1?"Refresh standings":"Watch live game";
        label(23,y,value.empty()?278:213,name,.49f);
        if(!value.empty())label(241,y,62,value,.45f,green,true);
    }
    if(!rows(l))label(10,110,300,l.notice.empty()?"No entries":l.notice,.5f,muted,true);
    if(s==Schedule){
        menuButton({10,207,181,29},"B   Back",false);
        menuButton({199,207,111,29},"Y   Swiss",false);
    }else menuButton(ui::cancel,"B   Back",false);
    return true;
}
