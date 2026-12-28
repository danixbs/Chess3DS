#include "../english.hpp"
#pragma once
#include "layout.hpp"
namespace ui {
enum Icon {Play,Globe,Robot,Friends,Puzzle,Learn,Train,Watch,Community,History,Book,Analysis,
    Profile,Stats,Settings,More,Clock,Back,Wifi,Search,Flag,Draw,Count};
enum Action {Computer,Live,Resume,Library,OpenPuzzles,PickLevel,Progress,OpenBook,Review,
    Filters,Import,Archive,Personal,Lookup,Public,Prefs,About,Level,Side,Time,Start,
    Edit,Results,Sound,Board,Storage,Linked,Refresh,Lab,LocalStart,LocalTime,ThinkTime,



    WatchHub,ExploreHub,Endings,Appearance,Palette};
struct Card {Icon icon;const char* title;Action action;const char* subtitle="";};
}
namespace hub {
using namespace ui;
enum Section {Home,PlaySetup,ProfilePage,Games,SettingsPage,Online,Training,Puzzles,Extras,LivePage,TestSetup,AppearancePage};
inline constexpr Section order[]={Home,Puzzles,Training,Games,Extras};

inline constexpr const char* publicLabel="Lichess";



inline constexpr const char* names[]={"Play","Computer","My profile","My games","Settings",publicLabel,"Learn","Puzzles","More","Play online","Pass & play",en::appearance};
constexpr int count=sizeof(order)/sizeof(*order);
inline int root(int section){
    switch(section){
        case PlaySetup:case LivePage:case TestSetup:return Home;
        case AppearancePage:case Online:case SettingsPage:case ProfilePage:return Extras;
        default:return section;
    }
}
inline int slot(int section){
    for(int i=0;i<count;i++)if(order[i]==root(section))return i;
    return 0;
}
inline int parent(int section){return section==AppearancePage?int(SettingsPage):root(section);}
inline constexpr Card home[]={{Robot,"Computer",Computer,"Offline game"},{Globe,"Play online",Live,publicLabel},{Friends,"Local multiplayer",Lab,"Pass & play"},{History,"My games",Library}};
inline constexpr Card resume[]={{Play,"Resume game",Resume},{Robot,"Play computer",Computer},{Globe,"Play online",Live,publicLabel},{Friends,"Local multiplayer",Lab,"Pass & play"},{History,"My games",Library}};
inline constexpr Card setup[]={{Robot,"Opponent",Level},{ui::Profile,"Your color",Side},{Clock,"Time control",Time},{Play,"Start game",Start}};
inline constexpr Card profile[]={{ui::Profile,"Edit name",Edit},{Stats,"Game statistics",Results},{Train,"Training progress",Progress}};
inline constexpr Card games[]={{History,"My games",Library,"Replay & export"},{Globe,"Online games",Archive},{Search,"Filters",Filters},{Book,"Import PGN",Import}};
inline constexpr Card settings[]={



    {Wifi,"Audio & volume",Sound},{Play,en::appearance,Appearance},{ui::Profile,"Profile & storage",Storage},{Clock,"Bot thinking time",ThinkTime}};
inline constexpr Card appearance[]={{Settings,en::palette,Palette},{Play,en::boardStyle,Board}};



inline constexpr Card lichessLearn[]={{Book,"Opening training",OpenBook},{Analysis,"Analysis & explorer",ExploreHub},{Train,"Endgame training",Endings},{Analysis,"Game review",Review},{Stats,"Training progress",Progress}};
inline constexpr Card learn[]={{Book,"Opening training",OpenBook},{Analysis,"Analysis board",ExploreHub},{Train,"Endgame training",Endings},{Analysis,"Game review",Review},{Stats,"Training progress",Progress}};
inline constexpr Card puzzles[]={{Puzzle,"Solve puzzles",OpenPuzzles},{Train,"Difficulty",PickLevel},{Stats,"Results",Progress}};
inline constexpr Card lichessMore[]={{ui::Profile,"Profile",Personal},{Globe,"Lichess",Public,"Account & play"},{Watch,"Watch",WatchHub,"Lichess TV"},{Settings,"Settings",Prefs},{More,"About Chess3DS",About}};



inline constexpr Card testSetup[]={{Clock,"Time control",LocalTime},{Friends,"Start game",LocalStart,"Pass & play"}};
struct Items {const Card* data;int count;template<size_t N> constexpr Items(const Card (&a)[N]):data(a),count(N){}};
inline Items items(int n,bool playing){
    switch(n){
        case Home:if(playing)return resume;return home;
        case PlaySetup:return setup;
        case ProfilePage:return profile;
        case Games:return games;
        case SettingsPage:return settings;
        case AppearancePage:return appearance;



        case Training:return learn;
        case Puzzles:return puzzles;

        case Extras:return lichessMore;



        default:return testSetup;
    }
}
}
