// Shared 1180 x 780 design surface. Native workspace and drag overlay
// coordinates stay together when the global mixer is folded away.
void ChimeraEditor::layoutChassis()
{
    const bool studio=isStudio(),board=isPedalStudio();
    signalPath->setStudio(studio);
    mixerButton.setToggleState(!studio,juce::dontSendNotification);
    mixerButton.setButtonText(studio?"MIXER":"STUDIO");
    mixerButton.setTooltip(studio?"Show the full mixer, presets and utilities":"Return to the studio with the current settings");
    mixerButton.setBounds(studio?juce::Rectangle<int>(1098,5,78,46):juce::Rectangle<int>(20,16,76,36));
    studioIn.setVisible(studio);studioOut.setVisible(studio);
    for(auto index:{0,6}) {
        auto& knob=globalSliders[size_t(index)];
        knob.setTextBoxStyle(juce::Slider::TextBoxBelow,false,studio?70:104,studio?16:22);
    }
    // The editor first lays out all workspaces on their released grid.
    // Translate that grid as a unit so hit targets, drag grips and meters agree.
    for(auto* child:canvas.getChildren()) {
        if(child==&boardPanel || child==&studioIn || child==&studioOut)continue;
        const int y=child->getY();
        if(y>=298 && y<743)
            child->setTransform(studio?juce::AffineTransform::translation(0.f,-float(studioLift)):juce::AffineTransform());
    }
    boardPanel.setStudio(board);
    if(!studio)return;
    signalPath->setBounds(199,1,895,53);
    globalSliders[0].setBounds(7,720,72,58);
    globalSliders[6].setBounds(1101,720,72,58);
    studioIn.setBounds(88,732,220,35);studioOut.setBounds(864,732,227,35);
    tunerOpen.setBounds(322,731,111,36);toneShortcut.setBounds(437,731,86,36);
    tap.setBounds(528,731,49,36);tempo.setBounds(582,735,128,28);
    midi.setBounds(724,731,51,36);info.setBounds(779,731,72,36);
    // The muted-input notice still takes precedence in Standalone.
    // Leave all interaction targets reachable while muted. The guide uses
    // the cable gap on PRE and the rack captions on the remaining pages.
    inputGuide.setBounds(board?juce::Rectangle<int>(320,114,540,60):juce::Rectangle<int>(246,57,688,40));
    if(inputGuide.isVisible())inputGuide.toFront(false);
    if(board) {
        boardPanel.setBounds(0,56,1180,662);
        for(auto* child:canvas.getChildren()) {
            if(child==&studioIn || child==&studioOut || child==&globalSliders[0] || child==&globalSliders[6]
               || child==&mixerButton || child==&boardPanel || child==signalPath.get() || child==&inputGuide
               || child==&tunerOpen || child==&toneShortcut || child==&midi || child==&tap || child==&tempo || child==&info)continue;
            if(child->isVisible()){
                if(std::none_of(folded.begin(),folded.end(),[child](auto& entry){return entry.getComponent()==child;}))
                    folded.emplace_back(child);
                child->setVisible(false);
            }
        }
        return;
    }
    // Preset transport, rig setup and utilities stay live in studio mode.
    presetPrevious.setBounds(38,99,25,30);presets.setBounds(66,99,224,30);presetNext.setBounds(293,99,25,30);
    presetLoad.setBounds(38,136,75,26);presetSave.setBounds(118,136,89,26);irLibraryButton.setBounds(212,136,106,26);
    compareA.setBounds(348,99,33,30);compareB.setBounds(384,99,33,30);
    copyAB.setBounds(420,99,55,30);matchAB.setBounds(478,99,66,30);
    headerAutoSet.setBounds(348,136,96,26);easyOpen.setBounds(448,136,96,26);
    // Keep the DUAL selector off the POST drag strip and the full-width
    // creative and synth workspaces. The mode selector always stays first.
    if(lastMode==1) {
        mode.setBounds(575,99,74,30);
        dualType.setTransform(juce::AffineTransform());
        dualType.setBounds(653,99,106,30);inputMode.setBounds(763,99,84,30);
    } else {
        mode.setBounds(575,99,152,30);inputMode.setBounds(733,99,114,30);
    }
    quality.setBounds(575,136,152,26);scale.setBounds(733,136,114,26);
    doublerOn.setBounds(878,99,99,30);doublerTime.setBounds(981,99,158,30);
    hostTempo.setBounds(878,136,125,26);metronome.setBounds(1008,136,131,26);
    for(size_t i=0;i<dynamicsEntries.size();++i)
        dynamicsEntries[i].setBounds(36+int(i%4)*106,647+int(i/4)*28,101,25);
    pitchOn.setBounds(488,647,100,25);transposeMode.setBounds(488,675,100,25);
    globalSliders[4].setBounds(595,644,86,62);
    pitchStatus.setBounds(688,648,162,24);
    callbackLoad.setBounds(865,647,272,24);outputLoudness.setBounds(864,675,271,21);
}

void ChimeraEditor::paintChassis(juce::Graphics& g)
{
    const auto gold=juce::Colour(0xffe3c28e);
    g.fillAll(juce::Colour(0xff0c0d0f));
    if(wordmark.isValid())g.drawImageWithin(wordmark,11,3,183,49,juce::RectanglePlacement::centred);
    g.setColour(gold.withAlpha(.72f));
    for(int y:{55,718})g.drawHorizontalLine(y,0.f,1180.f);
    for(int x:{315,717,1095})g.drawVerticalLine(x,x==1095?17.f:739.f,x==1095?39.f:759.f);
    if(isPedalStudio())return;

    juce::Graphics::ScopedSaveState rack(g);
    g.reduceClipRegion(0,56,1180,662);
    spectralforge::art::raster(g,spectralforge::art::Surface::workbench,{0,56,1180,662});
    g.setColour(juce::Colour(0xb308090a));g.fillRect(0,56,1180,662);
    for(auto shell:{juce::Rectangle<int>(17,68,1146,106),juce::Rectangle<int>(17,639,1146,69)}) {
        const float y=float(shell.getY()),h=float(shell.getHeight());
        juce::ColourGradient metal(juce::Colour(0xff383533),0,y,juce::Colour(0xff101112),0,y+h,false);
        metal.addColour(.06,juce::Colour(0xff201f1e));metal.addColour(.90,juce::Colour(0xff181819));
        g.setGradientFill(metal);g.fillRoundedRectangle(shell.toFloat(),5.f);
        g.setColour(juce::Colour(0xff60554b));g.drawRoundedRectangle(shell.toFloat(),5.f,1.f);
        for(int x:{26,1153})for(int top:{shell.getY()+10,shell.getBottom()-10}) {
            g.setGradientFill({juce::Colour(0xffc7ae8d),float(x)-3,float(top)-3,juce::Colour(0xff28211c),float(x)+2,float(top)+3,false});
            g.fillEllipse(float(x)-3,float(top)-3,6,6);
            g.setColour(juce::Colour(0xff0e0e0e));g.drawLine(float(x-2),float(top-1),float(x+2),float(top+1),1.2f);
        }
    }
    for(int x:{333,559,862}){g.setColour(juce::Colour(0xff49433c));g.drawVerticalLine(x,81,161);}
    for(int x:{472,853}){g.setColour(juce::Colour(0xff49433c));g.drawVerticalLine(x,648,700);}
    const auto caption=[&](const char* s,int x){text(g,s,x,75,250,20,11.5f,gold);};
    caption("PRESET",40);caption("COMPARE",350);caption("ROUTING   /   INPUT",577);caption("DOUBLER   /   CLOCK",879);
    text(g,juce::String(processor.getLatencySamples())+" SAMPLES",692,675,158,20,11.f,gold);
}
