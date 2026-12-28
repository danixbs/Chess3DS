#pragma once
#include "data.hpp"

namespace lichess {
// The Lichess endpoint has at most one observation per calendar day.
// Keep dates for the horizontal scale, even when a player skips months.
struct RatingHistory {
    struct Point {int day,rating;};
    struct Dot {int x,y;};
    static constexpr const char* labels[]={"Rapid","Blitz","Bullet","Classical","Correspondence","Puzzles"};
    static constexpr int windows[]={0,365,90,30};
    std::vector<Point> data[6];
    std::vector<Dot> line;
    int mode=0,period=0,low=0,high=0,first=0,last=0;
    string startDate,endDate;
    static int dayNumber(int y,int m,int d){
        if(y<2000||y>2100||m<0||m>=12||d<1)return -1;
        static constexpr int months[]={31,28,31,30,31,30,31,31,30,31,30,31};
        bool leap=y%4==0&&y!=2100;
        if(d>months[m]+(m==1&&leap))return -1;
        int offset=365*(y-2000)+(y-1997)/4;
        for(int i=0;i<m;i++)offset+=months[i]+(i==1&&leap);
        return offset+d-1;
    }
    static string date(int day){
        int y=2000,m=0;
        while(y<2100&&dayNumber(y+1,0,1)<=day)y++;
        while(m<11&&dayNumber(y,m+1,1)<=day)m++;
        char result[24];snprintf(result,sizeof(result),"%04d-%02d-%02d",y,m+1,day-dayNumber(y,m,1)+1);
        return result;
    }
    bool decode(json_t* response){
        *this=RatingHistory{};
        if(!json_is_array(response)||json_array_size(response)>64)return false;
        int available=-1;
        for(size_t j=0;j<json_array_size(response);++j){
            auto obj=json_array_get(response,j);
            auto key=premium::lowerText(str(obj,"name"));
            int k=0;
            while(k<6&&premium::lowerText(labels[k])!=key)++k;
            if(key=="puzzle")k=5;
            if(k>=6||!data[k].empty())continue;
            auto pts=get(obj,"points");
            if(!json_is_array(pts)||json_array_size(pts)>16000)return false;
            for(size_t n=0;n<json_array_size(pts);n++){
                auto raw=json_array_get(pts,n);
                if(json_array_size(raw)!=4)return false;
                int v[4]{};
                for(int f=0;f<4;f++){
                    auto a=json_array_get(raw,f);
                    if(!json_is_integer(a)||json_integer_value(a)<0||json_integer_value(a)>9999)return false;
                    v[f]=int(json_integer_value(a));
                }
                int day=dayNumber(v[0],v[1],v[2]);
                if(day<0||!v[3]||(!data[k].empty()&&day<=data[k].back().day))return false;
                data[k].push_back({day,v[3]});
            }
            if(!data[k].empty()&&(available<0||k<available))available=k;
        }
        if(available<0)return false;
        mode=available;plot();return true;
    }
    void next(){
        for(int i=0;i<6;i++){mode=(mode+1)%6;if(!data[mode].empty())break;}
        plot();
    }
    void plot(){
        line.clear();
        const auto& points=data[mode];
        if(points.empty())return;
        int end=points.back().day;
        int start=period?end-windows[period]+1:points.front().day;
        auto at=std::lower_bound(points.begin(),points.end(),start,[](Point a,int b){return a.day<b;});
        first=low=high=at->rating;last=points.back().rating;
        startDate=date(at->day);endDate=date(end);
        for(auto it=at;it!=points.end();++it){low=std::min(low,it->rating);high=std::max(high,it->rating);}
        int span=std::max(1,end-at->day);
        for(auto it=at;it!=points.end();++it){
            int x=at->day==end?380:58+322*(it->day-at->day)/span;
            int y=high==low?137:190-106*(it->rating-low)/(high-low);
            if(!line.empty()&&x-line.back().x<2)line.back().y=y;
            else line.push_back({x,y});
        }
    }
};
}
