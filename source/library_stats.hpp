#pragma once
#include "library.hpp"
#include "records.hpp"
namespace premium {
inline PlayerData libraryStats(const PlayerData& baseline,const Library& library){
    PlayerData stats=baseline;stats.history.clear();
    library.scan([&](const LibraryMeta& m){
        if(m.source!=Source::Own||m.active||!m.outcome)return;
        stats.games++;int r=personalResult(m);
        if(r==1)stats.wins++;else if(r==2)stats.losses++;else stats.draws++;
        if(m.level>=0&&m.level<12){
            stats.levelPlayed[m.level]++;
            if(r==1)stats.levelWins[m.level]++;else if(r==2)stats.levelLosses[m.level]++;else stats.levelDraws[m.level]++;
        }
    });
    return stats;
}
}
