#pragma once
#include <atomic>
#include <string>
namespace classic {
struct Result {
    int score=0,actual=0,depth=0;
    std::string bestLine,playedLine;
};
bool analyze(const std::string& fen,const std::string& played,std::atomic<bool>& cancel,
             unsigned budgetMs, unsigned long long (*clockMs)(), Result& result);
}
