#include <juce_audio_utils/juce_audio_utils.h>
#include "Muuntaja.h"
using namespace juce;
using State=AudioProcessorValueTreeState;
namespace {
struct Control { const char *id,*label,*unit; float lo,hi,step,initial,skew; };
constexpr Control controls[]={
    {"glow","Hehku"," %",0,100,.1f,0,1},
    {"coupling","Kytkentä"," %",0,100,.1f,0,1},
    {"memory","Jälkimagnetismi"," %",0,100,.1f,0,1},
    {"mains","Verkkojännite"," %",0,100,.1f,0,1},
    {"demand","Kuormitus"," %",0,100,.1f,0,1},
    {"attack","Nousu"," ms",2,1200,1,64,.4f},
    {"release","Hiipuminen"," ms",5,1600,1,195,.5f},
    {"width","Leveys"," %",0,100,.1f,29,1},
    {"output","Taso"," dB",-60,3,.1f,-10,1}
};
State::ParameterLayout layout(){
    State::ParameterLayout params;
    for(auto c:controls)
        params.add(std::make_unique<AudioParameterFloat>(ParameterID(c.id,1),String::fromUTF8(c.label),
            NormalisableRange<float>(c.lo,c.hi,c.step,c.skew),c.initial,
            AudioParameterFloatAttributes().withLabel(c.unit)));
    return params;
}
class Instrument final: public AudioProcessor {
public:
    State state{*this,nullptr,"Muuntaja",layout()};
    MidiKeyboardState keys;
    std::atomic<float> peak{0};
    Instrument():AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)){
        for(int i=0;i<9;++i) raw[i]=state.getRawParameterValue(controls[i].id);
    }
    const String getName()const override{return "Muuntaja";}
    bool acceptsMidi()const override{return true;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 19;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    void getStateInformation(MemoryBlock& b)override{
        if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,b);
    }
    void setStateInformation(const void* data,int size)override{
        if(auto xml=getXmlFromBinary(data,size))
            if(xml->hasTagName("Muuntaja"))state.replaceState(ValueTree::fromXml(*xml));
    }
    bool isBusesLayoutSupported(const BusesLayout& b)const override{
        return b.getMainOutputChannelSet()==AudioChannelSet::stereo();
    }
    void prepareToPlay(double sr,int)override{
        engine.prepare(sr);keys.reset();rate=sr;first=true;peak=0;
    }
    void releaseResources()override{engine.reset();}
    void reset()override{engine.reset(); keys.reset();first=true;peak=0;}
    void processBlock(AudioBuffer<float>& out,MidiBuffer& midi)override{
        ScopedNoDenormals guard;
        int n=out.getNumSamples(),pos=0;
        out.clear();
        if(n==0||out.getNumChannels()<2)return;
        keys.processNextMidiBuffer(midi,0,n,true);
        float* l=out.getWritePointer(0);
        float* r=out.getWritePointer(1);
        for(int i=0;i<9;++i)target[i]=raw[i]->load();
        if(first){current=target;first=false;}
        auto until=[&](int end){
            while(pos<end){
                int count=jmin(16,end-pos);
                double mix=1-std::exp(-count/(.012*rate));
                for(int i=0;i<9;++i)current[i]+=mix*(target[i]-current[i]);
                auto& v=current;
                engine.set({v[0]*.01,v[1]*.01,v[2]*.01,v[3]*.01,v[4]*.01,
                            v[7]*.01,v[5]*.001,v[6]*.001,v[8]});
                engine.render(l+pos,r+pos,count);
                pos+=count;
            }
        };
        for(auto event:midi){
            if(event.numBytes>3)continue;
            until(jlimit(0,n,event.samplePosition));
            auto m=event.getMessage();
            if(m.isNoteOn())engine.noteOn(m.getNoteNumber(),m.getFloatVelocity());
            else if(m.isNoteOff())engine.noteOff(m.getNoteNumber());
            else if(m.isPitchWheel())engine.pitchBend((m.getPitchWheelValue()-8192)/8192.);
            else if(m.isControllerOfType(64))engine.sustain(m.getControllerValue()>=64);
            else if(m.isAllSoundOff())engine.reset();
            else if(m.isAllNotesOff())engine.allOff();
            else if(m.isControllerOfType(121)){engine.sustain(false);engine.pitchBend(0);}
        }
        until(n);midi.clear();
        float top=0;
        for(auto buf:{l,r})for(int i=0;i<n;++i){
            float a=std::abs(buf[i]);
            if(a>.82f)buf[i]=std::copysign(.82f+.16f*std::tanh((a-.82f)/.16f),buf[i]);
            top=jmax(top,std::abs(buf[i]));
        }
        peak.store(jmax(top,peak.load()*float(std::exp(-n/(.18*rate)))));
    }
private:
    syn::Muuntaja engine;
    std::atomic<float>* raw[9]{};
    std::array<double,9> target{},current{};
    double rate=48000;
    bool first=true;
};
#include "Panel.h"
AudioProcessorEditor* Instrument::createEditor(){return new Panel(*this);}
}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument;}
