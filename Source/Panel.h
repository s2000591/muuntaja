// Included in the plugin translation unit.
constexpr int patches[][5]={{0,0,0,0,0},{82,0,0,14,0},{68,42,76,32,28},{98,79,55,49,86},{33,20,79,26,23}};
const Colour ink(0xff202c29), ivory(0xffffebbc);
struct Dials final:LookAndFeel_V4 {
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float v,float start,float end,Slider&)override{
        const float cx=x+w*.5f,cy=y+h*.5f,r=.39f*jmin(w,h);
        auto tick=[&](float a,float from,float to,float thick){
            float dx=std::sin(a)*r,dy=-std::cos(a)*r;
            g.drawLine(cx+from*dx,cy+from*dy,cx+to*dx,cy+to*dy,thick);
        };
        g.setColour(ink);
        for(int i=0;i<=20;++i)tick(start+(end-start)*i/20,1.08f,i%5?1.15f:1.26f,i%5?1.f:2.f);
        g.setColour(Colours::black.withAlpha(.3f));g.fillEllipse(cx-r,cy-r+4,r*2,r*2);
        g.setGradientFill(ColourGradient(Colour(0xff454842),cx,cy-r,Colour(0xff111410),cx,cy+r,false));
        g.fillEllipse(cx-r,cy-r,2*r,2*r);
        g.setColour(Colours::black.withAlpha(.58f));
        for(int i=0;i<48;++i)tick(i*.1308997f,.82f,.98f,1.6f);
        g.setColour(Colour(0xff20221f));g.fillEllipse(cx-.79f*r,cy-.79f*r,1.58f*r,1.58f*r);
        g.setColour(ivory);tick(start+(end-start)*v,.35f,.94f,3);
    }
};
class Panel final:public AudioProcessorEditor,private Timer {
    Instrument& synth;
    Dials style;
    Slider dial[9];
    std::unique_ptr<State::SliderAttachment> link[9];
    ComboBox menu;
    MidiKeyboardComponent piano;
    float level=0;
    int patch=-1;
    void timerCallback()override{
        level+=.32f*(std::sqrt(synth.peak.load())-level);
        repaint(590,12,225,104);
        int match=0;
        for(int i=0;i<5;++i){
            bool same=true;
            for(int j=0;j<5;++j)same&=std::abs(dial[j].getValue()-patches[i][j])<.05;
            if(same)match=i+1;
        }
        if(match!=patch){patch=match;menu.setSelectedId(match,dontSendNotification);}
    }
public:
    explicit Panel(Instrument& s):AudioProcessorEditor(s),synth(s),
        piano(s.keys,MidiKeyboardComponent::horizontalKeyboard){
        setSize(840,526);
        for(int i=0;i<9;++i){
            auto& d=dial[i];
            auto c=controls[i];
            d.setLookAndFeel(&style);
            d.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            d.setTextBoxStyle(Slider::TextBoxBelow,false,90,20);
            d.setColour(Slider::textBoxTextColourId,ink);
            d.setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
            d.setColour(Slider::textBoxBackgroundColourId,Colours::white.withAlpha(.17f));
            d.setTextValueSuffix(c.unit);
            d.setName(String::fromUTF8(c.label));
            addAndMakeVisible(d);
            d.setBounds(i<5?30+i*156:100+(i-5)*166,i<5?154:329,i<5?156:142,i<5?132:94);
            link[i]=std::make_unique<State::SliderAttachment>(s.state,c.id,d);
            d.setDoubleClickReturnValue(true,c.initial);
        }
        menu.addItemList({String::fromUTF8("Perusääni"),"Hehku","Iltavirta",String::fromUTF8("Täysi kuorma"),String::fromUTF8("Jälki")},1);
        menu.setTextWhenNothingSelected("Oma asetus");
        menu.setColour(ComboBox::backgroundColourId,ink);
        menu.onChange=[this]{
            int id=menu.getSelectedId();
            if(id>0)for(int j=0;j<5;++j){
                auto* param=synth.state.getParameter(controls[j].id);
                param->beginChangeGesture();
                param->setValueNotifyingHost(param->convertTo0to1(float(patches[id-1][j])));
                param->endChangeGesture();
            }
        };
        addAndMakeVisible(menu);menu.setBounds(314,51,170,31);
        addAndMakeVisible(piano);piano.setBounds(27,445,786,64);
        piano.setKeyWidth(21);piano.setLowestVisibleKey(36);
        piano.setColour(MidiKeyboardComponent::keyDownOverlayColourId,Colours::orange.withAlpha(.7f));
        timerCallback();startTimerHz(30);
    }
    ~Panel()override{stopTimer();for(auto& d:dial)d.setLookAndFeel(nullptr);}
    void paint(Graphics& g)override{
        g.fillAll(ink);
        g.setGradientFill(ColourGradient(Colour(0xffc7cfbc),0,0,Colour(0xff8e9e91),0,520,false));
        g.fillRoundedRectangle(6,6,828,514,8);
        g.setColour(ink);
        for(int x:{19,821})for(int y:{20,506}){
            g.fillEllipse(float(x-5),float(y-5),10,10);
            g.setColour(Colours::grey);g.drawLine(x-3,y+2,x+3,y-2,1.5f);g.setColour(ink);
        }
        g.setFont(FontOptions(35,Font::bold));g.drawText("MUUNTAJA",41,32,250,42,Justification::centredLeft);
        g.setFont(14.f);g.drawText("M  08    /    HURINASOITIN",44,75,240,20,Justification::centredLeft);
        g.drawText(String::fromUTF8("ÄÄNENSÄVY"),314,28,170,20,Justification::centredLeft);
        g.drawText("VIRTA",506,79,68,18,Justification::centred);
        g.fillEllipse(523,40,34,34);
        g.setGradientFill(ColourGradient(ivory,536,52,Colour(0xffd66c13),552,67,true));
        g.fillEllipse(528,45,24,24);
        g.setColour(ink);g.fillRoundedRectangle(596,21,200,86,7);
        g.setColour(ivory);g.fillRoundedRectangle(604,29,184,70,3);
        auto needle=[&](float a,float r,float q,float t){
            float dx=std::sin(a),dy=-std::cos(a);
            g.drawLine(696+r*dx,141+r*dy,696+q*dx,141+q*dy,t);
        };
        for(int i=0;i<=24;++i){
            g.setColour(i>19?Colour(0xffab4026):ink);
            needle(-.89f+1.78f*i/24,101,i%4?96:91,1.4f);
        }
        g.setColour(ink);g.setFont(12.f);g.drawText("KUORMA",655,61,82,16,Justification::centred);
        g.setColour(Colour(0xffaa381b));const float angle=-.89f+1.78f*level;needle(angle,98,43.f/std::cos(angle),2);
        g.setColour(ink);for(int y:{116,296,435})g.drawHorizontalLine(y,28,812);
        g.setFont(FontOptions(16,Font::bold));
        for(int i=0;i<9;++i)
            g.drawText(dial[i].getName(),dial[i].getX(),dial[i].getY()-25,dial[i].getWidth(),23,Justification::centred);
    }
};
