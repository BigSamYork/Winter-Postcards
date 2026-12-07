#include "../../Code/WinterJourney/route.hpp"
#include <cstdio>
#include <set>

int main() {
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
