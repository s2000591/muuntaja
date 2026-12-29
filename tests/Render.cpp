#include <juce_audio_utils/juce_audio_utils.h>
using namespace juce;
int main(){
    ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<AudioProcessor> p(createPluginFilter());
    p->prepareToPlay(48000,512);
    AudioBuffer<float> out(2,512);
    MidiBuffer midi;
    midi.addEvent(MidiMessage::noteOn(1,60,0.8f),120);
    p->processBlock(out,midi);
    if(out.getMagnitude(0,120)!=0 || out.getMagnitude(120,392)<=0)return 1;
    auto* a=p->getParameters()[0];
    a->setValueNotifyingHost(.7f);
    MemoryBlock data;
    p->getStateInformation(data);
    a->setValueNotifyingHost(0);
    p->setStateInformation(data.getData(),int(data.getSize()));
    if(std::abs(a->getValue()-.7f)>.001f)return 2;
    midi.addEvent(MidiMessage::noteOff(1,60),0);
    for(int i=0;i<400;++i)p->processBlock(out,midi);
    if(out.getMagnitude(0,512)>1.e-5f)return 3;
    a->setValueNotifyingHost(0);
    std::unique_ptr<AudioProcessorEditor> panel(p->createEditorIfNeeded());
    auto img=panel->createComponentSnapshot(panel->getLocalBounds());
    p->editorBeingDeleted(panel.get());
    FileOutputStream file(File::getCurrentWorkingDirectory().getChildFile("Muuntaja.png"));
    if(!file.openedOk())return 4;
    file.setPosition(0);file.truncate();
    return PNGImageFormat().writeImageToStream(img,file)?0:5;
}
