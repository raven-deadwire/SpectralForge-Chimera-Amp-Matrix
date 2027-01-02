#!/usr/bin/env python3
"""Generate production panel inventory from the reviewed Preparation definitions.

DSP status is an explicit production decision; panel review is not calibration.
"""
import json
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Preparation'))
from pedal_controls import hardware_panels


def quote(value):
    return json.dumps(value, ensure_ascii=True)


def generate():
    definitions = hardware_panels()
    # Public names are presentation only. The reviewed references and stable
    # model/control keys remain in Preparation and serialized parameter IDs.
    public_names = (
        'Empty', 'Green Howl', 'Aurum', 'Rodent', 'NoAmp DI', 'Onyx B3',
        'Clockwork 87', 'Red Squeeze', 'Optical', 'Falcon 76', 'Variable Mu',
        'Q Tide', 'Mu III', 'Mu III Down', 'Deep 82', 'Dynamic Wah',
        'Blackwing Pi', 'Full Circle', 'Bent II', 'Mammoth Wool', 'Fuzz Foundry',
        'Clean Lift', 'Rangecrown', 'Micro 133', 'Echo Pre', 'Linear Power',
        'Solar Drive', 'Obsession', 'Cross 104', 'Angry Blue', 'Manual Wah',
        'Graphic EQ', 'Azure Chorus', 'Spatial Chorus', 'Stone Phase',
        'Tidal Flange', 'Drift Vibrato', 'Pulse Tremolo', 'Mono Octaver', 'Spectral Octaver',
        # 1.4 PRE Expansion A (docs/PRE_EXPANSION_A_1_4.md). Model 40 onward
        # append their parameters after the released list (version hint 16).
        'Para EQ', 'Multi Comp', 'XXXIII', 'Power Wah', 'Bass Synth', 'Dreadful Peril',
        # 1.5 PRE Expansion B (docs/PRE_EXPANSION_B_1_5.md), version hint 17.
        '7th One', 'Q 535', 'Octave Fuzz', 'Violet Rage', 'Fire Drake', 'Red Arc',
        'Gilded DI', 'Deepstone')
    models = [('empty', 'Empty', 'EMPTY', [], True)]
    for family in ('drive', 'comp', 'filter', 'fuzz', 'boost'):
        for i in range(5):
            key = f'legacy.{family}.{i}'
            panel = definitions[key]
            models.append((key, panel['reference'], family.upper(), panel['controls'], True))
    def knob(key, label=None, lo=0, hi=1, initial=.5):
        return dict(id=key, label=label or key.upper(), minimum=lo, maximum=hi, initial=initial, step=.001, kind='knob')
    def choice(key, label, values, initial=0):
        return dict(id=key,label=label,initial=initial,options=values,kind='choice')
    models += [
        ('planned.sd1','Yellow Asym / SD-1 reference','DRIVE',[knob('drive'),knob('tone'),knob('level')],True),
        ('planned.ocd-v2','Obsession / OCD v2 reference','DRIVE',[knob('volume'),knob('drive'),knob('tone'),choice('peak','PEAK',['HP','LP'])],True),
        ('planned.distortion-plus','Plus / M104 reference','DRIVE',[knob('distortion'),knob('output')],True),
        # Circuit A/B labels preserve the original key and numeric route order:
        # A is the first control bank; B remains choice value 0.
        ('planned.jb2','Dual Circuit','DRIVE',[knob(f'{side}.{key}',f'{alias} {key.upper()}') for side,alias in (('boss','A'),('jhs','B')) for key in ('drive','tone','level')]+[choice('mode','MODE',['B','A','B / A toggle','B > A','A > B','PARALLEL']),choice('toggle','CHIMERA FOOT SWITCH',['B','A'])],True),
        ('planned.wah','Manual Wah / original DSP','WAH',[knob('position'),knob('range'),knob('q')],True),
        ('planned.pre-eq','PRE Graphic EQ / original DSP','EQUALIZER',[knob(f'band.{hz}',f'{hz} Hz',-12,12,0) for hz in ('31.25','62.5','125','250','500','1000','2000','4000','8000','16000')]+[knob('input','INPUT',-12,12,0),knob('output','OUTPUT',-12,12,0)],True),
    ]
    for i, name in enumerate(('Classic Chorus','Dimension','Stone Phase','Mistress Flange','Eddy Vibrato','Pulsar Tremolo')):
        models.append((f'pre.mod.{i}',f'PRE {name}','MODULATION',[knob('rate','RATE',.05,5,.7),knob('depth','DEPTH'),knob('mix','MIX',0,.7,.25)],True))
    for kind, names in (('mono',('dry','down1','down2')),('poly',('dry','down','up'))):
        title='Mono Octaver / tracking divider' if kind=='mono' else 'Spectral Octaver / experimental'
        models.append((f'planned.octaver-{kind}',title,'PITCH',[knob(x,initial=1 if i==0 else .5 if i==1 else 0) for i,x in enumerate(names)],True))
    models.append(('pre.paraeq','Para EQ / ParaEQ MKII reference','EQUALIZER',
        [c for band,label in (('low','LOW'),('mid','MID'),('high','HIGH')) for c in (knob(f'{band}.freq',f'{label} FREQ'),knob(f'{band}.gain',f'{label} GAIN',-15,15,0),choice(f'{band}.q',f'{label} Q',['WIDE','MEDIUM','NARROW'],1))]
        +[knob('boost','BOOST',0,30,10),choice('boost.on','BOOST ON',['OFF','ON'])],True))
    models.append(('pre.multicomp','Multi Comp / MultiComp reference','COMP',
        [knob('comp','COMP',1,5,3),knob('gain','GAIN',0,15,3),knob('sens','SENS',-25,6,-18),choice('mode','MODE',['NORMAL','MULTI-BAND','TUBESIM']),knob('balance','BALANCE',-6,6,0)],True))
    models.append(('pre.tightboost','Tight Boost / Fortin 33 reference','BOOST',[knob('boost','BOOST',0,22,11)],True))
    models.append(('pre.powerwah','Power Wah / Power Wah Boost reference','WAH',
        [knob('position','POSITION'),knob('boost','BOOST',0,40,10),choice('wah.on','WAH',['OFF','ON'],1),choice('boost.on','BOOST ON',['OFF','ON'])],True))
    models.append(('pre.basssynth','Bass Synth / MXR Bass Synth reference','PITCH',
        [knob('mix','MIX',initial=.7),knob('sub','SUB MIX',initial=.3),knob('cutoff','CUTOFF',initial=.45),knob('resonance','RESONANCE',initial=.3),
         knob('envelope','ENVELOPE',initial=.4),knob('mod','MOD',initial=0),choice('shape','SHAPE',['TRIANGLE','SAW','SQUARE'],1),choice('voice','VOICE',['OFF','ON'])],True))
    # Public name: never the alias Hammer (DEVELOPMENT_ROADMAP_2026_2027.md).
    models.append(('pre.dreadfulperil','Dreadful Peril / Heavy Menace reference','DRIVE',
        [knob('gain','GAIN',initial=.6),knob('weight','WEIGHT'),knob('output','OUTPUT',-24,6,-12),knob('low','LOW',-12,12,0),knob('mid','MID',-12,12,0),knob('high','HIGH',-12,12,0),
         knob('gate.threshold','GATE THRESHOLD',-80,-20,-60),knob('mid.freq','MID FREQ'),choice('mode','MODE',['LITE','HEAVY','HEAVIER'],1),choice('gate.on','GATE',['OFF','ON'],1)],True))
    models.append(('pre.seveneq','7th One / GE-7 reference','EQUALIZER',
        [knob(f'band.{hz}',label,-15,15,0) for hz,label in (('100','100 Hz'),('200','200 Hz'),('400','400 Hz'),('800','800 Hz'),('1600','1.6 kHz'),('3200','3.2 kHz'),('6400','6.4 kHz'))]
        +[knob('level','LEVEL',-15,15,0)],True))
    models.append(('pre.multiwah','Multi Wah / Cry Baby 535Q reference','WAH',
        [knob('position','POSITION'),choice('range','RANGE',['1','2','3','4','5','6'],2),knob('q','Q'),knob('boost','BOOST',0,16,8),choice('boost.on','BOOST ON',['OFF','ON'])],True))
    models.append(('pre.octavefuzz','Octave Fuzz / Slash Octave Fuzz reference','FUZZ',
        [knob('volume','VOLUME',-60,1.6,-6),knob('fuzz','FUZZ',initial=.6),knob('tone','TONE'),knob('sub','SUB OCTAVE'),knob('up','OCTAVE UP'),
         choice('sub.fuzz','SUB INTO FUZZ',['OFF','ON'],1),choice('up.on','OCTAVE UP ON',['OFF','ON']),knob('up.gain','UP GAIN',0,20,10),knob('up.tone','UP TONE')],True))
    models.append(('pre.violetrage','Violet Rage / Revv G3 reference','DRIVE',
        [knob('volume','VOLUME',-24,6,-12),knob('gain','GAIN'),knob('bass','BASS',-12,12,0),knob('middle','MIDDLE',-12,12,0),knob('treble','TREBLE',-12,12,0),
         choice('aggression','AGGRESSION',['OFF','RED','BLUE'],1)],True))
    models.append(('pre.firedrake','Fire Drake / Dracarys reference','DRIVE',
        [knob('volume','VOLUME',-24,6,-12),knob('gain','GAIN',initial=.6),knob('bass','BASS',-12,12,0),knob('mids','MIDS',-12,12,0),knob('treble','TREBLE',-12,12,0),
         choice('mode','MODE',['OPEN','TIGHT'])],True))
    # Order and names as PedalPitchBend::settings.
    bend_settings=['2 OCT UP','OCT UP','5TH UP','4TH UP','2ND DN','4TH DN','5TH DN','OCT DN','2 OCT DN','DIVE BOMB',
        '2ND UP-3RD UP','b3 UP-3RD UP','3RD UP-4TH UP','4TH UP-5TH UP','5TH UP-6TH UP','5TH UP-7TH UP','4TH DN-3RD DN','5TH DN-4TH DN','OCT DN-OCT UP',
        'DETUNE SHALLOW','DETUNE DEEP']
    models.append(('pre.pitchbend','Pitch Bend / Whammy reference','PITCH',
        [knob('position','TREADLE',initial=0),choice('setting','SETTING',bend_settings,1),choice('mode','MODE',['CLASSIC','CHORDS'])],True))
    # Owner banks append at hint 60, after both released board pages.
    models.append(('pre.gilded','Gilded DI','PREAMP',[
        knob('bass','BASS',0,18,0), knob('treble','TREBLE',0,20,0),
        knob('volume','JACK VOL',-60,12,0), knob('trim','TRIM',-18,18,0),
        choice('lowcut','LO CUT',['OFF','90 Hz']), choice('output','OUTPUT',['XLR','JACK'])],True))
    models.append(('pre.deepstone','Deepstone','PREAMP',[
        knob('gain','GAIN',0,24,0), knob('level','LEVEL',-60,12,0), knob('trim','TRIM',-18,18,0)],True))
    out = ['#pragma once', '// Generated by Tools/generate_pedal_catalog.py. Do not hand-edit panel definitions.', '#include <array>', '#include <atomic>', '#include <cmath>', '#include <juce_core/juce_core.h>', 'namespace spectralforge {', 'inline constexpr int releasedPedalBoardCapacity=5, pedalBoardCapacity=10, pedalMaxControls=12, pedalModelCount=54;', '// Models below this keep their parameters in the released layout; later ones append (PedalBoardParameters.h).', 'inline constexpr int releasedPedalModelCount=40;', 'struct PedalControlSpec { const char* id; const char* label; float minimum, maximum, initial, interval; bool connected; const char* choices; };', 'struct PedalModelSpec { const char* id; const char* name; const char* category; bool implemented; int controlCount; std::array<PedalControlSpec,pedalMaxControls> controls; };', 'inline constexpr std::array<PedalModelSpec,pedalModelCount> pedalModels{{']
    assert len(models) == len(public_names)
    for index, (key,name,category,controls,implemented) in enumerate(models):
        name = public_names[index]
        encoded=[]
        for c in controls:
            kind=c['kind']; options=c.get('options',[])
            minimum=c.get('minimum',0); maximum=c.get('maximum',len(options)-1 if options else 1)
            initial=c.get('initial',.5); interval=1 if kind in ('choice','toggle') else c.get('step',.001)
            connected=implemented
            # Variable Mu: linked stereo implementation uses the L bank. SEP/R bank
            # and AW-3 HUMAN/TEMPO are kept visible but are not falsely activated.
            if index==10 and (c['id']=='hw.link' or c['id'].startswith('hw.r.')): connected=False
            if index==15 and c['id']=='hw.mode': connected=False
            choices='|'.join(options) if options else ('OFF|ON' if kind=='toggle' else '')
            encoded.append('{'+','.join([quote(c['id']),quote(c['label']),str(float(minimum))+'f',str(float(maximum))+'f',str(float(initial))+'f',str(float(interval))+'f',str(connected).lower(),quote(choices)])+'}')
        out.append(' {'+','.join([quote(key),quote(name),quote(category),str(implemented).lower(),str(len(controls)),'{{'+','.join(encoded)+'}}'])+'},')
    out += ['}};', 'inline const PedalModelSpec& pedalModel(int model) { return pedalModels[(size_t)juce::jlimit(0,pedalModelCount-1,model)]; }', 'inline juce::String pedalControlID(int owner,int model,int control) { return "board"+juce::String(owner)+"_m"+juce::String(model)+"_"+juce::String(pedalModel(model).controls[(size_t)control].id).replaceCharacter(\'.\',\'_\'); }', 'inline juce::String pedalModelID(int owner) { return "board"+juce::String(owner)+"Model"; }', 'inline juce::String pedalBypassID(int owner,int model) { return "board"+juce::String(owner)+"_m"+juce::String(model)+"_bypass"; }', 'inline juce::String pedalOrderID(int position) { return "boardOrder"+juce::String(position); }', 'struct PedalInstanceState { int model{}; bool bypass{}; std::array<float,pedalMaxControls> controls{}; };']
    out += '''inline constexpr int pedalParallelSplit=pedalBoardCapacity/2;
static_assert(pedalBoardCapacity==2*pedalParallelSplit);
using PedalOrder=std::array<int,pedalBoardCapacity>;
inline constexpr PedalOrder defaultPedalOrder() noexcept {
    PedalOrder order{};
    for(int i=0;i<pedalBoardCapacity;++i)order[size_t(i)]=i;
    return order;
}
struct PedalBoardState {
    bool enabled{};
    int lowTap{2};
    PedalOrder order=defaultPedalOrder();
    std::array<PedalInstanceState,pedalBoardCapacity> instances{};
    bool parallel{};
    float blend{.5f}; // 0 = A, 1 = B
};
inline PedalInstanceState defaultPedalInstance(int model) {
    PedalInstanceState s;
    s.model=juce::jlimit(0,pedalModelCount-1,model);
    const auto& m=pedalModel(s.model);
    for(int i=0;i<m.controlCount;++i)s.controls[size_t(i)]=m.controls[size_t(i)].initial;
    return s;
}
// Keep the valid owners in place. Fill damaged or duplicate entries in ID order.
template<int count>
inline constexpr void repairPedalOrder(PedalOrder& order) noexcept {
    static_assert(count>0 && count<=pedalBoardCapacity);
    std::array<bool,count> seen{};
    for(int i=0;i<count;++i) {
        auto& id=order[size_t(i)];
        if(id<0 || id>=count || seen[size_t(id)])id=-1;
        else seen[size_t(id)]=true;
    }
    int unused=0;
    for(int i=0;i<count;++i)if(order[size_t(i)]<0) {
        while(seen[size_t(unused)])++unused;
        order[size_t(i)]=unused++;
    }
}
// Positions 0..4 retain their released permutation and host normalization.
// Each appended owner stores its insertion rank among owners 0 through itself.
// Its default rank is its own index, preserving old orders unmodified.
inline constexpr PedalOrder decodePedalOrder(PedalOrder stored) noexcept {
    repairPedalOrder<releasedPedalBoardCapacity>(stored);
    for(int owner=releasedPedalBoardCapacity;owner<pedalBoardCapacity;++owner) {
        const int rank=stored[size_t(owner)];
        if(rank<0 || rank>owner) {stored[size_t(owner)]=owner;continue;}
        for(int i=owner;i>rank;--i)stored[size_t(i)]=stored[size_t(i-1)];
        stored[size_t(rank)]=owner;
    }
    return stored;
}
inline constexpr PedalOrder encodePedalOrder(PedalOrder order) noexcept {
    repairPedalOrder<pedalBoardCapacity>(order);
    for(int owner=pedalBoardCapacity-1;owner>=releasedPedalBoardCapacity;--owner) {
        int rank=0;
        while(order[size_t(rank)]!=owner)++rank;
        for(int i=rank;i<owner;++i)order[size_t(i)]=order[size_t(i+1)];
        order[size_t(owner)]=rank;
    }
    return order;
}
inline void sanitisePedalBoard(PedalBoardState& state) noexcept {
    repairPedalOrder<pedalBoardCapacity>(state.order);
    state.lowTap=juce::jlimit(0,pedalBoardCapacity,state.lowTap);
    state.blend=std::isfinite(state.blend)?juce::jlimit(0.f,1.f,state.blend):.5f;
    for(auto& instance:state.instances) {
        if(instance.model<0 || instance.model>=pedalModelCount)instance.model=0;
        const auto& m=pedalModel(instance.model);
        for(int c=0;c<m.controlCount;++c) {
            auto& v=instance.controls[size_t(c)];
            const auto& p=m.controls[size_t(c)];
            v=std::isfinite(v)?juce::jlimit(p.minimum,p.maximum,v):p.initial;
        }
    }
}'''.splitlines()
    out += ['inline constexpr const char* pedalBoardDSPStatus="Experimental original DSP curves; hardware taper/circuit/capture matching is not verified. Variable Mu SEP/R controls and Dynamic Wah modes remain disabled. Spectral octaver adds 42.7-46.4 ms at supported rates and has limited low-chord tracking.";', '}']
    assert len(models)==54
    (ROOT/'Source/PedalBoardCatalog.h').write_text('\n'.join(out)+'\n')


if __name__=='__main__':
    generate()
