#pragma once
namespace services {
inline const char* heading(Screen page){
    switch(page){
        case Topics:return "Puzzle themes";
        case Activity:return "Puzzle history";
        case Dashboard:return "Puzzle dashboard";
        case Retry:return "Retry mistakes";
        case Permissions:return "Puzzle permissions";
        case Channels:case Television:return "Lichess TV";
        case Studies:return "Studies";
        case Chapters:return "Chapters";
        case Chapter:return "Study replay";
        case Explore:return "Analysis board";
        case Endings:return "Endgame training";
        case Bots:return "Choose a computer";
        case AI:return "Lichess bots";
        case ConfirmRating:return "Rated puzzle";
        default:return "Lichess puzzles";
    }
}
inline Item row(const Service& s,int i){
    switch(s.screen){
        case PuzzleMenu:{
            const char* names[]={"Rated puzzles","Puzzle themes","Puzzle history","Puzzle dashboard","Retry mistakes"};
            const char* notes[]={"Mixed","Rated","Unrated replay","Statistics","Practice"};
            return {names[i],notes[i],{}};
        }
        case Bots:return i?Item{"Native bots","Offline",{}}:Item{"Lichess bots","Online",{}};
        case AI:{
            const char* names[]={"Strength","Your color","Time control","Play online"};
            string values[]={"Level "+to_string(s.level),App::colorName(s.color),controls[s.time].label,"Lichess AI"};
            return {names[i],values[i],{}};
        }
        case Topics:return {i?tactics::themeText(angles[i]):"Mixed puzzles","",{}};
        case Permissions:return {i?"Cancel":"Sign in with Lichess","",{}};
        case ConfirmRating:return {i?"Cancel":"Start rated puzzle",i?"":s.theme,{}};
        case Channels:return {channelNames[i],"Live",{}};
        default:return s.items[i];
    }
}
inline const char* sourceName(const Service& s){
    return s.localFallback?"Local fallback":s.source==0?"Stockfish 8":s.source==1?"Cloud evaluation":s.screen==Endings?"Tablebase":
        s.source==3?"Masters database":"Lichess explorer";
}
inline void drawBoard(const App& a,int bx,int by,int size){
    const auto& s=a.svc;const auto& pos=s.game.current();
    uint64_t targets=0;
    if(s.selected>=0&&a.hints)pos.generate(s.selected,[&](chess::Move m){targets|=uint64_t(1)<<m.to;});
    for(int i=0;i<64;i++){
        int x=bx+i%8*size,y=by+i/8*size;
        int sq=s.flipped?63-i:i;
        int color=(i/8+i%8)%2?(a.theme?teal:dark):light;
        if(sq==pos.last.from||sq==pos.last.to)color=lastTile;
        if(sq==s.selected)color=selection;
        rect(x,y,size,size,color);
        if(pos.board[sq]&&!(size==30&&a.drag.dragging&&a.drag.origin==sq))
            piece(x+1,y+1,size-2,pos.board[sq]);
        if((targets>>sq)&1)squareHint(x,y,size,pos.board[sq]!=0);
        if(sq==s.selected)frame(x,y,size,green);
        else if(sq==s.focus&&s.screen!=Television)frame(x,y,size,ink,1);
    }
}
}
inline void serviceTop(const App& a){
    using namespace services;
    const auto& s=a.svc;
    auto text=[](int x,int y,int w,const string& str,int color=white,float scale=.5f){fitText(x,y,w,scale,color,str);};
    if(s.screen==Television){
        drawBoard(a,84,4,29);
        for(int i=0;i<2;++i){
            int side=s.flipped?i:1-i;
            int y=24+120*i;
            text(6,y,73,side?"Black":"White",green);
            text(6,y+20,73,s.players[side],white,.43f);
            text(6,y+37,73,s.tvRank[side],muted,.44f);
            text(6,y+56,73,s.clockText[side]);
        }
        text(323,9,74,s.players[0].empty()?"Loading":s.tvLive?"LIVE":"Replay",green);
        text(323,29,74,channelNames[s.channel],muted);
        auto end=s.game.cursor;
        for(size_t i=end>8?end-8:0;i<end;i++)
            text(323,52+int(i-(end>8?end-8:0))*21,74,s.game.moves[i]);
        return;
    }
    text(14,8,372,heading(s.screen),green,.68f);
    if(s.screen==Chapter){
        text(14,40,370,s.summary,white,.58f);
        text(14,68,370,"Main line   /   "+to_string(s.game.cursor)+" of "+to_string(s.game.moves.size()),green);
        size_t first=s.game.cursor>6?s.game.cursor-6:0;
        for(size_t i=first;i<s.game.moves.size()&&i<first+7;i++)
            text(20,93+17*int(i-first),356,to_string(s.game.moveNumber(i))+(s.game.whiteMove(i)?".   ":"...   ")+s.game.moves[i],i+1==s.game.cursor?green:muted);
        text(14,216,364,s.message,muted,.43f);return;
    }
    if(s.board()){
        text(14,39,376,sourceName(s),muted);
        text(14,62,372,s.screen==Endings?lessonTitles[s.lesson]:s.summary,white,.58f);
        text(14,87,372,s.detail,green,.48f);
        const auto& r=a.trainer.analyzer.result;
        if(s.items.empty()&&r.depth&&!a.trainer.analyzer.busy()&&s.key==fen(s.game.current())){
            text(14,112,372,r.terminal?"Game over":"Best move   "+r.best,white,.61f);
            text(14,143,372,training::Analyzer::scoreText(r.displayedScore())+"    Depth "+to_string(r.depth),green);
            text(14,170,372,r.line);
        }else for(size_t i=0;i<s.items.size()&&i<6;i++){
            int y=107+int(i)*18;
            text(14,y,s.source==1?255:105,s.items[i].title);
            text(s.source==1?276:129,y,s.source==1?110:260,s.items[i].note,muted,.43f);
        }
        text(14,218,372,s.message,muted,.4f);return;
    }
    round(12,46,376,143,9,panel);
    if(s.screen==Permissions){
        text(23,61,354,"Additional Lichess permissions required",white,.54f);
        text(23,94,354,"Read your training history and rating.");
        text(23,118,354,"Submit completed rated attempts.");
        text(23,151,354,"board:play   puzzle:read   puzzle:write",green,.45f);
    }else if(s.screen==Studies||s.screen==Chapters){
        text(25,60,345,s.screen==Studies?"Public Lichess studies":s.studyId,white,.58f);
        text(25,98,345,s.screen==Studies?"Open by link or choose a saved study.":"Select a chapter for main line replay.",green);
        text(25,135,345,"Standard chess   /   Up to 64 chapters",muted,.46f);
    }else if(s.screen==Bots||s.screen==AI||s.screen==Channels){
        bool ai=s.screen==AI;
        piece(263,78,79,ai?chess::King:chess::Knight);
        text(25,66,225,s.screen==Channels?channelNames[s.row]:ai?"Stockfish  /  Lichess":s.row?"Native bots":"Lichess bots",white,.61f);
        text(25,110,220,s.screen==Channels?"Watch live games":ai?"Casual · Online":s.row?"Play offline":"8 online levels",green);
        text(25,143,220,ai&&!a.li.connected()?"Sign in to play":"Chess3DS",muted);
    }else{
        text(25,60,345,a.li.connected()?a.li.me.name:"Lichess",white,.57f);
        text(25,87,340,"Puzzle rating    "+s.rating+"    "+s.change,green,.66f);
        if(s.screen==Dashboard){
            text(25,126,342,s.summary);text(25,152,342,s.detail,green);
        }else if(s.screen==ConfirmRating){
            text(25,126,342,"Your first mistake counts as a loss.");
            text(25,152,342,"The result updates your Lichess rating.",muted,.46f);
        }else{
            text(25,128,342,s.screen==Activity?"Recent attempts · up to 30":s.screen==Retry?"Unrated practice":"Rated puzzles and practice");
            text(25,152,342,s.screen==Topics?"Select a theme":a.li.puzzleAccess?"Puzzle access enabled":"Optional puzzle permissions",muted);
        }
    }
    text(15,204,372,s.message,green,.49f);
}
inline void serviceBottom(const App& a){
    using namespace services;
    const auto& s=a.svc;
    auto button=[](ui::Box b,const string& name,bool sel=false){
        round(b.x,b.y,b.w,b.h,5,sel?activePanel:panel);
        fitText(b.x+3,b.y+(b.h-16)/2,b.w-6,.44f,sel?green:white,name,true);
    };
    if(s.promotion>=0){
        txt(12,32,.58f,green,"Promotion");
        int kinds[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
        for(int i=0;i<4;i++){auto b=ui::promotion(i);button(b,"",a.setting==i);piece(b.x+5,b.y+12,60,kinds[i]*s.game.current().side);}
        button({0,0,40,30},"Back");return;
    }
    if(s.board()){
        drawBoard(a,40,0,30);
        const char* names[]={"Back","Flip","Prev","Next",s.screen==Television?"Live":s.screen==Chapter?"Start":"Source",s.screen==Endings?"Lesson":"Filter","Reset"};
        for(int i=0;i<(s.screen==Television||s.screen==Chapter?5:7);i++)if(a.li.enabled||i<4||i==6||(i==5&&s.screen==Endings))button({i<4?1:281,i%4*60+2,38,55},names[i],i==4);
        return;
    }
    fitText(10,4,172,.55f,white,heading(s.screen));
    if(s.screen==Activity||s.screen==Dashboard||s.screen==Retry)
        button({185,1,127,29},"X  "+string(periods[s.period]),true);
    int count=s.count();
    for(int i=0;i<5;i++){
        int ix=(s.row/5)*5+i;if(ix>=count)break;
        Item entry=services::row(s,ix);int y=33+i*34;
        bool active=ix==s.row;
        round(8,y,304,31,5,active?activePanel:panel);
        if(active)round(9,y+4,4,23,2,green);
        fitText(19,y+6,entry.note.empty()?275:171,.48f,active?green:white,entry.title);
        if(!entry.note.empty())fitText(190,y+7,117,.41f,muted,entry.note,true);
    }
    if(!count)fitText(15,95,290,.48f,muted,s.message,true);
    button({8,207,90,30},"B   Back");
    if(count>5){
        button({109,207,91,30},"L   Prev");
        button({210,207,102,30},"Next   R");
    }else fitText(110,213,195,.42f,muted,s.busy()?"Loading ...":"A   Select",true);
}
