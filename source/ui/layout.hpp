#pragma once
namespace ui {
struct Box {
    int x,y,w,h;
    constexpr bool contains(int px,int py)const{return px>=x&&px<x+w&&py>=y&&py<y+h;}
};
constexpr int topSize=29,touchSize=30,topX=(400-8*topSize)/2,topY=(240-8*topSize)/2;
constexpr Box board{(320-8*touchSize)/2,0,8*touchSize,8*touchSize};
constexpr int gap=4,pad=8,corner=6,iconSize=24,tabIcon=24,tabY=196;
constexpr Box tab(int i){return {64*i,tabY,64,240-tabY};}
constexpr Box back{6,3,36,32};
constexpr Box card(int i,int count){
    int step=(tabY-38)/count;
    return {pad,38+i*step,320-2*pad,step-gap};
}
constexpr Box option(int i){return {12,47+i*36,296,32};}
constexpr Box localMenu{2,6,36,50},link{282,6,36,50},cancel{12,207,296,29};
constexpr Box promotion(int i){return {12+75*i,79,71,100};}
constexpr Box row(int i,int y,int step,int h){return {12,y+i*step,296,h};}
constexpr Box lesson(int i){return row(i,61,22,20);}
constexpr Box entry(int page,int i){
    switch(page){
        case 13:return {12+(i%2)*150,68+(i/2)*36,146,32}; // time controls
        case 15:return i==6?Box{155,42,153,25}:row(i,69,25,22); // pause
        case 16:return row(i,144,33,29); // game details
        case 21:return row(i,74,34,31); // library
        case 22:return row(i,72,34,30); // game actions
        case 27:case 28:return row(i,67,29,26); // filters and storage
        default:return row(i,72,36,32); // colour, bot, board and audio
    }
}
constexpr Box libraryBar(int i){
    constexpr int x[]={0,80,150,220,320};
    return {x[i]+2,213,x[i+1]-x[i]-4,26};
}
constexpr Box sideButton(int i){
    constexpr Box boxes[]={{2,8,36,48},{2,88,36,48},{2,160,36,48},{282,8,36,48},
                           {282,66,36,39},{282,110,36,35},{282,150,36,42},{282,197,36,39}};
    return boxes[i];
}
constexpr Box botCard(int id){return {8+154*(id%2),39+35*(id/2),150,33};}
constexpr Box chooseBot{10,215,300,24};
constexpr Box soundRow(int i){return row(i,52,25,23);}
constexpr Box volumeTouch{144,77,112,23};
constexpr Box footer{12,216,90,23};
}
