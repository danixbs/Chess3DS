#pragma once
void tableBoard(const live::TableUI& table,int bx,int by,int size,int hidden=-1){
    const auto& p=table.controller.view.game.current();
    uint64_t mask=0;
    if(table.selected>=0)p.generate(table.selected,[&](chess::Move m){mask|=uint64_t(1)<<m.to;});
    for(int i=0;i<64;i++){
        int x=bx+i%8*size,y=by+i/8*size;
        int tile=i==p.last.from||i==p.last.to?lastTile:(i%8+i/8)%2?dark:light;
        rect(x,y,size,size,tile);
        if(p.board[i]&&hidden!=i)piece(x+1,y+1,size-2,p.board[i]);
        if((mask>>i)&1u)squareHint(x,y,size,p.board[i]!=0);
        if(i==table.selected)frame(x,y,size,green);
        else if(i==table.focus&&table.mode==live::Board&&!table.resultAt)frame(x,y,size,ink,1);
    }
}
void tableTop(const App& a){
    auto& t=a.table;auto& state=t.controller.view;
    tableBoard(t,ui::topX,ui::topY,ui::topSize);
    txt(8,10,.5f,warning,"LOCAL");
    txt(8,29,.46f,muted,"2 players");
    for(int i=0;i<2;++i){
        int y=i?150:60;
        int side=i?1:-1;
        bool active=state.end==live::End::None&&state.game.current().side==side;
        round(5,y,74,63,6,active?primaryActive:panel);
        txt(11,y+5,.49f,white,i?"White":"Black");
        fitText(8,y+28,67,.63f,white,clockText(state.clock.remaining[1-i]),true);
    }
    const auto& g=state.game;
    ui::icon(ui::Friends,327,14);
    fitText(322,44,75,.44f,muted,live::label(t.controller.status));
    txt(324,79,.45f,muted,"Last move");
    fitText(324,97,70,.56f,white,g.cursor?g.moves.back():"-");
    fitText(324,135,69,.45f,green,App::controlName(t.control));
    if(t.controller.rejected)txt(324,157,.41f,warning,"Rejected");
    txt(324,186,.42f,muted,"Pass &");
    txt(324,202,.42f,muted,"play");
}
void tableScreen(const App& a){
    auto& t=a.table;auto& v=t.controller.view;
    if(t.mode==live::Board){
        tableBoard(t,ui::board.x,ui::board.y,ui::touchSize,a.drag.dragging?a.drag.origin:-1);
        if(t.resultAt)return;
        uiBox(ui::localMenu,panel);ui::icon(ui::More,8,9);txt(5,34,.39f,white,"Menu");
        txt(4,194,.39f,muted,"Local");
        return;
    }
    txt(12,9,.53f,warning,"Pass & play");
    if(t.mode==live::Promote){
        txt(13,54,.56f,white,"Promote pawn");
        int types[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
        for(int i=0;i<4;i++){auto b=ui::promotion(i);uiBox(b,t.choice==i?primaryActive:panel);
            piece(b.x+5,b.y+10,60,types[i]*v.game.current().side);}
    }else{
        const char* heading="Clock running";
        if(t.mode==live::Resign)heading=v.game.current().side==1?"White resigns?":"Black resigns?";
        if(t.mode==live::Abort)heading="Abort game?";
        if(t.mode==live::Offer)heading=v.game.current().side==1?"Black accepts draw?":"White accepts draw?";
        if(t.mode==live::Result)heading=t.saved?"Saved":t.saveError?"Save failed":v.outcome==1?"White wins":v.outcome==2?"Black wins":v.outcome==3?"Draw":"Aborted";
        fitText(131,9,175,.51f,white,heading);
        const char* names[]={"Resume",t.claim.empty()?"Offer draw":t.claim.c_str(),"Resign","Abort game"};
        ui::Icon symbols[]={ui::Play,ui::Draw,ui::Flag,ui::Back};
        for(int i=0;i<t.rows();i++){
            bool options=t.mode==live::Options,done=t.mode==live::Result;
            const char* title=options?names[i]:done?(i?"Save to My games":"Return to lobby"):i?"Confirm":"Cancel";
            actionCard(ui::option(i),options?symbols[i]:i?ui::History:ui::Back,title,
              options&&(i==1||i==2)&&t.controller.status!=live::Status::Playing?"Unavailable":"",i==t.choice);
        }
        if(t.mode==live::Result){
            const char* reason[]={"","Checkmate","Stalemate","Draw","Time expired","Resignation","Game aborted"};
            txt(14,145,.5f,muted,reason[int(v.end)]);
        }
        if(t.mode==live::Options)txt(13,188,.4f,muted,"Pass the console after each move.");
    }
    actionCard(ui::cancel,ui::Back,t.mode==live::Result?"Lobby":"Back","",false);
}
