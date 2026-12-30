#pragma once
#include "AmpDisplayNames.h"
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>
namespace ampCatalogTests {
inline void run() {
    using namespace spectralforge;
    const auto check=[](bool value,const char* reason){if(!value)throw std::runtime_error(reason);};
    static_assert(legacyAmpModelCount==15 && ampModelCount==37 && activeAmpModelCount==36 && static_cast<int>(AmpModel::modernBass)==7 && static_cast<int>(AmpModel::tastePunch)==14);
    static_assert(static_cast<int>(AmpModel::ironCompact)==16 && static_cast<int>(AmpModel::specialEdition)==23);
    static_assert(firstOriginalAmpModel==24 && niflheimrAmpModel==25 && firstReferenceAmpModel==26 && static_cast<int>(AmpModel::northlight)==30);
    static_assert(firstExpansionAmpModel==31 && static_cast<int>(AmpModel::weald50)==36);
    check(legacyAmpNames().size()==15,"Legacy normalized host range changed");
    const auto shown=ampDisplayChoices(),host=legacyAmpDisplayChoices();
    check(shown.size()==ampModelCount && host.size()==15,"Public choice counts changed");
    check(shown[2]==juce::String::fromUTF8("VIVØ") && shown[16]=="Iron Compact" && shown[23]=="Foundry 670",
          "Public labels shifted across a preserved model index");
    std::set<std::string> names;int guitars=0,basses=0;
    for(int i=0;i<ampModelCount;++i) {
        check(names.insert(ampInfo(i).name).second,"Duplicate Chimera amp name");
        check(shown[i]==juce::String::fromUTF8(ampDisplayName(i)),"Menu label differs from serialized model");
        if(i<legacyAmpModelCount)check(host[i]==shown[i],"Legacy host choice moved");
        check(ampIndexFromMenuId(i+1)==i,"UI amp ID changed");
        check(ampMatches(i),"Existing amp excluded from inventory");
        int primaryCount=0;for(const auto& role:ampRoleChoices)primaryCount+=ampPrimaryRoles[(size_t)i]==role.role;
        check(primaryCount==1,"Amp must have exactly one visible category");
        check((ampPrimaryRoles[(size_t)i]==AmpRole::bass)==ampInfo(i).bass,"Bass amp primary category incorrect");
        guitars+=!ampInfo(i).bass;basses+=ampInfo(i).bass;
    }
    check(guitars==28&&basses==9,"Serialized amp inventory incomplete");
    check(!ampIsActive(16)&&ampIsActive(23),"Ironball legacy / E670FE active policy broken");
    check(ampMatches(niflheimrAmpModel,AmpRole::highGain,AmpInstrument::bass),"Niflheimr missing from high-gain bass search");
    check(ampMatches(static_cast<int>(AmpModel::northlight),AmpRole::clean,AmpInstrument::bass)&&ampMatches(static_cast<int>(AmpModel::crystal120),AmpRole::clean,AmpInstrument::guitar),"Reference heads missing from clean search");
    check(ampPrimaryRoles[31]==AmpRole::clean&&ampPrimaryRoles[32]==AmpRole::clean&&ampPrimaryRoles[33]==AmpRole::crunch&&ampPrimaryRoles[34]==AmpRole::crunch&&ampPrimaryRoles[35]==AmpRole::lead&&ampPrimaryRoles[36]==AmpRole::lead,"The six appended heads are not two clean, two crunch and two lead");
    check(!ampMatches(-1)&&!ampMatches(ampModelCount),"Invalid index accepted");
    check(ampIndexFromMenuId(0)==-1&&ampIndexFromMenuId(1001)==-1,"Invalid popup item accepted");
    std::cout<<"PASS: 37 serialized / 36 active Chimera heads, preserved 15-value legacy host range\n";
}
}
