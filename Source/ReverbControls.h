#pragma once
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
struct ReverbKeyNotes {
    bool held[128]{};int holding{};int mask{};
    void noteOn(int note) noexcept {if(note<0 || note>127)return;if(holding==0)mask=0;if(!held[note]){held[note]=true;++holding;}mask|=1<<(note%12);}
    void noteOff(int note) noexcept {if(note<0 || note>127 || !held[note])return;held[note]=false;--holding;}
    void allOff() noexcept {for(bool& h:held)h=false;holding=0;}
    void clear() noexcept {allOff();mask=0;}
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
