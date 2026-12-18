#pragma once
#include <cstdint>
#include <array>
#include <cmath>
#include <limits>

// What the POST reverb's added controls ask of the DSP (docs/POST_REVERB_CONTROLS.md).
// No JUCE types: SpatialModules.h is built by targets that link the DSP module only.
namespace spectralforge {
inline constexpr float reverbPreDelayMaxMs = 200.f, reverbLowCutMinHz = 20.f, reverbLowCutMaxHz = 500.f, reverbWidthMax = 2.f;
// DECAY (docs/POST_REVERB_DECAY.md): below the minimum SIZE sets the decay, as it always did.
inline constexpr float reverbDecayMinSeconds = .2f, reverbDecayMaxSeconds = 20.f;

// What the audio thread reads for one slot's reverb.
struct ReverbControls {
    float preDelayMs{0.f};   // 0 = no pre-delay
    float lowCutHz{20.f};    // 20 Hz = off
    float tone{0.f};         // -1 dark .. +1 bright, 0 = flat
    float width{1.f};        // 0 mono .. 1 as made .. 2 wide
    bool freeze{false};      // hold the tail, take no new input
    // The tempo shape (docs/POST_REVERB_SHAPE.md): the reverb's level follows a shape that repeats with the tempo.
    int shape{0};            // reverbShapeOff .. reverbShapeDuck
    float shapeDepth{1.f};   // 0 = no effect .. 1 = the whole shape
    int shapeLength{2};      // index into reverbShapeBeats
    double tempo{120.};      // beats per minute
    double ppq{std::numeric_limits<double>::quiet_NaN()};   // the host's quarter-note position at the block's first frame while it plays, else NaN
    // More of the tempo shape (docs/POST_REVERB_SHAPE_MORE.md).
    bool shapeInSeconds{false};  // the pass is shapeSeconds long and runs freely, whatever the tempo
    float shapeSeconds{1.f};     // reverbShapeMinSeconds .. reverbShapeMaxSeconds
    float shapeCurve{0.f};       // -1 soft .. 0 as drawn .. +1 hard
    float shapeMorph{0.f};       // -1 .. +1: the reverb's tone follows the shape; 0 = not at all
    // Character (docs/POST_REVERB_CHARACTER.md): the sound of an early digital reverb, on the reverb only.
    int converter{0};        // reverbConverterOff .. reverbConverterLate: the bandwidth and sample rate of an older converter
    float dirt{0.f};         // 0 = none .. 1: fewer bits
    float drift{0.f};        // 0 = none .. 1: slow pitch drift
    // Shimmer (docs/POST_REVERB_SHIMMER.md): what the reverb hears gains a copy of itself moved up or down in pitch.
    float shimmer{0.f};      // 0 = none .. 1
    int shimmerInterval{0};  // index into reverbShimmerRatios
    // Key (docs/POST_REVERB_KEY.md): the reverb rings on the notes of a key.
    float keyAmount{0.f};    // 0 = none .. 1: only the resonators are heard
    int keyRoot{0};          // 0 = C .. 11 = B
    int keyScale{0};         // index into reverbKeyScales
    float keyTuneCents{0.f}; // -50 .. +50
    float keyRing{.5f};      // 0 = broad .. 1 = narrow, ringing long
    bool keyAuto{false};     // the key is found from the playing (docs/POST_REVERB_KEY_AUTO.md), once it has been
    bool keyFromMidi{false}; // the notes played give the key, once any have been
    int keyNotes{0};         // the pitch classes last played (ReverbKeyNotes::mask); 0 = none yet
    // A drawn shape (docs/POST_REVERB_DRAW.md): sixteen levels through the pass, in place of the chosen shape.
    bool shapeDrawn{false};
    std::array<float,16> shapeSteps{1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f,1.f};
    float decaySeconds{0.f}; // below reverbDecayMinSeconds: SIZE sets the decay; from there up: the time to fall 60 dB
};
enum ReverbShape {reverbShapeOff=0,reverbShapeRise,reverbShapeRewind,reverbShapeChop,reverbShapeTide,reverbShapeDuck,reverbShapeCount};
// The scales as semitones over the root, ended by -1; and the range of notes the resonators cover (A1 to A6).
inline constexpr int reverbKeyScaleCount=5,reverbKeyLowestNote=33,reverbKeyHighestNote=93,reverbKeyMaxNotes=40;
inline constexpr int reverbKeyScales[reverbKeyScaleCount][8]{{0,2,4,5,7,9,11,-1},{0,2,3,5,7,8,10,-1},{0,2,3,5,7,9,10,-1},{0,3,5,7,10,-1,-1,-1},{0,2,4,7,9,-1,-1,-1}};
inline bool reverbKeyHolds(int scale,int root,int note) noexcept {
    const int degree=((note-root)%12+12)%12;for(const int step:reverbKeyScales[scale<0?0:scale>=reverbKeyScaleCount?reverbKeyScaleCount-1:scale])if(step==degree)return true;return false;
}
inline double reverbKeyHz(int note,float cents) noexcept {return 440.*std::pow(2.,(double(note)-69.+double(cents)/100.)/12.);}
// RING: each resonator's width, from a quarter of its frequency down to a 250th.
inline double reverbKeyQ(float ring) noexcept {return 4.*std::pow(62.5,double(ring<0.f?0.f:ring>1.f?1.f:ring));}
// The key keeps the reverb's level. A reverb is taken to fall off above 5 kHz with one pole; the resonators pass a
// share of that, counted one by one, and at a low RING they overlap and pass more, by the decibels of the table
// below, which goes by RING and by how many notes there are to the octave (computed from the resonators' own response).
inline constexpr double reverbKeyColourHz=5000.;
// One row for 1, 2, 3, 5, 7 and 12 notes to the octave; RING 0, 0.1 and so on up to 0.8, nothing above.
inline constexpr int reverbKeyOverlapNotes[6]{1,2,3,5,7,12};
inline constexpr double reverbKeyOverlapDb[6][9]{{.27,.04,0.,0.,0.,0.,0.,0.,0.},{1.84,.94,.36,.07,0.,0.,0.,0.,0.},{3.58,2.36,1.3,.57,.18,.01,0.,0.,0.},
    {5.07,3.73,2.35,1.16,.35,0.,0.,0.,0.},{6.5,5.1,3.67,2.3,1.15,.4,0.,0.,0.},{9.41,8.01,6.5,4.92,3.33,1.92,.9,.33,.07}};
inline double reverbKeyOverlap(int notesToTheOctave,float ring) noexcept {
    const double at=double(ring<0.f?0.f:ring>1.f?1.f:ring)*10.;
    const auto along=[at](const double* row){if(at>=8.)return row[8]*(at<9.?9.-at:0.);const int i=int(at);return row[i]+(at-i)*(row[i+1]-row[i]);};
    const int n=notesToTheOctave<1?1:notesToTheOctave>12?12:notesToTheOctave;
    for(int r=0;r<5;++r)if(n<=reverbKeyOverlapNotes[r+1]){const double low=along(reverbKeyOverlapDb[r]),high=along(reverbKeyOverlapDb[r+1]);
        return low+(high-low)*double(n-reverbKeyOverlapNotes[r])/double(reverbKeyOverlapNotes[r+1]-reverbKeyOverlapNotes[r]);}
    return along(reverbKeyOverlapDb[5]);
}
// The key from MIDI (docs/POST_REVERB_KEY_MIDI.md): the notes last played, as a mask of the twelve pitch classes (bit 0 = C).
// A note played with none held starts the set again; notes added while one is held join it; it stays when all are let go.
// A note is held on each MIDI channel (1 to 16) by itself: the same note on two channels is held until both let it go,
// and all-notes-off on one channel lets go that channel's notes only.
struct ReverbKeyNotes {
    std::uint16_t held[128]{};int holding{};int mask{};   // held: one bit for each channel; holding: the notes held, counted by channel
    static constexpr bool valid(int note,int channel) noexcept {return note>=0 && note<=127 && channel>=1 && channel<=16;}
    void noteOn(int note,int channel=1) noexcept {if(!valid(note,channel))return;if(holding==0)mask=0;const auto bit=std::uint16_t(1u<<(channel-1));if(!(held[note]&bit)){held[note]=std::uint16_t(held[note]|bit);++holding;}mask|=1<<(note%12);}
    void noteOff(int note,int channel=1) noexcept {if(!valid(note,channel))return;const auto bit=std::uint16_t(1u<<(channel-1));if(!(held[note]&bit))return;held[note]=std::uint16_t(held[note]&~bit);--holding;}
    // All notes off, or all sound off, on one channel.
    void allOff(int channel) noexcept {if(channel<1 || channel>16)return;const auto bit=std::uint16_t(1u<<(channel-1));for(auto& h:held)if(h&bit){h=std::uint16_t(h&~bit);--holding;}}
    void allOff() noexcept {for(auto& h:held)h=0;holding=0;}
    void clear() noexcept {allOff();mask=0;}
};
// Finding the key from the playing (docs/POST_REVERB_KEY_AUTO.md). The input, taken down to about 11 kHz, goes through one
// resonator for each semitone from A0 to G sharp 5 (from A0, so that the lowest octave of a bass, down to a
// low A, is heard by its fundamentals and not only by its overtones); their energies, summed by pitch class and let fall over a few
// seconds, are matched four times a second against the twelve major and twelve minor key profiles of Krumhansl and
// Kessler. A new key is taken when it has led for three matches running.
struct ReverbKeyFinder {
    static constexpr int notes=60,lowest=21;
    static constexpr double major[12]{6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88},minor[12]{6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17};
    struct Note {float b0{},a1{},a2{};};Note bank[notes]{};float state[notes][2]{},before[2]{};   // every resonator hears the same input: its last two samples are kept once
    double chroma[12]{},block[12]{},sum{};int every{1},count{},hop{},hopLength{1},leading{-1},led{},found{-1};double fall{.9},heard{};
    void prepare(double rate) noexcept {
        every=rate>16000.?int(rate/11025.+.5):1;const double low=rate/every;hopLength=int(low*.25);fall=std::exp(-.25/4.);   // four matches a second; the energies fall by e in four seconds
        for(int i=0;i<notes;++i){const double hz=440.*std::pow(2.,(lowest+i-69)/12.),width=hz/30.,r=std::exp(-3.14159265358979323846*width/low),w=2.*3.14159265358979323846*hz/low;bank[i]={float(.5*(1.-r*r)),float(-2.*r*std::cos(w)),float(r*r)};}
        reset();
    }
    void reset() noexcept {for(auto& s:state)for(float& v:s)v=0.f;before[0]=before[1]=0.f;for(double& c:chroma)c=0.;for(double& c:block)c=0.;sum=0.;count=0;hop=0;leading=-1;led=0;found=-1;heard=0.;}
    // The key found: the root (0 = C) plus 12 for a minor key; below 0 while none has been.
    int key() const noexcept {return found;}
    // The best key for a set of pitch-class energies, by correlation with the rotated profiles; `margin` is how far it leads the next.
    static int match(const double* energy,double& margin) noexcept {
        double mean=0;for(int i=0;i<12;++i)mean+=energy[i];mean/=12.;double spread=0;for(int i=0;i<12;++i)spread+=(energy[i]-mean)*(energy[i]-mean);
        if(spread<=1e-12){margin=0.;return -1;}   // as good as equal on every note: no key, and nothing to divide by
        int best=-1;double top=-2.,next=-2.;
        for(int key=0;key<24;++key){const double* profile=key<12?major:minor;const int root=key%12;double pm=0;for(int i=0;i<12;++i)pm+=profile[i];pm/=12.;
            double dot=0,ps=0;for(int i=0;i<12;++i){const double p=profile[(i-root+12)%12]-pm;dot+=p*(energy[i]-mean);ps+=p*p;}
            const double r=dot/std::sqrt(ps*spread);if(r>top){next=top;top=r;best=key;}else if(r>next)next=r;}
        margin=top-next;return best;
    }
    void push(float x) noexcept {
        sum+=x;if(++count<every)return;const float in=float(sum/every);sum=0.;count=0;
        const float across=in-before[1];before[1]=before[0];before[0]=in;
        for(int i=0;i<notes;++i){float* s=state[i];const float y=bank[i].b0*across-bank[i].a1*s[0]-bank[i].a2*s[1];s[1]=s[0];s[0]=y;block[(lowest+i)%12]+=double(y)*y;}
        if(++hop<hopLength)return;hop=0;
        double loud=0;for(int i=0;i<12;++i)loud+=block[i];loud/=hopLength;
        if(loud>1e-9){for(int i=0;i<12;++i)chroma[i]=chroma[i]*fall+block[i];heard+=.25;}   // quieter than about -90 dB: nothing is learnt from it, and what is known stays
        for(double& c:block)c=0.;
        if(heard<1.)return;   // a second of playing before the first match
        double root[12];for(int i=0;i<12;++i)root[i]=std::sqrt(chroma[i]);   // the square root: a loud note does not drown the rest
        double margin=0;const int best=match(root,margin);if(best<0)return;
        if(best==found){leading=-1;led=0;return;}
        if(best==leading)++led;else{leading=best;led=1;}
        if(led>=3 && (found<0 || margin>.02)){found=best;leading=-1;led=0;}
    }
};
inline constexpr int reverbShapeStepCount=16;
// The drawn shape's level at `phase`: the step the phase is in, held through it.
inline float reverbShapeDrawnLevel(const std::array<float,16>& steps,double phase) noexcept {
    const double p=phase-std::floor(phase);const int i=int(p*reverbShapeStepCount);const float v=steps[size_t(i<0?0:i>=reverbShapeStepCount?reverbShapeStepCount-1:i)];return v<0.f?0.f:v>1.f?1.f:v;
}
inline constexpr int reverbShimmerIntervalCount=3;
inline constexpr double reverbShimmerRatios[reverbShimmerIntervalCount]{2.,1.5,.5};   // an octave up, a fifth up, an octave down
// The shifter's grain, the share of its output fed back into it at full (so octaves stack), and its low-pass.
inline constexpr double reverbShimmerGrainMs=60.,reverbShimmerFeedback=.45,reverbShimmerCutHz=7000.;
enum ReverbConverter {reverbConverterOff=0,reverbConverterEarly,reverbConverterMiddle,reverbConverterLate,reverbConverterCount};
// The low-pass and the sample rate each converter stands for. Off is not read.
inline constexpr double reverbConverterCutHz[reverbConverterCount]{20000.,6000.,9000.,13000.},reverbConverterRateHz[reverbConverterCount]{48000.,16000.,24000.,32000.};
// DIRT takes the word length from 16 bits down to 7.
inline double reverbDirtBits(float dirt) noexcept {return 16.-9.*double(dirt<0.f?0.f:dirt>1.f?1.f:dirt);}
// DRIFT moves the reverb's pitch by a delay that swings up to this far each way, around this far behind.
inline constexpr double reverbDriftSwingMs=1.5,reverbDriftBaseMs=2.,reverbDriftHz=.7;
inline constexpr float reverbShapeMinSeconds = .1f, reverbShapeMaxSeconds = 10.f;
// CURVE bends a shape's level around its middle: hard (above 0) makes it nearer a switch, soft (below 0)
// keeps it nearer the middle for longer. 0 and 1 stay where they are; at 0 the level is returned untouched.
inline float reverbShapeCurved(float level,float curve) noexcept {
    if(curve==0.f || level<=0.f || level>=1.f)return level;
    // v^k / (v^k + (1-v)^k), written with one power: this runs once a sample while a shape with a curve is on.
    const double k=curve>0.f?1.+4.*double(curve):1./(1.-4.*double(curve));
    return float(1./(1.+std::pow((1.-double(level))/double(level),k)));
}
inline constexpr int reverbShapeLengthCount=4;
inline constexpr double reverbShapeBeats[reverbShapeLengthCount]{1.,2.,4.,8.};   // quarter notes: 1/4, 1/2, one bar and two bars of 4/4
// The level a shape asks for at `phase` (0 to 1) through its length, 0 to 1.
inline float reverbShapeLevel(int shape,double phase) noexcept {
    const double p=phase-std::floor(phase);
    switch(shape) {
        case reverbShapeRise:return float(p*p*(3.-2.*p));                        // rises smoothly through the length
        case reverbShapeRewind:return float((std::exp(4.*p)-1.)/(std::exp(4.)-1.));   // a decay played backwards, cut at the end
        case reverbShapeChop:return p<.5?1.f:0.f;                                  // open for the first half
        case reverbShapeTide:return float(.5-.5*std::cos(2.*3.14159265358979323846*p));   // one rise and fall
        case reverbShapeDuck:return float(1.-std::exp(-5.*p));                     // ducked at the start, recovering
        default:return 1.f;
    }
}

} // namespace spectralforge
