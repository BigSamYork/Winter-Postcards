#include "route.hpp"
#include <cstdio>
#include <set>

int main() {
    std::set<std::pair<winter::Story,int>> reference;
    for (uint32_t seed=0;seed<32;++seed) {
        winter::Route route(seed);
        int previous=-1;
        for (int round=0;round<22;++round) {
            std::set<std::pair<winter::Story,int>> scenes;
            for (int i=0;i<41;++i) {
                auto card=route.next();
                if (winter::setting(card.plate)==previous) return 1;
                previous=winter::setting(card.plate);
                if (!scenes.emplace(card.story,card.plate).second) {
                    std::fprintf(stderr,"Duplicate story %d / plate %d in seed %u round %d\n",
                                 int(card.story),card.plate,seed,round);
                    return 1;
                }
            }
            if (reference.empty()) reference=scenes;
            if (scenes!=reference || !scenes.count({winter::Story::Quiet,1})) return 1;
        }
    }
    std::puts("All 41 distinct postcards appeared once in each of 704 shuffled rounds.");
    winter::JourneyClock clock(2033);
    std::set<uint32_t> visits;
    std::set<winter::Story> stories;
    std::set<int> plates;
    for (int i=0;i<4*3600*8;++i) {
        const auto card=clock.now.card;
        visits.insert(card.seed);stories.insert(card.story);plates.insert(card.plate);
        clock.tick(.125);
    }
    std::printf("Four-hour native route: %zu visits, %zu stories, %zu settings\n",
                visits.size(),stories.size(),plates.size());
    return visits.size()>115 && stories.size()==23 && plates.size()==30 ? 0 : 1;
}
