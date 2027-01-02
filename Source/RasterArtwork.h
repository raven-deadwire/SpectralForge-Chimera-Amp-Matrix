#pragma once
#include <juce_graphics/juce_graphics.h>
#include "ChimeraArtworkData.h"
#include "AmpCatalog.h"
#include "PedalBoardCatalog.h"
#include "PedalDIArt.h"
#include "ModelCatalog.h"
#include "LifecycleTrace.h"
#include <array>

namespace spectralforge::art {
// Every selectable hardware reference has an original material/trim render.
// Two Mu-Tron directions share their physical enclosure, not unrelated skins.
enum class Surface { workbench, emblem, p808, pcentaur, prat, pm87, pdyna, pdiamond, pqtron, pmutron, pmuff, pface, pbender, prc, prange, pmicro, aglass, abrit, a515, arect, amark, asvt, agk, ahybrid, rsslvca, r1176, rla2a, rn73, rv5, risa, rssleq, rn73eq, rpultec, rce2, rdimension, rstone, rmistress, reddy, rpulsar, r2290, rre201, rmemory, remt, rlex, rspring, cmesa, campeg, cbassman, cdelta, pfet, pmu, pbddi, pb3k, pm82, paw3, pwool, pfactory, pep, plpb, achim30, aorange, abassman, asubway, amatchless, adumble, aeich, acinder, airon, afourfold, aclassictube, amonolith, anightharvest, ahotlead, abluestorm, pyellowasym, pobsession, pplus, pdualcircuit, pmanualwah, pgraphiceq, pchorus, pdimension, pphase, pflange, pvibrato, ptremolo, pmonoctave, pspectraloctave, aspecialedition, anastrond, aniflheimr, pparaeq, pmulticomp, ptightboost, ppowerwah, pbasssynth, pdreadfulperil, pseveneq, pmultiwah, poctavefuzz, pvioletrage, pfiredrake, ppitchbend, acrystal, abluestack, aeightyfire, afortress, anorthlight, rpolar, rthrust, rdiode, rdiscrete, rdesk, rclear, rstepped, rair, rcurve, rtapcloud, rbloom, rdualdig, rhallprime, rvoid, rgated, rspin, rthrob, rring, cslicer, charmonizer, ctimebend, czap, cfreqshift, cfreeze, cglitch, cbitcrush, cgrain, sdvergr, sseidr, smimir, atwinstone, asovereign, arailspike, askybolt, aatelier, aweald, pgilded, pdeepstone, count, cabEight=campeg, cabFour=cmesa, cabTwo=cbassman };
// Keep values stable: the editor styles working JUCE knobs from this palette.
enum KnobStyle { black=0, cream=1, silver=2, gold=3, chrome=4, ssl=5, red=6, yellow=7, neve=8 };
struct ModelStyle { Surface surface; int knobStyle; bool brightFace; };
inline ModelStyle surfaceStyle(Surface surface) {
    static constexpr std::array<ModelStyle,static_cast<size_t>(Surface::count)> styles{{
        {Surface::workbench,black,false}, {Surface::emblem,black,false},
        {Surface::p808,black,false},
        {Surface::pcentaur,cream,true},
        {Surface::prat,black,false},
        {Surface::pm87,black,true},
        {Surface::pdyna,black,false},
        {Surface::pdiamond,cream,true},
        {Surface::pqtron,black,false},
        {Surface::pmutron,silver,false},
        {Surface::pmuff,black,true},
        {Surface::pface,black,false},
        {Surface::pbender,black,true},
        {Surface::prc,black,true},
        {Surface::prange,cream,false},
        {Surface::pmicro,black,true},
        {Surface::aglass,black,false},
        {Surface::abrit,gold,true},
        {Surface::a515,black,false},
        {Surface::arect,chrome,false},
        {Surface::amark,black,false},
        {Surface::asvt,black,true},
        {Surface::agk,black,false},
        {Surface::ahybrid,silver,false},
        {Surface::rsslvca,ssl,false},
        {Surface::r1176,black,false},
        {Surface::rla2a,black,true},
        {Surface::rn73,red,false},
        {Surface::rv5,silver,true},
        {Surface::risa,yellow,false},
        {Surface::rssleq,ssl,false},
        {Surface::rn73eq,neve,false},
        {Surface::rpultec,black,true},
        {Surface::rce2,black,true},
        {Surface::rdimension,silver,false},
        {Surface::rstone,black,true},
        {Surface::rmistress,black,true},
        {Surface::reddy,cream,false},
        {Surface::rpulsar,black,false},
        {Surface::r2290,silver,false},
        {Surface::rre201,silver,false},
        {Surface::rmemory,black,true},
        {Surface::remt,cream,true},
        {Surface::rlex,cream,false},
        {Surface::rspring,cream,false},
        {Surface::cmesa,black,false},
        {Surface::campeg,black,false},
        {Surface::cbassman,black,false},
        {Surface::cdelta,black,false},
        {Surface::pfet,silver,true},
        {Surface::pmu,cream,false},
        {Surface::pbddi,gold,false},
        {Surface::pb3k,silver,false},
        {Surface::pm82,black,false},
        {Surface::paw3,black,true},
        {Surface::pwool,black,true},
        {Surface::pfactory,black,true},
        {Surface::pep,black,false},
        {Surface::plpb,black,true},
        {Surface::achim30,gold,true},
        {Surface::aorange,black,true},
        {Surface::abassman,black,true},
        {Surface::asubway,silver,false},
        {Surface::amatchless,cream,true},
        {Surface::adumble,black,true},
        {Surface::aeich,black,true},
        {Surface::acinder,silver,false},
        {Surface::airon,silver,false},
        {Surface::afourfold,black,true},
        {Surface::aclassictube,silver,false},
        {Surface::amonolith,black,true},
        {Surface::anightharvest,silver,false},
        {Surface::ahotlead,black,true},
        {Surface::abluestorm,silver,false},
        {Surface::pyellowasym,black,true},
        {Surface::pobsession,black,true},
        {Surface::pplus,black,true},
        {Surface::pdualcircuit,cream,false},
        {Surface::pmanualwah,silver,false},
        {Surface::pgraphiceq,silver,false},
        {Surface::pchorus,black,true},
        {Surface::pdimension,silver,false},
        {Surface::pphase,black,true},
        {Surface::pflange,black,true},
        {Surface::pvibrato,cream,false},
        {Surface::ptremolo,cream,false},
        {Surface::pmonoctave,cream,false},
        {Surface::pspectraloctave,cream,false},
        {Surface::aspecialedition,silver,false},
        {Surface::anastrond,silver,false},
        {Surface::aniflheimr,silver,false},
        {Surface::pparaeq,black,true},
        {Surface::pmulticomp,silver,false},
        {Surface::ptightboost,black,true},
        {Surface::ppowerwah,silver,false},
        {Surface::pbasssynth,black,true},
        {Surface::pdreadfulperil,silver,false},
        {Surface::pseveneq,black,true},
        {Surface::pmultiwah,silver,false},
        {Surface::poctavefuzz,cream,false},
        {Surface::pvioletrage,silver,false},
        {Surface::pfiredrake,silver,false},
        {Surface::ppitchbend,silver,false},
        {Surface::acrystal,black,true},
        {Surface::abluestack,gold,true},
        {Surface::aeightyfire,gold,true},
        {Surface::afortress,black,true},
        {Surface::anorthlight,silver,false},
        {Surface::rpolar,black,false},
        {Surface::rthrust,silver,false},
        {Surface::rdiode,silver,false},
        {Surface::rdiscrete,black,false},
        {Surface::rdesk,silver,false},
        {Surface::rclear,black,true},
        {Surface::rstepped,black,false},
        {Surface::rair,black,true},
        {Surface::rcurve,gold,false},
        {Surface::rtapcloud,black,false},
        {Surface::rbloom,silver,false},
        {Surface::rdualdig,silver,false},
        {Surface::rhallprime,silver,false},
        {Surface::rvoid,black,false},
        {Surface::rgated,black,true},
        {Surface::rspin,cream,false},
        {Surface::rthrob,gold,false},
        {Surface::rring,black,true},
        {Surface::cslicer,black,false},
        {Surface::charmonizer,silver,false},
        {Surface::ctimebend,gold,false},
        {Surface::czap,black,false},
        {Surface::cfreqshift,silver,false},
        {Surface::cfreeze,silver,false},
        {Surface::cglitch,gold,false},
        {Surface::cbitcrush,black,false},
        {Surface::cgrain,silver,false},
        {Surface::sdvergr,gold,false},
        {Surface::sseidr,silver,false},
        {Surface::smimir,silver,false},
        {Surface::atwinstone,silver,false},
        {Surface::asovereign,black,true},
        {Surface::arailspike,cream,false},
        {Surface::askybolt,black,true},
        {Surface::aatelier,black,true},
        {Surface::aweald,black,true},
        {Surface::pgilded,gold,false},
        {Surface::pdeepstone,cream,false}
    }};
    return styles[static_cast<size_t>(surface)];
}
struct RasterBank {
    std::array<juce::Image,static_cast<size_t>(Surface::count)> images;
    std::array<juce::Image,3> synthPanelBodies;
    RasterBank() {
        const lifecycle::Scope trace("artwork.bank.create", this);
        static constexpr const char* panelNames[]{"sdvergrpanel_png", "sseidrpanel_png", "smimirpanel_png"};
        for(size_t i=0;i<synthPanelBodies.size();++i){
            int size=0;
            if(const auto* data=ChimeraArtworkData::getNamedResource(panelNames[i],size))
                synthPanelBodies[i]=juce::ImageFileFormat::loadFrom(data,static_cast<size_t>(size));
        }
        constexpr std::array<const char*,static_cast<size_t>(Surface::count)> names{
            "ravenworkbench_jpg","ravenemblem_png","p808_jpg","pcentaur_jpg","prat_jpg","pm87_jpg","pdyna_jpg","pdiamond_jpg","pqtron_jpg","pmutron_jpg","pmuff_jpg","pface_jpg","pbender_jpg","prc_jpg","prange_jpg","pmicro_jpg","aglass_jpg","abrit_jpg","a515_jpg","arect_jpg","amark_jpg","asvt_jpg","agk_jpg","ahybrid_jpg","rsslvca_jpg","r1176_jpg","rla2a_jpg","rn73_jpg","rv5_jpg","risa_jpg","rssleq_jpg","rn73eq_jpg","rpultec_jpg","rce2_jpg","rdimension_jpg","rstone_jpg","rmistress_jpg","reddy_jpg","rpulsar_jpg","r2290_jpg","rre201_jpg","rmemory_jpg","remt_jpg","rlex_jpg","rspring_jpg","cmesa_jpg","campeg_jpg","cbassman_jpg","cdelta_jpg","pfet_jpg","pmu_jpg","pbddi_jpg","pb3k_jpg","pm82_jpg","paw3_jpg","pwool_jpg","pfactory_jpg","pep_jpg","plpb_jpg","achim30_jpg","aorange_jpg","abassman_jpg","asubway_jpg","amatchless_jpg","adumble_jpg","aeich_jpg","acinder_jpg","airon_jpg","afourfold_jpg","aclassictube_jpg","amonolith_jpg","anightharvest_jpg","ahotlead_jpg","abluestorm_jpg","pyellowasym_jpg","pobsession_jpg","pplus_jpg","pdualcircuit_jpg","pmanualwah_jpg","pgraphiceq_jpg","pchorus_jpg","pdimension_jpg","pphase_jpg","pflange_jpg","pvibrato_jpg","ptremolo_jpg","pmonoctave_jpg","pspectraloctave_jpg","aspecialedition_jpg","anastrond_png","aniflheimr_png","pparaeq_jpg","pmulticomp_jpg","ptightboost_jpg","ppowerwah_jpg","pbasssynth_jpg","pdreadfulperil_jpg","pseveneq_jpg","pmultiwah_jpg","poctavefuzz_jpg","pvioletrage_jpg","pfiredrake_jpg","ppitchbend_jpg","acrystal_png","abluestack_png","aeightyfire_png","afortress_png","anorthlight_png","rpolar_png","rthrust_png","rdiode_png","rdiscrete_png","rdesk_png","rclear_png","rstepped_png","rair_png","rcurve_png","rtapcloud_png","rbloom_png","rdualdig_png","rhallprime_png","rvoid_png","rgated_png","rspin_png","rthrob_png","rring_png","cslicer_png","charmonizer_png","ctimebend_png","czap_png","cfreqshift_png","cfreeze_png","cglitch_png","cbitcrush_png","cgrain_png","sdvergr_png","sseidr_png","smimir_png","atwinstone_png","asovereign_png","arailspike_png","askybolt_png","aatelier_png","aweald_png"
        };
        constexpr std::array<const char*,static_cast<size_t>(Surface::count)> alphaNames{
            nullptr,nullptr,"p808alpha_png","pcentauralpha_png","pratalpha_png","pm87alpha_png","pdynaalpha_png","pdiamondalpha_png","pqtronalpha_png","pmutronalpha_png","pmuffalpha_png","pfacealpha_png","pbenderalpha_png","prcalpha_png","prangealpha_png","pmicroalpha_png","aglassalpha_png","abritalpha_png","a515alpha_png","arectalpha_png","amarkalpha_png","asvtalpha_png","agkalpha_png","ahybridalpha_png","rsslvcaalpha_png","r1176alpha_png","rla2aalpha_png","rn73alpha_png","rv5alpha_png","risaalpha_png","rssleqalpha_png","rn73eqalpha_png","rpultecalpha_png","rce2alpha_png","rdimensionalpha_png","rstonealpha_png","rmistressalpha_png","reddyalpha_png","rpulsaralpha_png","r2290alpha_png","rre201alpha_png","rmemoryalpha_png","remtalpha_png","rlexalpha_png","rspringalpha_png","cmesaalpha_png","campegalpha_png","cbassmanalpha_png","cdeltaalpha_png","pfetalpha_png","pmualpha_png","pbddialpha_png","pb3kalpha_png","pm82alpha_png","paw3alpha_png","pwoolalpha_png","pfactoryalpha_png","pepalpha_png","plpbalpha_png","achim30alpha_png","aorangealpha_png","abassmanalpha_png","asubwayalpha_png","amatchlessalpha_png","adumblealpha_png","aeichalpha_png","acinderalpha_png","aironalpha_png","afourfoldalpha_png","aclassictubealpha_png","amonolithalpha_png","anightharvestalpha_png","ahotleadalpha_png","abluestormalpha_png","pyellowasymalpha_png","pobsessionalpha_png","pplusalpha_png","pdualcircuitalpha_png","pmanualwahalpha_png","pgraphiceqalpha_png","pchorusalpha_png","pdimensionalpha_png","pphasealpha_png","pflangealpha_png","pvibratoalpha_png","ptremoloalpha_png","pmonoctavealpha_png","pspectraloctavealpha_png","aspecialeditionalpha_png",nullptr,nullptr,"pparaeqalpha_png","pmulticompalpha_png","ptightboostalpha_png","ppowerwahalpha_png","pbasssynthalpha_png","pdreadfulperilalpha_png","pseveneqalpha_png","pmultiwahalpha_png","poctavefuzzalpha_png","pvioletragealpha_png","pfiredrakealpha_png","ppitchbendalpha_png",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr
        };
        images[size_t(Surface::pgilded)]=pedalStudio::diArt::shell(52);
        images[size_t(Surface::pdeepstone)]=pedalStudio::diArt::shell(53);
        for(size_t i=0;i<names.size();++i) {
            if(!names[i])continue;
            int size=0;
            const auto* bytes=ChimeraArtworkData::getNamedResource(names[i],size);
            if(bytes) images[i]=juce::ImageFileFormat::loadFrom(bytes,static_cast<size_t>(size));
            if(alphaNames[i] && images[i].isValid()) {
                const auto* alphaBytes=ChimeraArtworkData::getNamedResource(alphaNames[i],size);
                const auto alpha=alphaBytes ? juce::ImageFileFormat::loadFrom(alphaBytes,static_cast<size_t>(size)) : juce::Image{};
                jassert(alpha.isValid() && alpha.getBounds()==images[i].getBounds());
                if(!alpha.isValid() || alpha.getBounds()!=images[i].getBounds()) {images[i]={};continue;}
                // Separate lossless opacity keeps photographic gradients and
                // original antialiased cutouts without a large RGBA PNG payload.
                images[i]=images[i].convertedToFormat(juce::Image::ARGB);
                juce::Image::BitmapData colourPixels(images[i],juce::Image::BitmapData::readWrite);
                const juce::Image::BitmapData alphaPixels(alpha,juce::Image::BitmapData::readOnly);
                for(int y=0;y<colourPixels.height;++y)for(int x=0;x<colourPixels.width;++x)
                    colourPixels.setPixelColour(x,y,colourPixels.getPixelColour(x,y).withAlpha(alphaPixels.getPixelColour(x,y).getRed()));
            }
        }
    }
    ~RasterBank() {
        const lifecycle::Scope trace("artwork.bank.destroy", this);
        synthPanelBodies.fill({});
        images.fill({}); // Release all native GPU resources before END is logged.
    }
};
inline void raster(juce::Graphics& g,Surface surface,juce::Rectangle<float> destination,juce::Rectangle<float> viewport={0,0,1,1},bool preserveAspect=false) {
    // Editors own this shared bank. Never retain native GPU images in a static
    // singleton until DLL_PROCESS_DETACH, after the JUCE/host UI has shut down.
    const juce::SharedResourcePointer<RasterBank> bank;
    const auto& original=bank->images[static_cast<size_t>(surface)];
    if(!original.isValid()) return;
    const auto region=juce::Rectangle<int>(juce::roundToInt(viewport.getX()*original.getWidth()),juce::roundToInt(viewport.getY()*original.getHeight()),juce::roundToInt(viewport.getWidth()*original.getWidth()),juce::roundToInt(viewport.getHeight()*original.getHeight()));
    g.setColour(juce::Colours::white);
    g.drawImage(original.getClippedImage(region),destination,preserveAspect ? juce::RectanglePlacement::centred : juce::RectanglePlacement::stretchToFit);
}
inline ModelStyle modelStyle(int family,int model) {
    using S=Surface;
    static constexpr std::array<int,11> counts{5,3,3,5,5,5,5,3,3,3,6};
    static constexpr std::array<std::array<Surface,6>,11> surfaces{{
        {{S::p808,S::pcentaur,S::prat,S::pbddi,S::pb3k,S::p808}},
        {{S::r2290,S::rre201,S::rmemory,S::r2290,S::r2290,S::r2290}},
        {{S::remt,S::rlex,S::rspring,S::remt,S::remt,S::remt}},
        {{S::pm87,S::pdyna,S::pdiamond,S::pfet,S::pmu,S::pm87}},
        {{S::pqtron,S::pmutron,S::pmutron,S::pm82,S::paw3,S::pqtron}},
        {{S::pmuff,S::pface,S::pbender,S::pwool,S::pfactory,S::pmuff}},
        {{S::prc,S::prange,S::pmicro,S::pep,S::plpb,S::prc}},
        {{S::rsslvca,S::r1176,S::rla2a,S::rsslvca,S::rsslvca,S::rsslvca}},
        {{S::rn73,S::rv5,S::risa,S::rn73,S::rn73,S::rn73}},
        {{S::rssleq,S::rn73eq,S::rpultec,S::rssleq,S::rssleq,S::rssleq}},
        {{S::rce2,S::rdimension,S::rstone,S::rmistress,S::reddy,S::rpulsar}}
    }};
    // 1.7 POST expansion: native-only models 3-5 of BUS COMP / PREAMP / EQUALIZER.
    static constexpr std::array<std::array<Surface,3>,3> postExpansion{{
        {{S::rpolar,S::rthrust,S::rdiode}},{{S::rdiscrete,S::rdesk,S::rclear}},{{S::rstepped,S::rair,S::rcurve}}}};
    if(family>=7 && family<=9 && model>=3 && model<=5)return surfaceStyle(postExpansion[static_cast<size_t>(family-7)][static_cast<size_t>(model-3)]);
    // 1.8 motion/space: appended DELAY / REVERB / MODULATION models.
    static constexpr std::array<std::array<Surface,3>,3> motionSpace{{
        {{S::rtapcloud,S::rbloom,S::rdualdig}},{{S::rhallprime,S::rvoid,S::rgated}},{{S::rspin,S::rthrob,S::rring}}}};
    if(effectFamilyExtended(family) && model>=modelFamilies[static_cast<size_t>(family)].count && model<effectSelectableCount(family))
        return surfaceStyle(motionSpace[static_cast<size_t>(effectExtensionSlot(family))][static_cast<size_t>(model-modelFamilies[static_cast<size_t>(family)].count)]);
    const auto f=static_cast<size_t>(juce::jlimit(0,10,family));
    return surfaceStyle(surfaces[f][static_cast<size_t>(juce::jlimit(0,counts[f]-1,model))]);
}
inline ModelStyle pedalStyle(int family,int model) {return modelStyle(family,model);}
inline ModelStyle rackStyle(int family,int model) {return modelStyle(family,model);}
inline bool nativeHeadArtwork(int model) { return model>=legacyAmpModelCount && model<ampModelCount; }
inline ModelStyle headStyle(int model) {
    constexpr std::array<Surface,ampModelCount> heads{
        Surface::aglass,Surface::abrit,Surface::a515,Surface::arect,Surface::amark,
        Surface::asvt,Surface::agk,Surface::ahybrid,Surface::achim30,Surface::aorange,
        Surface::abassman,Surface::asubway,Surface::amatchless,Surface::adumble,Surface::aeich,
        Surface::acinder,Surface::airon,Surface::afourfold,Surface::aclassictube,
        Surface::amonolith,Surface::anightharvest,Surface::ahotlead,Surface::abluestorm,
        Surface::aspecialedition,Surface::anastrond,Surface::aniflheimr,
        Surface::acrystal,Surface::abluestack,Surface::aeightyfire,Surface::afortress,Surface::anorthlight,
        Surface::atwinstone,Surface::asovereign,Surface::arailspike,Surface::askybolt,Surface::aatelier,Surface::aweald};
    return surfaceStyle(heads[static_cast<size_t>(juce::jlimit(0,ampModelCount-1,model))]);
}
// Every active board model has its own appropriate material/chassis artwork.
// The two Mu-Tron directions intentionally share their physical enclosure.
inline ModelStyle boardPedalStyle(int model) {
    if(model>=1 && model<=5) return pedalStyle(0,model-1);
    if(model>=6 && model<=10) return pedalStyle(3,model-6);
    if(model>=11 && model<=15) return pedalStyle(4,model-11);
    if(model>=16 && model<=20) return pedalStyle(5,model-16);
    if(model>=21 && model<=25) return pedalStyle(6,model-21);
    constexpr std::array<Surface,14> additions{
        Surface::pyellowasym,Surface::pobsession,Surface::pplus,Surface::pdualcircuit,
        Surface::pmanualwah,Surface::pgraphiceq,Surface::pchorus,Surface::pdimension,
        Surface::pphase,Surface::pflange,Surface::pvibrato,Surface::ptremolo,
        Surface::pmonoctave,Surface::pspectraloctave};
    if(model>=26 && model<=39) return surfaceStyle(additions[static_cast<size_t>(model-26)]);
    // PRE expansions: procedural skins (Tools/generate_pedal_skins.py).
    constexpr std::array<Surface,pedalModelCount-releasedPedalModelCount> expansions{
        Surface::pparaeq,Surface::pmulticomp,Surface::ptightboost,Surface::ppowerwah,Surface::pbasssynth,Surface::pdreadfulperil,
        Surface::pseveneq,Surface::pmultiwah,Surface::poctavefuzz,Surface::pvioletrage,Surface::pfiredrake,Surface::ppitchbend,
        Surface::pgilded,Surface::pdeepstone};
    if(model>=releasedPedalModelCount && model<pedalModelCount) return surfaceStyle(expansions[static_cast<size_t>(model-releasedPedalModelCount)]);
    return surfaceStyle(Surface::workbench);
}
inline void boardPedal(juce::Graphics& g,juce::Rectangle<float> r,int model) {
    if(model>=1 && model<pedalModelCount) raster(g,boardPedalStyle(model).surface,r);
}
inline Surface pedalSurface(int family,int model) {return pedalStyle(family,model).surface;}
inline void pedal(juce::Graphics& g,juce::Rectangle<float> r,int family,int model) {
    raster(g,pedalStyle(family,model).surface,r);
}
inline void head(juce::Graphics& g,juce::Rectangle<float> r,int model) {
    // Production reference/model labels and live knobs remain real UI controls.
    raster(g,headStyle(model).surface,r,{0,0,1,1},true);
}
// A compact rack has a much wider aspect ratio than its source render. Keep
// the meter/handle section and mounting ears proportional; extend only the
// undecorated centre fascia. This avoids oval screws and flattened VU meters.
// Compact POST lanes use the same destination columns for every model. Older
// photos have different aspect ratios; cap the left slice before the live meter.
inline constexpr int compactRackHardwareWidth=83,compactRackMeterX=86,compactRackMeterWidth=70;
inline constexpr float compactRackMeterSegmentStep=3.4f;
static_assert(compactRackHardwareWidth+3==compactRackMeterX);
static_assert(compactRackMeterX+compactRackMeterWidth+3<162);
inline float rackLeftFraction(Surface surface) noexcept {
    switch(surface) {
        case Surface::r2290: return .30f;
        case Surface::rre201: return .35f;
        case Surface::rmemory: return .27f;
        case Surface::remt: return .26f;
        case Surface::rlex: return .29f;
        case Surface::rspring: return .23f;
        case Surface::rsslvca: return .22f;
        case Surface::r1176: return .35f;
        case Surface::rla2a: return .28f;
        case Surface::rn73: return .23f;
        case Surface::rv5: return .24f;
        case Surface::risa: return .24f;
        case Surface::rssleq: return .27f;
        case Surface::rn73eq: return .24f;
        case Surface::rpultec: return .27f;
        case Surface::rce2: return .24f;
        case Surface::rdimension: return .26f;
        case Surface::rstone: return .30f;
        case Surface::rmistress: return .23f;
        case Surface::reddy: return .24f;
        case Surface::rpulsar: return .29f;
        default: return .36f;
    }
}
inline void rackSurface(juce::Graphics& g,juce::Rectangle<float> r,Surface surface,bool compact=false) {
    const juce::SharedResourcePointer<RasterBank> bank;
    const auto& source=bank->images[static_cast<size_t>(surface)];
    if(!source.isValid() || r.isEmpty()) return;
    const int w=source.getWidth(),h=source.getHeight();
    const int leftEnd=juce::roundToInt(w*(compact?rackLeftFraction(surface):.36f)),rightStart=juce::roundToInt(w*.92f);
    const float scale=r.getHeight()/static_cast<float>(h);
    const float naturalLeftWidth=leftEnd*scale;
    const float leftWidth=compact?juce::jmin(float(compactRackHardwareWidth),naturalLeftWidth):naturalLeftWidth;
    const float rightWidth=(w-rightStart)*scale;
    if(leftWidth+rightWidth>=r.getWidth()) {
        g.drawImage(source,r,juce::RectanglePlacement::centred);
        return;
    }
    g.setColour(juce::Colours::white);
    const auto draw=[&](int start,int width,juce::Rectangle<float> destination) {
        g.drawImage(source.getClippedImage({start,0,width,h}),destination,juce::RectanglePlacement::stretchToFit);
    };
    draw(0,leftEnd,{r.getX(),r.getY(),leftWidth,r.getHeight()});
    draw(leftEnd,rightStart-leftEnd,{r.getX()+leftWidth,r.getY(),r.getWidth()-leftWidth-rightWidth,r.getHeight()});
    draw(rightStart,w-rightStart,{r.getRight()-rightWidth,r.getY(),rightWidth,r.getHeight()});
}
inline void rack(juce::Graphics& g,juce::Rectangle<float> r,int family,int model) {rackSurface(g,r,rackStyle(family,model).surface);}
inline void compactRack(juce::Graphics& g,juce::Rectangle<float> r,int family,int model) {rackSurface(g,r,rackStyle(family,model).surface,true);}
inline bool rackHasOriginalArtwork(int family,int model) noexcept {
    const auto face=rackStyle(family,model).surface;
    // Detail-header shading differs for the eighteen original insert artworks.
    return face>=Surface::rpolar && face<=Surface::rring;
}
inline juce::Rectangle<float> compactRackMeterWindow(float rackX,float rackY) noexcept {
    return {rackX+compactRackMeterX,rackY+16.f,compactRackMeterWidth,32.f};
}
inline juce::Rectangle<int> compactRackSyncBounds(int rackX,int rackY) noexcept {
    // Above the live meter, never on top of the decorative left bay.
    return {rackX+compactRackMeterX+10,rackY+1,50,12};
}
inline void rackPhysicalMeter(juce::Graphics& g,juce::Rectangle<float> glass) {
    // Border is sized from the existing live display, not painted into the
    // stretchable PNG. Level and switch hit targets stay entirely unchanged.
    const auto rim=glass.expanded(3.0f,2.5f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff81868a),rim.getX(),rim.getY(),
                                          juce::Colour(0xff111519),rim.getX(),rim.getBottom(),false));
    g.fillRoundedRectangle(rim,4.5f);
    g.setColour(juce::Colour(0xff101316));
    g.drawRoundedRectangle(rim.reduced(.5f),4.3f,1.f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff080e12),glass.getX(),glass.getY(),
                                          juce::Colour(0xff253134),glass.getX(),glass.getBottom(),false));
    g.fillRoundedRectangle(glass,3.f);
    g.setColour(juce::Colours::white.withAlpha(.12f));
    g.drawLine(glass.getX()+5.f,glass.getY()+2.f,glass.getRight()-5.f,glass.getY()+2.f,1.f);
}
inline void rackDetailShade(juce::Graphics& g,float width,int family,int model,float originalAlpha) {
    g.setColour(juce::Colour(0xff0d1010).withAlpha(rackHasOriginalArtwork(family,model)?.60f:originalAlpha));
    g.fillRoundedRectangle(8.f,6.f,width-16.f,64.f,4.f);
    if(rackHasOriginalArtwork(family,model)){
        // Darken the small text's strip independently without burying the whole face.
        g.setColour(juce::Colour(0xff0d1010).withAlpha(.68f));
        g.fillRoundedRectangle(12.f,53.f,width-24.f,19.f,3.f);
    }
}
// 1.9 CREATIVE faces (Tools/generate_post_rack_faces.py).
// 1.10 SYNTH engine strips behind the SYNTH page's top bar. `named`: the
// named right end keeps its proportions, the textured rest stretches;
// otherwise only the texture is drawn (the controls name the engine).
inline void synthPanelBody(juce::Graphics& g,juce::Rectangle<float> bounds,int type) {
    if(bounds.isEmpty())return;
    const juce::SharedResourcePointer<RasterBank> bank;
    const auto& panel=bank->synthPanelBodies[static_cast<size_t>(juce::jlimit(0,2,type))];
    if(panel.isValid()){
        g.setColour(juce::Colours::white);
        g.drawImage(panel,bounds,juce::RectanglePlacement::stretchToFit);
    }else{
        g.setColour(juce::Colour(0xff182124));
        g.fillRect(bounds);
    }
}
inline Surface synthSurface(int type) {
    static constexpr std::array<Surface,3> strips{{Surface::sdvergr,Surface::sseidr,Surface::smimir}};
    return strips[static_cast<size_t>(juce::jlimit(0,2,type))];
}
inline void synthStrip(juce::Graphics& g,juce::Rectangle<float> r,int type,bool named=true) {
    const juce::SharedResourcePointer<RasterBank> bank;
    const auto& source=bank->images[static_cast<size_t>(synthSurface(type))];
    if(!source.isValid() || r.isEmpty()) return;
    const int w=source.getWidth(),h=source.getHeight(),nameStart=w-520;
    const float scale=r.getHeight()/static_cast<float>(h),nameWidth=(w-nameStart)*scale;
    g.setColour(juce::Colours::white);
    if(!named){g.drawImage(source.getClippedImage({0,0,nameStart,h}),r,juce::RectanglePlacement::stretchToFit);return;}
    if(nameWidth>=r.getWidth()){g.drawImage(source,r,juce::RectanglePlacement::stretchToFit);return;}
    g.drawImage(source.getClippedImage({0,0,nameStart,h}),{r.getX(),r.getY(),r.getWidth()-nameWidth,r.getHeight()},juce::RectanglePlacement::stretchToFit);
    g.drawImage(source.getClippedImage({nameStart,0,w-nameStart,h}),{r.getRight()-nameWidth,r.getY(),nameWidth,r.getHeight()},juce::RectanglePlacement::stretchToFit);
}
inline Surface creativeSurface(int model) {
    static constexpr std::array<Surface,9> faces{{Surface::cslicer,Surface::charmonizer,Surface::ctimebend,Surface::czap,Surface::cfreqshift,Surface::cfreeze,Surface::cglitch,Surface::cbitcrush,Surface::cgrain}};
    return faces[static_cast<size_t>(juce::jlimit(0,8,model))];
}
inline void creativePanelMaterial(juce::Graphics& g,juce::Rectangle<float> target,int model,bool motif) {
    if(target.isEmpty())return;
    const juce::SharedResourcePointer<RasterBank> bank;
    const auto& src=bank->images[static_cast<size_t>(creativeSurface(model))];
    if(!src.isValid())return;
    const int w=src.getWidth(),h=src.getHeight();
    // Only texture or an inset symbol: avoid reusing the silkscreen name as
    // a second title, and never insert it underneath the live graph.
    const auto safe=motif?juce::Rectangle<int>(0,h*35/100,w,h*59/100)
                         :juce::Rectangle<int>(w*44/100,h*19/100,w*40/100,h*58/100);
    g.setColour(juce::Colours::white);
    g.drawImage(src.getClippedImage(safe),target,juce::RectanglePlacement::stretchToFit);
}
}
