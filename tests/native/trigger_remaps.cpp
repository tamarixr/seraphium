#include "trigger_remaps.h"
#include <array>
#include <random>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <algorithm>
using Tables=std::vector<std::unordered_map<int,int>>;
using Fields=std::array<int,6>;
static void apply(const std::vector<int>& keys,const Tables& tables,Fields& fields,std::unordered_map<int,int>& undo) {
    for(size_t i=0;i+1<keys.size();++i)for(size_t f=0;f<fields.size();++f) {
        auto value=tables[keys[i]].find(fields[f]);
        if(value!=tables[keys[i]].end()) {undo.emplace(int(f),fields[f]);fields[f]=value->second;}
    }
}
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"trigger contract failed at %d\n",__LINE__);return 1;}}while(0)
int main() {
    CHECK(seraphium::triggerRemapEligible(901) && seraphium::triggerRemapEligible(1007));
    CHECK(seraphium::triggerRemapEligible(1049) && seraphium::triggerRemapEligible(1268));
    CHECK(!seraphium::triggerRemapEligible(2068) && !seraphium::triggerRemapEligible(-1));
    std::mt19937 rng(173061);
    for(unsigned trial=0;trial<10000;++trial) {
        Tables tables(12);
        for(auto& table:tables)if(rng()%3==0)for(unsigned j=0;j<20;++j)table[int(rng()%50)-10]=int(rng()%50)-10;
        std::vector<int> keys,compact;
        for(unsigned j=0;j<3+rng()%30;++j)keys.push_back(rng()%tables.size());
        keys.push_back(-9999); // The sentinel is deliberately not a table index.
        Fields a{},b{};for(auto& f:a)f=int(rng()%50)-10;b=a;
        std::unordered_map<int,int> ua{{0,900}},ub=ua;
        apply(keys,tables,a,ua);
        const bool changed=seraphium::compactRemapKeys(keys,tables,compact);
        apply(changed?compact:keys,tables,b,ub);
        CHECK(a==b && ua==ub);
        if(changed)CHECK(compact.back()==keys.back());
    }
    Tables tables(64);std::vector<int> compact;
    CHECK(!seraphium::compactRemapKeys({0,1,-1,9},tables,compact));
    CHECK(!seraphium::compactRemapKeys({0,1,64,9},tables,compact));
    CHECK(!seraphium::compactRemapKeys({0,1,9},tables,compact));
    std::vector<int> tooMany(4097,0);CHECK(!seraphium::compactRemapKeys(tooMany,tables,compact));
    volatile int sink=0;
    for(unsigned emptyEvery:{1u,2u,0u}) {
        for(unsigned i=0;i<64;++i) {
            tables[i].clear();
            if(emptyEvery==0 || i%emptyEvery!=0)for(int j=0;j<128;++j)tables[i][j]=(j+1)%128;
        }
        std::vector<int> keys;for(int i=0;i<64;++i)keys.push_back(i);keys.push_back(-1);
        std::vector<double> times[2];
        for(unsigned trial=0;trial<9;++trial)for(unsigned order=0;order<2;++order) {
            const unsigned mode=(trial+order)%2;
            for(unsigned warm=0;warm<128;++warm){Fields fields{};std::unordered_map<int,int> undo;std::vector<int> local;if(mode && seraphium::compactRemapKeys(keys,tables,local))apply(local,tables,fields,undo);else apply(keys,tables,fields,undo);sink=fields[0];}
            const auto begin=std::chrono::steady_clock::now();
            for(unsigned n=0;n<10000;++n) {
                Fields fields{};fields.fill(n%128);std::unordered_map<int,int> undo;
                std::vector<int> local;
                if(mode && seraphium::compactRemapKeys(keys,tables,local))apply(local,tables,fields,undo);
                else apply(keys,tables,fields,undo);
                sink=fields[0];
            }
            const auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count()/10000;
            times[mode].push_back(us);
        }
        for(unsigned i=0;i<9;++i)std::printf("REMAP_TRIAL,%u,%u,%.4f,%.4f\n",emptyEvery,i,times[0][i],times[1][i]);
        for(auto& t:times)std::sort(t.begin(),t.end());
        std::printf("Remap emptyEvery %u original %.4f us compact %.4f us ratio %.3f\n",emptyEvery,times[0][4],times[1][4],times[1][4]/times[0][4]);
    }
    std::puts("10000 remap chains matched fields and first-value undo; sentinel, bounds and duplicate order passed");
    return sink==-999;
}
