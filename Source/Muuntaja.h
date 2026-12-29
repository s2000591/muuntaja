#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace syn
{
constexpr double kPi = 3.14159265358979323846;
inline double mtof (double note) { return 440.0 * std::pow (2.0, (note - 69.0) / 12.0); }
struct Rng
{
    uint32_t s = 1;
    explicit Rng (uint32_t seed = 1) { seedWith (seed); }
    void seedWith (uint32_t seed) { s = seed * 2654435761u + 0x9E3779B9u; if (s == 0) s = 1; next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    double uni() { return (double) (next() >> 8) * (1.0 / 16777216.0); }
    double bi() { return uni() * 2.0 - 1.0; }
};

class Muuntaja
{
public:
    struct P
    {
        static constexpr double hum=.7, load=.24;
        double glow=0, coupling=0, memory=0, mains=0, demand=0;
        double width=.29, a=.064, r=.195, volDb=-10;
    };

    void prepare(double sampleRate) { fs=sampleRate; reset(); }
    void reset() {
        heat=bus=power=drift=time=bend=panClock=0;
        tails={}; slot=0; voices={}; age=0; pedal=false;
        rng.seedWith(41);
    }
    void set(const P& np) { p=np; vol=std::pow(10.,p.volDb/20.); }
    void noteOn(int n, float vel)
    {
        Voice* v=nullptr;
        for(auto& x:voices) if(x.note<0 && x.amp<.001) {v=&x;break;}
        if(!v) {
            v=&*std::min_element(voices.begin(),voices.end(),[](auto& a,auto& b){
                if((a.note<0)!=(b.note<0)) return a.note<0;
                if(a.note<0) return a.amp<b.amp;
                if(a.latched!=b.latched) return a.latched;
                return a.age<b.age;
            });
            v->amp=0;
        }
        v->age=++age; v->latched=false;
        v->note=n; v->vel=.5+.5*vel; v->f=mtof(n); v->pan=rng.bi();
        panClock=1;
    }
    void noteOff(int n) {
        for(auto& v:voices) if(v.note==n && !v.latched) {
            if(pedal) v.latched=true;
            else release(v);
        }
    }
    void sustain(bool down) {
        pedal=down;
        if(!down) for(auto& v:voices) if(v.latched) release(v);
    }
    void allOff() {
        pedal=false;
        for(auto& v:voices) if(v.note>=0) release(v);
    }
    void pitchBend(double v) { bend=v*2; }
    void render(float* L,float* R,int n)
    {
        const double att = 1.0 - std::exp (-1.0 / (std::max (0.002, p.a) * fs)), rel = 1.0 - std::exp (-1.0 / (std::max (0.005, p.r) * fs));

        const double decay=std::exp(-1.0/(fs*1.12)), rise=1-std::exp(-1.0/(fs*.105));
        const double warm=1-std::exp(-1.0/(fs*2.7)), sag=1-std::exp(-1.0/(fs*.075));
        const double bendMul = std::pow (2.0, bend / 12.0);
        for (int i = 0; i < n; ++i)
        {
            double l = 0, r = 0;
            double sum=0, squares=0, strength=0;
            for (const auto& v:voices) {
                strength+=v.amp*v.vel;
                sum+=v.amp;
                squares+=v.amp*v.amp;
            }
            heat+=warm*(std::min(1.0,.62*strength)-heat);
            power+=sag*(std::clamp((sum-1.0)*.46,0.,1.)-power);
            const double overlap=std::clamp(.65*(sum*sum-squares),0.,1.);
            const double load=p.demand*power;
            const double field=p.coupling*overlap*std::tanh(1.25*bus);
            time+=1/fs;
            const double u=p.mains*(.54*std::sin(2*kPi*.231*time)+.29*std::sin(2*kPi*.137*time+.31)+.17*std::sin(2*kPi*.81*time));
            drift+=.0006*(u-drift);
            double flux=0;
            for (auto& v : voices)
            {
                const double tgt = v.note >= 0 ? 1.0 : 0.0;
                v.amp += (tgt > v.amp ? att : rel) * (tgt - v.amp);
                if (v.amp < 1e-5) continue;
                v.ph += v.f * bendMul * (1.0+.0036*drift) / fs; v.ph -= std::floor (v.ph);
                const double w = 2 * kPi * v.ph;
                // hurina: parittomat yläsävelet + magnetostriktio (2f) + kuorman kyllästys
                double h = std::sin (w) + 0.35 * std::sin (3 * w) + 0.18 * std::sin (5 * w) + 0.08 * std::sin (7 * w);
                h += 0.6 * std::sin (2 * w + 0.3) * (0.5 + p.load);
                flux+=std::sin(w)*v.amp*v.vel;
                h+=p.glow*heat*(.23*std::sin(3*w)+.135*std::sin(5*w)+.08*std::sin(9*w));
                // Shared flux acts on even partials. It cannot retune the oscillators.
                h+=field*(.28*std::sin(2*w+.2)+.16*std::sin(4*w));
                const double drive = 1.0 + 8.0 * p.load * p.load + load*2.7;
                h = std::tanh (h * drive * 0.5) / std::tanh (0.5 * drive) * 0.8;
                double s=p.hum*h;
                s *= v.amp * v.vel * 0.4;
                l += s * (1.0 - v.pan*p.width); r += s * (1.0 + v.pan*p.width);
            }
            bus+=.14*(flux-bus);
            for(auto& t:tails) {
                if(t.level<1.e-5)continue;
                t.phase+=t.hz* bendMul/fs; t.phase-=std::floor(t.phase);
                t.level*=decay; t.attack+=rise*(1.-t.attack);
                const double a=2*kPi*t.phase;
                const double v=p.memory*.144*t.attack*t.level*(std::sin(a)+.21*std::sin(2*a+.3));
                l+=v*(1-t.pan*p.width);r+=v*(1+t.pan*p.width);
            }
            if(load>0){
                const double d=1.5+load*2.;
                auto sat=[=](double a){return (1.-.52*load)*a+.52*load*std::tanh(a*d)/d;};
                l=sat(l);r=sat(r);
            }
            l*=1+.117*drift;r*=1+.117*drift;
            // Match the random pan sequence in the original Iltavirta render.
            if(panClock>1e-4) {
                rng.next(); rng.next(); rng.next();
                panClock*=.997;
            }
            rng.next();
            L[i] = (float) (l * vol); R[i] = (float) (r * vol);
        }
    }

private:
    struct Voice {
        int note=-1;
        double f=50,ph=0,amp=0,vel=1,pan=0;
        uint64_t age=0;
        bool latched=false;
    };
    void release(Voice& v) {
        tails[slot++%tails.size()]={v.ph,v.f,v.amp*v.vel*p.hum,v.pan,0.};
        v.note=-1; v.latched=false; panClock=std::max(.5,panClock);
    }
    double fs=48000,vol=.316227766,bend=0,panClock=0;
    uint64_t age=0;
    bool pedal=false;
    P p;
    std::array<Voice,8> voices{};
    struct Tail {double phase=0,hz=0,level=0,pan=0,attack=0;};
    std::array<Tail,16> tails{};
    unsigned slot=0;
    double heat=0,bus=0,power=0,drift=0,time=0;
    Rng rng;
};
} // namespace syn

