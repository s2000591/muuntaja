#include <cstdlib>
#include "../Source/Muuntaja.h"
#include <iostream>

int main(){
    for(double fs:{44100.,48000.,96000.}){
        syn::Muuntaja engine;
        engine.prepare(fs);
        syn::Muuntaja::P p;
        p.glow=p.coupling=p.mains=p.memory=p.demand=1;
        p.width=1; p.volDb=3;
        engine.set(p);
        float l[257],r[257];
        auto block=[&]{
            engine.render(l,r,257);
            float peak=0;
            for(auto ch:{l,r})for(int i=0;i<257;++i){
                if(!std::isfinite(ch[i]))std::abort();
                peak=std::max(peak,std::abs(ch[i]));
            }
            return peak;
        };
        if(block()!=0)return 1;
        engine.sustain(true);
        for(int i=0;i<64;++i){
            engine.noteOn(36+i,.85f);
            engine.pitchBend(i%2?-1:1);
            block();
            engine.noteOff(36+i);
        }
        for(int i=0;i<100;++i)block();
        if(block()<.01)return 2;
        engine.sustain(false);
        for(int i=0;i<fs*14/257;++i)block();
        if(block()!=0)return 3;
        engine.noteOn(64,1);block();engine.reset();
        if(block()!=0)return 4;
        std::cout<<fs<<" Hz OK\n";
    }
}
