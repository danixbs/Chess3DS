#pragma once
#include "../lichess/session.hpp"
namespace lichess {
inline ui::Box pickBox(int i){return {9,38+i*88,302,82};}
inline ui::Box lineBox(int i,int n){int h=158/std::max(n,1);return {9,43+i*h,302,h-4};}
inline ui::Box timeBox(int i){return {9+153*(i%2),43+39*(i/2),149,35};}
inline int timeIndex(int i){constexpr int order[]={0,1,2,3,6,custom,4,5};return order[i];}
inline ui::Box actionBox(int i,int n){return n>5?timeBox(i):lineBox(i,n);}
inline ui::Box cancelPlan{282,171,36,62};
inline ui::Box cancelSearch{20,146,280,48};
inline ui::Box publicItem(int i){return {9,42+i*39,302,35};}
inline ui::Box publicTab(int i){return {8+i*102,4,99,33};}
inline int countPublic(const Session& l){
    auto& t=l.eventsData;
    return l.screen==Leaders?t.leaders.size():l.screen==Schedule?t.schedule[t.group].size():t.exports.size();
}
inline int rows(const Session& l){
    switch(l.screen){
        case SignOut:return l.connected()?4:3;
        case ClearLocal:return 2;
        case Select:case Welcome:case Confirm:case Invite:case Disconnect:case MoveList:return 2;
        case Lobby:return l.peerLock?1:l.detached||l.unknown?1:l.connected()?5:l.remember?4:3;
        case Login:return 4;
        case Setup:return l.direct?4:5;
        case Leaders:case Schedule:case EventGames:return std::clamp(countPublic(l)-l.eventsData.offset,0,4);
        case Standings:return l.eventsData.watchId.empty()?2:3;
        case TimeMenu:return l.direct?8:6;
        case People:case Options:case Token:case Promotion:return 4;
        case Directory:return std::min(4,std::max(0,int(l.people().names.size())-4*l.listPage));
        case Social:return l.connected()?5:3;
        case Details:return 3;
        case Finish:return l.restricted()?1:!l.match.result||!l.match.game.cursor?2:l.rematchable()?5:4;
        case Profile:return l.friendAllowed()?4:3;
        case Ratings:return 2;
        case History:return std::min(4,int(l.history.size())-l.offset);
        case Actions:if(!l.inPlay())return 3;return l.actions(nowMs()).count;
        default:return 0;
    }
}
}
