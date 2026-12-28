#pragma once
#include "../library.hpp"
#include "../time_result.hpp"

namespace live {
using Millis=uint64_t;
enum class Status { Offline, Connecting, Login, Connected, Searching, Playing, Waiting,
                    Lost, Reconnecting, Finished, Unavailable };
inline const char* label(Status state){
    static constexpr const char* labels[]={"Offline","Connecting","Sign in required","Connected",
        "Searching","Playing","Waiting","Disconnected","Reconnecting","Finished","Access pending"};
    return labels[int(state)];
}
#ifdef CHESS_QA
struct Access {
    bool signedIn=false, movePermission=false;
    Status status()const{return !movePermission?Status::Unavailable:!signedIn?Status::Login:Status::Connected;}
};
#endif
enum class End { None, Mate, Stalemate, Draw, Time, Resigned, Aborted };
struct Snapshot {
    unsigned match=0, revision=0;
    chess::Game game;
    premium::ClockCore clock;
    int outcome=0;
    End end=End::None;
};
struct Command {
    unsigned match, revision;
    int side;
    chess::Move move;
};
struct Provider {
    virtual ~Provider()=default;
    virtual bool send(Command request,Millis now)=0;
    virtual void poll(Millis now)=0;
    virtual const Snapshot& snapshot()const=0;
};
// Two humans sharing one device. No network or artificial latency.
// No web client, credentials, bot or analyzer is accessible from here.
struct LocalTable final:Provider {
    Snapshot state;
    bool queued=false,rejectNext=false;
    Command request{};
    Millis due=0;
    int control=5;
    void start(int tc,Millis now){
        unsigned next=state.match+1;
        state=Snapshot{};state.match=next;state.revision=1;
        control=tc>=1&&tc<premium::controlCount?tc:5;
        queued=rejectNext=false;
        state.clock.startControl(premium::controls[control],now);
        state.clock.syncAt(now,1,true,true);
    }
    const Snapshot& snapshot()const override{return state;}
    bool send(Command cmd,Millis now)override{
        if(!state.match||queued||state.end!=End::None||cmd.match!=state.match||
           cmd.revision!=state.revision||cmd.side!=state.game.current().side)return false;
        queued=true;request=cmd;due=now;return true;
    }
    void finish(End reason,int outcome){
        if(state.end!=End::None)return;
        queued=false;state.end=reason;state.outcome=outcome;state.clock.stop();++state.revision;
    }
    void poll(Millis now)override{
        if(!state.match||state.end!=End::None)return;
        int side=state.game.current().side;
        // Timestamp the decision when it becomes due, even if a frame arrives late.
        Millis eventTime=queued&&now>=due?due:now;
        if(state.clock.syncAt(eventTime,side,true,true)){
            finish(End::Time,premium::timeoutOutcome(state.game.current(),side));return;
        }
        if(!queued||now<due)return;
        queued=false;
        if(!rejectNext&&request.revision==state.revision&&request.side==side&&state.game.play(request.move)){
            state.clock.completeMove(eventTime,side,true);
            int result=state.game.status();
            if(result)finish(result==1?End::Mate:result==2?End::Stalemate:End::Draw,
                             result==1?(side==1?1:2):3);
            else if(state.game.cursor>=1024)finish(End::Aborted,0);
        }
        rejectNext=false;++state.revision;
        int next=state.game.current().side;
        if(state.end==End::None&&state.clock.syncAt(now,next,true,true))
            finish(End::Time,premium::timeoutOutcome(state.game.current(),next));
    }
};
struct Controller {
    Snapshot view;
    Status status=Status::Offline;
    bool pending=false,rejected=false;
    Millis reconnectAt=0;
    static bool same(const chess::Position& a,const chess::Position& b){
        return a.board==b.board&&a.ep==b.ep&&a.rights==b.rights&&a.side==b.side&&
            a.last.from==b.last.from&&a.last.to==b.last.to&&a.last.promotion==b.last.promotion;
    }
    bool accept(const Snapshot& s,bool full=false){
        if(unsigned(s.end)>unsigned(End::Aborted)||!s.match||!s.revision||s.match!=view.match||s.revision<view.revision||
           (!full&&s.revision==view.revision)||s.outcome<0||s.outcome>3||
           ((s.end==End::None||s.end==End::Aborted)!=(s.outcome==0))||
           s.game.cursor>1024||s.game.positions.size()!=s.game.cursor+1||s.game.moves.size()!=s.game.cursor||
           s.clock.remaining[0]>86400000||s.clock.remaining[1]>86400000)return false;
        if(!full&&s.game.cursor==view.game.cursor+1){
            auto next=view.game.current();auto m=s.game.current().last;
            if(m.from<0||m.from>=64||m.to<0||m.to>=64||m.promotion<chess::Knight||m.promotion>chess::Queen)return false;
            auto moves=next.legal(m.from);
            if(std::none_of(moves.begin(),moves.end(),[&](auto v){return v.to==m.to;}))return false;
            for(size_t i=0;i<view.game.cursor;++i)
                if(view.game.moves[i]!=s.game.moves[i]||!same(view.game.positions[i],s.game.positions[i]))return false;
            if(!same(next,s.game.positions[view.game.cursor])||chess::notation(next,m)!=s.game.moves.back())return false;
            next.apply(m);
            if(next.board!=s.game.current().board||next.side!=s.game.current().side||
                next.ep!=s.game.current().ep||next.rights!=s.game.current().rights)return false;
        }else{
            // Rebuild an authoritative replacement before committing it.
            chess::Game verified;
            if(!same(verified.current(),s.game.positions[0]))return false;
            for(size_t i=1;i<=s.game.cursor;i++)
                if(!verified.play(s.game.positions[i].last)||!same(verified.current(),s.game.positions[i])||
                   verified.moves.back()!=s.game.moves[i-1])return false;
            const auto& p=verified.current();const auto& q=s.game.current();
            if(p.side!=q.side||p.board!=q.board||p.ep!=q.ep||p.rights!=q.rights)return false;
        }
        rejected=pending&&s.game.cursor==view.game.cursor&&s.end==End::None;
        pending=false;view=s;status=s.end==End::None?Status::Playing:Status::Finished;return true;
    }
    void begin(const Provider& provider){
        view=Snapshot{};view.match=provider.snapshot().match;pending=false;
        status=Status::Connecting;if(!accept(provider.snapshot(),true))status=Status::Lost;
    }
    bool submit(Provider& provider,chess::Move m,Millis now){
        if(status!=Status::Playing||pending||view.end!=End::None)return false;
        if(!provider.send({view.match,view.revision,view.game.current().side,m},now))return false;
        pending=true;rejected=false;status=Status::Waiting;return true;
    }
    void disconnect(){if(status==Status::Playing||status==Status::Waiting)status=Status::Lost;}
    void reconnect(Millis now){if(status==Status::Lost){status=Status::Reconnecting;reconnectAt=now+500;}}
    void update(Provider& p,Millis now){
        p.poll(now);
        const auto& s=p.snapshot();
        if(status==Status::Reconnecting){
            if(now>=reconnectAt&&!accept(s,true))status=Status::Lost;
        }else if(status==Status::Playing||status==Status::Waiting){
            if(s.match!=view.match||s.revision<view.revision)return;
            if(s.revision!=view.revision){if(!accept(s))status=Status::Lost;}
            else if(s.clock.remaining[0]<=86400000&&s.clock.remaining[1]<=86400000&&s.clock.last>=view.clock.last)view.clock=s.clock;
        }
    }
};
inline bool archive(const Snapshot& s,int tc,premium::Library& library){
    if(!s.outcome||s.end==End::None||!s.game.cursor||tc<1||tc>=premium::controlCount)return false;
    premium::LibraryGame g;auto& m=g.meta;
    m.id=library.newId();m.source=premium::Source::Imported;m.event="Chess3DS local test";
    m.white="Test White";m.black="Test Black";m.outcome=s.outcome;m.control=tc;
    auto c=premium::controls[tc];
    m.timeControl=std::to_string(c.minutes*60)+"+"+std::to_string(c.increment);
    for(int i=0;i<2;++i)m.remaining[i]=s.clock.remaining[i];
    for(size_t i=1;i<=s.game.cursor;++i)g.moves.push_back(s.game.positions[i].last);
    return library.save(g);
}
}
