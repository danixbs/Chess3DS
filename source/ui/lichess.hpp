#include "../english.hpp"
#pragma once
namespace liui {
using namespace lichess;
inline void label(int x,int y,int w,const string& text,float scale=.5f,int color=white,bool center=false){
    fitText(x,y,w,scale,color,text,center);
}
inline void board(const App& a,int bx,int by,int z){
    auto& l=a.li;auto& m=l.match;auto& pos=l.screen==Spectate?l.eventsData.position:m.shown();
    const auto targets=l.targets(a.hints);
    for(int i=0;i<64;i++){
        int sq=l.screen!=Spectate&&l.flipped()?63-i:i,x=bx+i%8*z,y=by+i/8*z;
        int tile=(i/8+i%8)%2?(a.theme?teal:dark):light;
        if(sq==pos.last.from)tile=pastTile;
        if(sq==pos.last.to)tile=lastTile;
        if(sq==l.selected)tile=selection;
        rect(x,y,z,z,tile);
        if(int p=(z==30&&a.drag.dragging&&a.drag.origin==sq)?0:pos.board[sq])piece(x+1,y+1,z-2,p);
        if((targets>>sq)&1u){
            bool capture=pos.board[sq]||(sq==pos.ep&&abs(pos.board[l.selected])==chess::Pawn);
            if(capture)squareHint(x,y,z,true);
            else{
                circle(x+z/2,y+z/2,5,hintBorder);
                circle(x+z/2,y+z/2,3,green);
            }
        }
        if(sq==l.premove.from||sq==l.premove.to)frame(x+1,y+1,z-2,0x569ce8,3);
        else if(m.previewing()&&sq==pos.last.to)frame(x+1,y+1,z-2,warning,2);
        else if(sq==l.selected)frame(x+1,y+1,z-2,ink);
        else if(i==l.focus&&l.screen==Board&&m.canMove())frame(x,y,z,ink,1);
        if(a.coords&&i/8==7)txt(x+1,y+z-12,.34f,ink,string(1,'a'+sq%8));
        if(a.coords&&i%8==0)txt(x+1,y,.34f,ink,string(1,'8'-sq/8));
    }
}
inline void liveTop(const App& a){
    auto& l=a.li;auto& m=l.match;
    if(!m.side){
        ui::icon(ui::Wifi,184,59,32);label(10,106,380,l.notice,.64f,white,true);
        label(10,144,380,"Lichess  /  "+m.id,.46f,muted,true);return;
    }
    board(a,ui::topX,ui::topY,ui::topSize);
    label(5,6,74,"LICHESS",.46f,green,true);
    Ms now=nowMs();
    for(int i=0;i<2;++i){
        int y=i?134:29,side=i?m.side:-m.side,index=side==1?0:1;
        bool active=!m.ended&&m.game.current().side==side;
        round(4,y,75,99,5,active?primaryFill:panel);
        circle(15,y+12,5,side==1?white:ink);
        label(24,y+4,50,m.titles[index].empty()?(i?"You":"Rival"):m.titles[index]+(i?" / You":""),.44f,active?white:muted);
        label(7,y+24,69,m.players[index],.49f,white,true);
        label(7,y+42,69,m.ratings[index],.45f,muted,true);
        round(7,y+60,69,32,4,navBg);
        auto ms=m.left(index,now);
        label(9,y+65,65,clockText(ms),.61f,ms<10000?warning:active?green:white,true);
    }
    label(324,8,72,m.ended?en::msg_end:l.inPlay()?"Online":l.invalid?"Offline":l.failures>2?"Link lost":"Sync ...",.49f,l.inPlay()?green:warning,true);
    label(324,34,72,m.rated?"Rated":"Casual",.42f,muted,true);
    label(324,56,72,m.displayTime(),.45f,white,true);
    rect(326,80,68,1,edge);label(324,87,72,en::msg_last_move,.41f,muted,true);
    label(324,106,72,m.game.cursor?m.game.moves.back():"–",.57f,white,true);
    label(324,132,72,en::msg_no+to_string((m.game.cursor+1)/2),.46f,muted,true);
    rect(326,158,68,1,edge);
    label(324,167,72,m.ended?premium::resultText(m.result):m.otherUndo?"Takeback":m.otherDraw?en::msg_draw:m.ownDraw?en::msg_offer:
        !l.inPlay()?en::msg_connecting:
        !m.pending.empty()?(l.deferred?en::msg_ready:l.acknowledgedAt?"Sync ...":en::msg_sending):
        l.premove.from>=0?"Premove":m.canMove()?en::msg_your_move:en::msg_waiting,.5f,green,true);
    int gap=m.material*m.side;
    label(324,190,72,!m.ended&&m.gone?"Rival left":gap?string("You ")+(gap>0?"+":"")+to_string(gap):"Equal",.43f,muted,true);
    if(!l.notice.empty()&&l.notice!="Premove")label(323,215,74,shortLabel(l.notice,15),.4f,warning,true);
    else if(l.options.latency&&m.previewing())label(323,215,74,to_string(now>m.sentAt?now-m.sentAt:0)+" ms",.42f,warning,true);
    else if(l.options.latency&&l.confirmedMs)label(323,215,74,to_string(l.confirmedMs)+" ms",.42f,muted,true);
}
inline void qrTop(const Session& l){
    label(4,4,392,en::msg_connect_to_lichess,.63f,white,true);
    if(l.qr.size){
        auto& m=l.qr;int z=181/(m.size+8),w=m.size*z,x=200-w/2,y=121-w/2;
        rect(x-4*z,y-4*z,w+8*z,w+8*z,0xffffff);
        for(int r=0;r<m.size;r++)for(int i=0;i<m.size;){
            if(!m.dark(i,r)){i++;continue;}
            int from=i++;
            while(i<m.size&&m.dark(i,r))i++;
            rect(x+from*z,y+r*z,(i-from)*z,z,0);
        }
    }
    label(8,215,384,l.notice,.47f,green,true);
}
inline void userTop(const User& u){
    round(10,9,380,54,8,panel);
    round(20,17,38,38,8,primaryFill);label(21,24,36,initials(u.name),.62f,white,true);
    label(69,13,215,u.title.empty()?u.name:u.title+"  "+u.name,.64f);
    label(69,37,240,"Lichess"+(u.joined.empty()?string{}:"  /  Since "+u.joined),.43f,muted);
    label(291,21,89,u.info,.5f,green,true);
    const char* names[]={"Rapid","Blitz","Bullet","Classical",en::msg_correspondence,en::msg_puzzles};
    for(int i=0;i<6;i++){
        int x=10+i%3*128,y=71+54*(i/3);
        round(x,y,124,49,6,panel);label(x+9,y+3,110,names[i],.44f,muted);
        label(x+9,y+20,110,u.rating[i],.6f,i==0?green:white);
    }
    const char* labels[]={en::msg_games,en::msg_wins_alt,en::msg_losses,en::msg_draw_alt};
    string stats[]={u.games,u.win,u.loss,u.draw};
    for(int i=0;i<4;i++){label(12+95*i,183,92,labels[i],.43f,muted,true);label(12+95*i,202,92,stats[i],.55f,white,true);}
}
inline void hero(const string& kicker,const string& title,const string& line1,const string& line2,const string& footer,bool both=false){
    rect(0,0,400,240,navBg);
    round(14,12,372,216,10,bg);
    label(30,26,329,kicker,.47f,green);
    label(30,57,330,title,.76f);
    label(30,101,335,line1,.49f,white);
    label(30,124,335,line2,.49f,muted);
    rect(30,161,339,1,edge);label(30,179,241,footer,.46f,green);
    for(int y=0;y<2;y++)for(int x=0;x<3;x++)rect(298+x*21,174+y*21,21,21,(x+y)%2?(both&&x==0?0x789666:dark):light);
    piece(319,174,21,chess::Knight);piece(340,195,21,-chess::Pawn);
}
#include "tournaments.hpp"
inline void top(const App& a){
    if(publicTop(a))return;
    auto& l=a.li;
    if(l.screen==Finish&&!l.finalBoardUntil){
        const auto& m=l.match;
        bool won=(m.result==1)==(m.side==1);
        string outcome=m.result==3?"Draw":!m.result?"Game over":won?"Victory":"Defeat";
        round(10,9,380,222,10,panel);
        label(25,18,204,outcome,.83f,won||m.result==3?green:white);
        label(220,28,155,m.reason(),.48f,muted,true);
        rect(24,62,352,1,edge);
        for(int i=0;i<2;++i){
            int y=74+40*i;
            piece(23,y,30,(i?-1:1)*chess::King);
            label(61,y+3,182,(m.titles[i].empty()?string{}:m.titles[i]+" ")+m.players[i],.51f);
            label(248,y+3,62,m.ratings[i],.49f,muted,true);
            label(310,y+3,62,m.delta[i],.51f,!m.delta[i].empty()&&m.delta[i][0]=='-'?warning:green,true);
        }
        rect(24,157,352,1,edge);
        label(25,166,200,m.displayTime()+(m.rated?"   /   Rated":"   /   Casual"),.5f);
        label(231,166,140,to_string((m.game.cursor+1)/2)+" moves",.48f,white,true);
        label(25,197,202,"Lichess   /   "+m.id,.42f,muted);
        if(!m.duration.empty())label(224,197,147,"To last move "+m.duration,.42f,muted,true);
        return;
    }
    if(l.table()){liveTop(a);return;}
    if(l.screen==Login){qrTop(l);return;}

    if(l.screen==Welcome){hero("WELCOME",C3_APP,en::msg_play_online_with_your_lichess_account,en::msg_play_offline_without_an_account,en::msg_sign_in_is_optional);return;}




    if(l.screen==Token){hero(en::msg_lichess_access,en::msg_personal_token,en::msg_create_an_api_token_on_lichess_org,en::msg_enable_board_play_for_online_games,en::msg_never_enter_a_password);return;}
    if(l.screen==Invite||l.screen==Inbox){
        bool offer=l.screen==Invite;
        hero("LICHESS     /     CHALLENGES",offer?"Incoming challenge":"Challenges",
          offer?l.offer.name+"     "+l.offer.rating:"Listening for invitations ...",
          offer?l.offer.description:"Stay here to accept or decline.",
          l.queue.empty()?"Standard chess":to_string(l.queue.size())+" more waiting");return;
    }
    if(l.screen==Setup||l.screen==Waiting||l.screen==TimeMenu){
        if(l.waitingAccept){hero("LICHESS",l.offer.name,l.offer.description,"Waiting for confirmation","Standard chess");return;}
        hero("LICHESS     /     STANDARD",l.direct?l.target:"Find a game",
          l.caption()+string(l.rated?"   /   Rated":"   /   Casual")+"   /   "+l.colorName(),
          l.direct?"Direct challenge":"Rating range   /   "+(l.range.empty()?string("Any"):l.range),
          l.direct?"Blitz or slower":"Rapid or slower");return;
    }
    if(l.screen==Options){hero("LICHESS     /     BOARD","Online settings","Queue one move while your rival thinks.","Tap the blue marker or press B to clear it.","Saved on this system");return;}
    if(l.screen==Directory||l.screen==People){
        hero("LICHESS     /     PLAYERS",l.me.kid?"Players":"Play a friend","Search by username or choose a saved player.",
             "Open their profile to send a challenge.","Lists saved on this SD card");return;
    }
    if(l.screen==Lobby&&!l.games.empty()){
        auto& g=l.games[l.gameIndex];
        hero("LICHESS     /     RESUME","You have an ongoing game",g.opponent+"    /    "+g.speed,
             "Open the board to sync moves and clocks.","Fair play active");return;
    }
    if(l.screen==Details){auto& g=a.chosen.meta;hero(en::msg_lichess_archive,g.white+" – "+g.black,g.date+"   /   "+premium::resultText(g.outcome),g.site,en::msg_completed);return;}
    if(l.screen==Ratings){
        const auto& c=l.chart;
        label(12,7,264,l.view.name+"   /   "+c.labels[c.mode],.5f,white);
        label(283,7,103,"Lichess",.46f,muted,true);
        int delta=c.last-c.first;
        label(12,31,96,to_string(c.last),.72f,green);
        label(106,39,88,(delta>0?"+":string{})+to_string(delta),.5f,delta<0?warning:green);
        label(222,39,162,"Change in period",.42f,muted,true);
        round(8,70,384,132,7,panel);
        label(12,75,42,to_string(c.high),.43f,muted,true);
        if(c.low!=c.high)label(12,178,42,to_string(c.low),.43f,muted,true);
        for(int y:{84,137,190})rect(58,y,323,1,edge);
        for(size_t j=1;j<c.line.size();j++){
            auto a1=c.line[j-1],a2=c.line[j];
            C2D_DrawLine(a1.x,a1.y,rgb(green),a2.x,a2.y,rgb(green),2,0);
        }
        if(!c.line.empty())circle(c.line.back().x,c.line.back().y,3,green);
        label(11,210,136,c.startDate,.47f,muted);label(250,210,138,c.endDate,.47f,muted,true);
        return;
    }
    if(l.screen==lichess::Profile||l.screen==History){userTop(l.view);return;}
    if(l.connected()){userTop(l.me);return;}
    hero("CHESS3DS     /     LICHESS",en::msg_play_online,en::msg_play_people_or_find_a_profile,en::msg_sign_in_on_lichess_org,en::msg_offline_play_always_available);
}
inline void bottom(const App& a){
    auto& l=a.li;auto& m=l.match;auto s=l.screen;
    rect(0,0,320,240,bg);
    if(publicBottom(l))return;
















    if(s==Board||l.finalBoardUntil){
        if(m.side)board(a,ui::board.x,ui::board.y,ui::touchSize);
        if(!l.finalBoardUntil){
            uiBox(ui::localMenu,panel);ui::icon(ui::More,8,9);label(2,34,36,en::msg_menu,.39f,white,true);
            uiBox(ui::link,panel);ui::icon(ui::History,288,9);label(282,34,36,en::msg_moves,.39f,white,true);
        }
        for(int i=0;i<2;i++){
            if(!m.side)continue;
            const int side=i?m.side:-m.side,index=side==1?0:1,x=i?282:2;
            const int gap=m.material*side;
            round(x,60,36,36,5,panel);
            label(x,60,36,i?"You":"Rival",.38f,muted,true);
            label(x+1,73,34,(gap>0?"+":string{})+to_string(gap),.60f,
                  gap>0?green:gap<0?warning:white,true);
            // Reserve the bottom of both columns for offers and premove cancellation.
            int kinds=0;
            for(int k=1;k<=5;++k)if(m.captured[index][k])++kinds;
            const int size=kinds==5?14:18;
            int y=98;
            for(int k=5;k>=1;k--){
                int n=m.captured[index][k];if(!n)continue;
                piece(x+(n>1?1:(36-size)/2),y,size,-side*k);
                if(n>1)label(x+18,y,17,to_string(n),.43f,white,true);
                y+=size;
            }
        }
        if(l.finalBoardUntil)return;
        if(l.premove.from>=0){
            uiBox(cancelPlan,0x28598a);label(283,180,34,"B",.55f,white,true);label(283,205,34,"Clear",.38f,white,true);
        }
        if(!l.inPlay()){
            round(55,202,210,29,6,navBg);label(59,206,202,online::lichessPaused()?"Rate limit. Please wait":l.notice.empty()?"Syncing ...":l.notice,.45f,white,true);
        }
        if(m.otherDraw||m.otherUndo){ui::icon(ui::Draw,8,172);label(2,200,36,m.otherDraw?"Draw":"Undo",.38f,warning,true);}
        return;
    }
    string title,foot=en::msg_back,note=l.notice;
    auto card=[&](int i,ui::Icon icon,const string& name,const string& value="",bool primary=false){
        auto b=s==Actions?actionBox(i,rows(l)):lineBox(i,rows(l));bool selected=l.row==i;
        if(b.h>46){b.y+=(b.h-46)/2;b.h=46;}
        uiBox(b,primary&&selected?primaryFill:selected?activePanel:panel);
        int y=b.y+b.h/2;
        if(selected)round(b.x+3,b.y+5,3,b.h-10,1,green);
        int z=b.h>=32?24:16;
        ui::icon(icon,b.x+21-z/2,y-z/2,z);
        label(b.x+41,y-10,value.empty()?b.w-52:157,name,b.w<160?.44f:.52f,white);
        if(!value.empty())label(209,y-9,94,value,.46f,selected?white:green,true);
    };
    switch(s){
        case Welcome:
            title=en::msg_setup;card(0,ui::Profile,l.enabled?en::msg_connect_to_lichess:en::msg_link_profile,"",true);
            card(1,ui::Play,en::msg_start_offline);foot=en::msg_skip;break;
        case Lobby:
            title="Lichess";if(l.connected()&&note.empty())note=l.passive&&l.stream.opened?"Listening   /   X Refresh":en::msg_x_refresh;
            if(!l.connected()&&!l.restricted())note="Y   More";
            if(l.peerLock){card(0,ui::Clock,"Other edition in play","Exit & resume");foot="Finish there, then restart";break;}
            if(l.detached||l.unknown){card(0,ui::Wifi,l.connected()?en::msg_check_game_status:en::msg_sign_in_again);foot=en::msg_check_status;}
            else if(!l.games.empty()){
                auto& g=l.games[l.gameIndex];
                card(0,ui::Play,"Resume game",g.opponent,true);card(1,ui::Wifi,en::msg_refresh);
                card(2,ui::History,en::msg_switch_game,to_string(l.gameIndex+1)+" / "+to_string(l.games.size()));
                card(3,ui::Clock,g.speed,g.id);card(4,ui::Flag,en::msg_fair_play_active);foot=en::msg_check_status;
            }else if(l.connected()){
                card(0,ui::Play,en::msg_play_online,"Standard",true);card(1,ui::Friends,en::msg_challenges);
                card(2,ui::Profile,en::msg_my_profile,l.me.name);card(3,ui::Friends,l.me.kid?"Players":"Play a friend");card(4,ui::More,"More","Lichess");
            }else{
                card(0,ui::Wifi,en::msg_connect_to_lichess,"",true);card(1,ui::Search,en::msg_find_player);
                card(2,ui::Profile,l.remember?en::msg_sign_in_again:en::msg_use_token);
                if(l.remember)card(3,ui::Settings,en::msg_manage_account);
            }
            break;
        case Login:case Token:{
            bool qr=s==Login&&l.oauth.deadline;
            title=s==Login?en::msg_sign_in:"Token";
            if(s==Login){
                note=l.askPuzzles?"board:play + puzzle:read + puzzle:write":qr?en::msg_1_scan_with_phone:en::msg_enable_board_play;
                card(0,ui::Wifi,qr?en::msg_2_scan_return_code:en::msg_enter_token,"",true);
                card(1,ui::History,en::msg_refresh_qr);
            }else{
                card(0,ui::Profile,en::msg_enter_token,en::msg_keyboard);card(1,ui::Book,en::msg_sd_import,en::msg_encrypted);
            }
            card(2,ui::Settings,en::msg_remember_login,l.remember?en::msg_on_sd:en::msg_no_alt);
            card(3,ui::More,s==Login?(qr?en::msg_other_method:en::msg_more_options_sd):en::msg_open_qr_code);foot=en::msg_cancel;break;
        }
        case Social:
            title="More on Lichess";
            card(0,ui::Watch,"Tournaments");card(1,ui::Stats,"Leaderboards");card(2,ui::Settings,"Online settings");
            if(l.connected()){card(3,ui::Robot,"Play Lichess AI");card(4,ui::Profile,"Manage account");}break;
        case People:
            title="Players";card(0,ui::Search,"Find by username");card(1,ui::Friends,"Recent challenges");
            card(2,ui::History,"Recent opponents");card(3,ui::Profile,"Favorites","Local");break;
        case Directory:
            title=l.group==0?"Challenges":l.group==1?"Opponents":"Favorites";
            for(int i=0;i<rows(l);i++)card(i,ui::Profile,l.people().names[4*l.listPage+i]);
            if(!rows(l))label(10,100,300,"No saved players yet",.55f,muted,true);
            break;
        case Options:{
            title="Online settings";
            auto val=[](bool on){return on?"On":"Off";};
            card(0,ui::Play,"Premoves",val(l.options.premoves));card(1,ui::Draw,"Confirm draw offer",val(l.options.confirmDraw));
            card(2,ui::Settings,"Auto-flip board",val(l.options.autoFlip));card(3,ui::Wifi,"Show latency",val(l.options.latency));break;
        }
        case SignOut:title=en::msg_my_account;card(0,ui::Profile,en::msg_switch_account);card(1,ui::Puzzle,"Puzzle permissions",l.puzzleAccess?"Enabled":"Optional");card(2,ui::Back,en::msg_sign_out_locally);
            if(l.connected())card(3,ui::History,"Clear local lists & sign out");
            break;
        case ClearLocal:
            title="Clear player lists?";
            card(0,ui::Back,"Keep data","Cancel",true);
            card(1,ui::History,"Erase lists & sign out");
            foot="Saved games and studies stay on SD";break;
        case lichess::Profile:
            title=en::msg_profile;card(0,ui::History,en::msg_recent_games);card(1,ui::Friends,l.friendAllowed()?en::msg_challenge:en::msg_refresh);
            card(2,ui::Stats,"Rating history");
            if(l.friendAllowed())card(3,ui::Profile,l.favorites.has(l.view.name)?"Remove favorite":"Add favorite","Local");
            if(note.empty())note=l.presence;
            break;
        case Ratings:{
            auto& c=l.chart;title="Rating history";
            card(0,ui::Stats,"Category",c.labels[c.mode]);
            card(1,ui::Clock,"Period",c.period?to_string(c.windows[c.period])+" days":"All time");
            break;
        }
        case History:
            title=en::msg_games;
            for(int i=0;i<rows(l);i++){
                auto& g=l.history[l.offset+i];auto b=lineBox(i,rows(l));int y=b.y+b.h/2;
                uiBox(b,i==l.row?activePanel:panel);
                if(i==l.row)rect(12,b.y+5,3,b.h-10,green);
                label(22,y-9,202,g.label,.46f);label(230,y-8,74,g.date,.41f,green,true);
            }
            break;
        case Details:title=en::msg_game;card(0,ui::Play,en::msg_replay);card(1,ui::History,en::msg_save_to_my_games);card(2,ui::Book,en::msg_export_pgn);break;
        case TimeMenu:
            title="Time control";
            for(int i=0;i<rows(l);i++){
                auto b=timeBox(i);int ix=timeIndex(i);
                uiBox(b,i==l.row?primaryFill:panel);
                label(b.x+4,b.y+7,b.w-8,ix==custom?"Custom ...":controls[ix].label,.49f,white,true);
            }
            break;
        case Setup:
            title=l.direct?"Challenge":"Quick play";card(0,ui::Clock,"Time control",l.caption());
            card(1,ui::Stats,"Mode",l.rated?"Rated":"Casual");
            card(2,ui::Friends,"Your color",l.colorName());
            if(!l.direct)card(3,ui::Stats,"Rating range",l.range.empty()?"Any":l.range);
            card(rows(l)-1,ui::Play,l.direct?"Send challenge":"Find opponent","",true);break;
        case Waiting:case Inbox:{
            title=s==Inbox?"Challenges":l.direct?"Challenge":"Matchmaking";
            bool canCancel=s==Waiting&&!l.aiRequest&&!l.waitingAccept;
            Ms t=nowMs();auto elapsed=t>l.started?(t-l.started)/1000:0;
            note=s==Inbox||(!l.aiRequest&&!l.waitingAccept)?l.stream.opened?"Connected":"Connecting ...":"";
            label(8,63,304,s==Inbox?"Waiting for challenges ...":l.searching&&!l.direct&&l.sent?"Searching for opponent ...":l.notice,.53f,white,true);
            label(8,99,304,to_string(elapsed/60)+":"+(elapsed%60<10?"0":"")+to_string(elapsed%60),.69f,green,true);
            if(canCancel)menuButton(cancelSearch,l.direct?"Cancel challenge":"Cancel search",true);
            if(l.aiRequest||l.waitingAccept)foot="Waiting for Lichess";
            break;
        }
        case Invite:
            title="Challenge";note=l.offer.name;card(0,ui::Back,"Decline");card(1,ui::Play,"Accept");break;
        case Actions:
            if(note.empty()&&l.confirmedMs&&l.options.latency)note="Move "+to_string(l.confirmedMs)+" ms  /  Sync "+to_string(l.reconnects);
            title="Game actions";card(0,ui::Play,"Continue");
            if(!l.inPlay()){card(1,ui::Wifi,"Check connection");card(2,ui::Back,"Disconnect");}
            else{
                auto menu=l.actions(nowMs());
                for(int i=1;i<menu.count;i++){
                    auto a=menu.items[i];
                    card(i,a.job==Job::Draw?ui::Draw:a.job==Job::Takeback?ui::History:ui::Flag,a.text);
                }
            }break;
        case Confirm:
            title=l.confirmation+"?";
            card(0,ui::Back,"Cancel");card(1,ui::Flag,l.confirmation);break;
        case Disconnect:
            title=en::msg_server_clock_running;card(0,ui::Wifi,l.connected()?en::msg_reconnect:"Sign in again");card(1,ui::Back,en::msg_check_lobby_status);break;
        case MoveList:
            if(l.lastPost.measured)note=string(l.lastPost.connections?en::msg_new:"Warm")+"  TLS "+to_string(l.lastPost.handshake)+" ms  /  POST "+to_string(l.lastPost.total)+" ms";
            title=en::msg_confirmed_moves;
            for(int i=0;i<12&&size_t(l.scroll+i)<m.game.cursor;i++){
                int k=l.scroll+i;label(14+i%2*149,39+i/2*20,143,to_string(1+k/2)+(k%2?"...  ":".  ")+m.game.moves[k],.48f);
            }
            menuButton({10,166,146,34},en::msg_l_back,false);menuButton({164,166,146,34},en::msg_r_next,false);break;
        case Promotion:{
            title=en::msg_promotion;int pieces[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
            for(int i=0;i<4;i++){auto b=ui::promotion(i);uiBox(b,l.row==i?primaryActive:panel);piece(b.x+5,b.y+16,60,pieces[i]*m.side);}
            break;
        }
        case Finish:{
            if(l.restricted()){title="Other games active";card(0,ui::Wifi,"Check current games");break;}
            title=m.result==3?"Draw":m.result?((m.result==1)==(m.side==1)?"Victory":"Defeat"):"Game over";
            if(note.empty())note=l.saved?"Saved to My Games":m.result?"Not saved":"";
            int n=rows(l);
            if(n>=4){
                card(0,ui::Analysis,"Game review");card(1,ui::History,l.saved?"Saved":"Save game");
                if(n==5)card(2,ui::Friends,"Rematch","Challenge");
            }
            card(n-2,ui::Play,"New game");card(n-1,ui::Globe,"Back to menu");foot="Lobby";break;
        }
        default:break;
    }
    if(s==History||s==Directory){
        label(4,7,55,"<  L",.51f,green,true);label(65,7,190,note.empty()?title+"   "+to_string((s==Directory?l.listPage:l.offset/4)+1):note,.56f,white,true);label(264,7,52,"R  >",.51f,green,true);
    }else{
        label(12,6,note.empty()?294:131,title,.62f);
        if(!note.empty())label(145,9,163,note,.44f,warning,true);
    }
    if(s==History){
        uiBox({9,205,78,32},panel);label(10,211,76,"B  Back",.44f,white,true);
        uiBox({91,205,119,32},panel);label(93,211,115,string("X  ")+l.speeds[l.speedFilter],.43f,green,true);
        uiBox({214,205,96,32},panel);label(215,211,94,string("Y  ")+l.scores[l.resultFilter],.43f,green,true);
        return;
    }
    uiBox(ui::cancel,panel);ui::icon(ui::Back,21,213,16);label(49,210,212,foot,.47f,muted);
    label(260,211,39,"B",.44f,muted,true);
}
}
