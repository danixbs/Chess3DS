#pragma once
// Original robot portraits, drawn at native resolution. Center is (x+12,y+12).
void botAvatar(int id,int x,int y){
    const int accent=engine::profiles[id].color;
    auto dot=[&](int a,int b,int radius,int color){circle(x+a,y+b,radius,color);};
    auto bar=[&](int a,int b,int w,int h,int color){rect(x+a,y+b,w,h,color);};
    switch(id){
        case 0: // round ears
            dot(5,6,4,accent);dot(19,6,4,accent);break;
        case 1:
            bar(11,2,2,6,white);dot(12,3,3,accent);break;
        case 2:
            bar(3,2,4,7,accent);bar(17,2,4,7,accent);dot(12,4,3,white);break;
        case 3:
            bar(7,3,4,6,accent);bar(11,1,4,7,warning);bar(15,4,3,5,accent);break;
        case 4:
            bar(1,10,3,9,accent);bar(20,10,3,9,accent);bar(6,3,12,4,white);break;
        case 5:
            dot(5,4,2,white);dot(19,4,2,white);bar(5,5,2,4,accent);bar(17,5,2,4,accent);break;
        case 6:
            round(x+3,y+1,18,6,3,accent);bar(6,3,12,2,ink);break;
        case 7:
            bar(4,2,3,7,accent);bar(10,1,4,6,accent);bar(17,2,3,7,accent);break;
    }
    round(x+3,y+6,18,16,id%2?4:7,accent);
    round(x+5,y+9,14,9,4,ink);
    if(id==5){
        dot(12,13,4,white);dot(12,13,2,accent);
    }else if(id==7){
        bar(6,12,12,2,accent);bar(10,11,4,4,white);
    }else if(id==3){
        bar(7,11,3,2,warning);bar(9,13,2,2,warning);
        bar(14,11,3,2,warning);bar(13,13,2,2,warning);
    }else{
        dot(9,13,2,white);dot(15,13,2,white);
        if(id==6)bar(7,10,10,2,accent);
    }
    bar(10,19,4,1,ink);
}
std::string botRecord(const App& a,int id){
    int index=4+id;
    return "W "+std::to_string(a.stats.levelWins[index])+"   D "+std::to_string(a.stats.levelDraws[index])
        +"   L "+std::to_string(a.stats.levelLosses[index]);
}
void botPicker(const App& a){
    uiBox(ui::back,panel);ui::icon(ui::Back,12,7);
    fitText(52,7,160,titleFont,white,"Choose opponent");
    fitText(227,10,85,.43f,green,std::to_string(a.setting+1)+" / 8",true);
    for(int id=0;id<8;++id){
        const auto& profile=engine::profiles[id];
        auto b=ui::botCard(id);
        bool active=id==a.setting;
        uiBox(b,active?activePanel:panel);
        if(active)round(b.x+1,b.y+4,4,b.h-8,2,tabAccent);
        circle(b.x+20,b.y+16,14,navBg);
        botAvatar(id,b.x+8,b.y+4);
        fitText(b.x+38,b.y,87,.53f,white,profile.name);
        fitText(b.x+38,b.y+15,108,.44f,active?white:muted,profile.rank);
        if(id==a.bot.level){
            circle(b.x+b.w-12,b.y+10,6,navBg);
            circle(b.x+b.w-12,b.y+10,4,tabAccent);
        }
    }
    auto& chosen=engine::profiles[a.setting];
    fitText(11,181,125,.48f,chosen.color,chosen.style);
    fitText(160,181,148,.43f,white,botRecord(a,a.setting),true);
    fitText(11,197,298,.45f,muted,chosen.description);
    uiBox(ui::chooseBot,primaryActive);
    fitText(12,218,296,.48f,white,std::string("Choose ")+chosen.name,true);
}
