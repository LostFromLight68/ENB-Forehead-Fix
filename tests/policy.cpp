// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/Policy.h"
#include <cassert>
#include <iostream>
using namespace browfix;
int main() {
    constexpr auto original=0x000080A18E440303ULL; // Delphine
    constexpr auto lydia=0x000080818E440303ULL; // Lydia HPH scalp
    constexpr auto cleanHair=0x0000808182440303ULL;
    assert(classify(Material::hairTint,true,"FemaleBrows","","",original)==Kind::brow);
    assert(classify(Material::hairTint,true,"HPH_Hair_Line.001","","",original)==Kind::hairline);
    assert(classify(Material::hairTint,true,"Generic","textures\\actors\\FemaleBrows.dds","",original)==Kind::brow);
    assert(classify(Material::hairTint,true,"Generic","","meshes\\brows\\FemaleBrowsV.nif",original)==Kind::brow);
    assert(classify(Material::hairTint,true,"Main Hair","textures/hairline.dds","",original)==Kind::other);
    assert(classify(Material::hairTint,true,"Head","textures/brows/skin.dds","",original)==Kind::other);
    assert(classify(Material::hairTint,false,"Eyebrows","","",original)==Kind::other);
    assert(classify(Material::other,true,"Eyebrows","","",original)==Kind::other);
    assert(classify(Material::hairTint,true,"Hair","","facegeom/brow.nif",original)==Kind::other);
    assert(classify(Material::hairTint,true,"HairLineFemaleNord12","","facegeom/skyrim.esm/00013478.nif",original)==Kind::hairline);
    assert(classify(Material::hairTint,true,"AwFemScalpS","textures/hairline01.dds","facegeom/lydia.esp/000a2c8e.nif",lydia)==Kind::hairline);
    assert(classify(Material::hairTint,true,"AwFemHLLydia","textures/camellia2.dds","",cleanHair)==Kind::other);
    assert(classify(Material::hairTint,true,"AwFemHairLydia","textures/camellia2.dds","",cleanHair)==Kind::other);
    assert(classify(Material::hairTint,true,"AwFemScalpS","textures/hairline01.dds","",cleanHair)==Kind::other);
    assert(classify(Material::hairTint,true,"Scalp","textures/camellia2.dds","",lydia)==Kind::other);
    assert(classify(Material::hairTint,true,"SCALP","textures/HAIR_LINE01.DDS","",lydia)==Kind::hairline);
    assert(classify(Material::hairTint,true,"BrowHairline","textures/hairline01.dds","",lydia)==Kind::brow);
    assert(classify(Material::hairTint,true,"Scalp","textures/hairline01.dds","",lydia & ~decal)==Kind::other);
    assert(classify(Material::hairTint,false,"Scalp","textures/hairline01.dds","",lydia)==Kind::other);
    assert(fixedFlags(0)==0x100000008ULL);
    assert(fixedFlags(0xFFFFFFFF00000000ULL)==0xFFFFFFFF00000008ULL);
    assert(fixedFlags(original,true)==0x000080A18244030BULL);
    assert(fixedFlags(lydia,true)==0x000080818244030BULL);
    assert(fixedFlags(original,false)==0x000080A18E44030BULL);
    assert(fixedFlags(decal,true)==(decal|fixMask));
    assert(fixedFlags(dynamicDecal,true)==(dynamicDecal|fixMask));
    assert(fixedFlags(fixedFlags(original,true),true)==fixedFlags(original,true));
    assert(fixedFlags(fixedFlags(0x12345678))==fixedFlags(0x12345678));
    Group both; both.add(Kind::hairline); both.add(Kind::other);
    assert(!both.eligible() && !both.allowDecalRemoval());
    Group yes; yes.add(Kind::hairline); yes.add(Kind::hairline);
    assert(yes.eligible() && yes.allowDecalRemoval());
    Group no; no.add(Kind::other); assert(!no.eligible() && !no.allowDecalRemoval());
    Group mixed; mixed.add(Kind::brow); mixed.add(Kind::hairline);
    assert(mixed.eligible() && !mixed.allowDecalRemoval());
    Group brows; brows.add(Kind::brow); assert(brows.eligible() && !brows.allowDecalRemoval());
    Group empty; assert(!empty.eligible() && !empty.allowDecalRemoval());
    // Confirm the exact original/patched shader values from Skaggi Test C.
    constexpr auto beard=0x000080208E44030BULL;
    constexpr auto scar=0x000080808E600303ULL;
    constexpr auto maleBrow=0x000080A08E440303ULL;
    constexpr auto npc="meshes/actors/character/facegendata/facegeom/skyrim.esm/000133b8.nif";
    assert(classify(Material::hairTint,true,"HumanBeard08","textures/actors/character/beards/BeardShort05.DDS",npc,beard)==Kind::beard);
    assert(fixedFlags(beard,true)==0x000080218244030BULL);
    assert(classify(Material::hairTint,true,"BrowsMaleHumanoid05","Actors/Character/MaleBrows/MaleBrow_5.dds",npc,maleBrow)==Kind::maleBrow);
    assert(fixedFlags(maleBrow,true)==0x000080A18244030BULL);
    assert(classify(Material::skinTint,true,"MarksMaleHumanoid11LeftGash","Actors/Character/Male/FaceDetails/FaceLeftSideGash11.dds",npc,scar)==Kind::scar);
    assert(classify(Material::skinTint,true,"MarksMaleHumanoid11RightGashR","Actors/Character/Male/FaceDetails/FaceRightSideGash11.dds",npc,scar)==Kind::scar);
    assert(fixedFlags(scar,true)==0x000080818260030BULL);
    assert(classify(Material::hairTint,true,"HumanBeardLong11_1bit","textures/actors/character/beards/BeardShort07.DDS",npc,0x000080A182440303ULL)==Kind::other);
    assert(classify(Material::hairTint,true,"HumanBeard42","textures/actors/character/beards/BeardShort07.DDS",npc,0x000080A08E44030BULL)==Kind::beard);
    assert(classify(Material::hairTint,true,"MaleHeadBrows_","textures/brows/MaleBrow01.dds","meshes/actors/character/faceparts/malebrows.nif",maleBrow)==Kind::maleBrow);
    assert(classify(Material::hairTint,true,"00UBE_FemaleBrows_001","textures/brows/brow.dds","meshes/!ube/brows/femalebrows.nif",maleBrow)==Kind::brow);
    assert(classify(Material::hairTint,true,"AwFemaleBrowsHP1Lydia","textures/actors/character/femalebrows/FemaleBrow_01.dds",npc,maleBrow)==Kind::brow);
    assert(classify(Material::hairTint,true,"CustomBrows","textures/brows/brow.dds",npc,maleBrow)==Kind::brow);
    assert(classify(Material::hairTint,true,"MALEBROW","textures/brows/FEMALEBROW.dds",npc,maleBrow)==Kind::brow);
    assert(classify(Material::hairTint,true,"Brow","textures/actors/character/male/brow.dds",npc,maleBrow)==Kind::maleBrow);
    assert(classify(Material::hairTint,true,"FaceBeard","textures/beard.dds",npc,beard & ~decal)==Kind::other);
    assert(classify(Material::hairTint,false,"Beard","textures/beard.dds",npc,beard)==Kind::other);
    assert(classify(Material::skinTint,true,"Beard","textures/beard.dds",npc,beard)==Kind::other);
    assert(classify(Material::skinTint,true,"Skin","textures/actors/character/male/MaleHead.dds",npc,scar)==Kind::other);
    assert(classify(Material::skinTint,true,"FacePaint","textures/actors/character/male/FaceDetails/warpaint.dds",npc,scar)==Kind::other);
    assert(classify(Material::skinTint,true,"MaskLeftSide","textures/actors/character/male/FaceDetails/FaceLeftSideGash11.dds","meshes/actors/character/character assets/faceparts/MaskLeftSide.nif",scar)==Kind::scar);
    assert(classify(Material::skinTint,true,"MaskLeftSide","","meshes/actors/character/character assets/faceparts/MaskLeftSide.nif",scar)==Kind::other);
    assert(classify(Material::skinTint,true,"ArmorScar","textures/armor/Scar.dds","meshes/armor/shoulder.nif",scar)==Kind::other);
    assert(classify(Material::skinTint,false,"FaceScar","textures/FaceDetails/FaceScar.dds",npc,scar)==Kind::other);
    assert(classify(Material::skinTint,true,"FaceScar","textures/FaceDetails/FaceScar.dds",npc,scar & ~dynamicDecal)==Kind::other);
    assert(classify(Material::other,true,"FaceScar","textures/FaceDetails/FaceScar.dds",npc,scar)==Kind::other);
    assert(!decalEligible(Kind::brow) && decalEligible(Kind::maleBrow));
    assert(fixedFlags(fixedFlags(scar,true),true)==fixedFlags(scar,true));
    Group mixedBrow; mixedBrow.add(Kind::maleBrow); mixedBrow.add(Kind::brow);
    assert(mixedBrow.eligible() && !mixedBrow.allowDecalRemoval());
    Group sharedBeard; sharedBeard.add(Kind::beard); sharedBeard.add(Kind::other);
    assert(!sharedBeard.eligible() && !sharedBeard.allowDecalRemoval());
    Group scars; scars.add(Kind::scar); scars.add(Kind::scar);
    assert(scars.eligible() && scars.allowDecalRemoval());
    Group male; male.add(Kind::maleBrow); male.add(Kind::maleBrow);
    assert(male.eligible() && male.allowDecalRemoval());
    assert(classify(Material::hairTint,true,"HumanBeardLong11_1bit","textures/beard.dds",npc,beard)==Kind::other);
    assert(classify(Material::skinTint,true,"Scarf","textures/scarf.dds","meshes/actors/character/scarf.nif",scar)==Kind::other);
    assert(classify(Material::hairTint,true,"Generic","textures/beard.dds","meshes/actors/character/character assets/beards/humanbeardlong11_1bit.nif",beard)==Kind::other);
    // Regression: these vanilla male hairlines already contain both
    // additive repair bits. No change to their original decal flags.
    constexpr auto existingMaleHairline=0x002080A18E44030BULL;
    constexpr auto skaggiHair=0x0020802182440303ULL;
    constexpr auto alvorHair=0x002080218244030BULL;
    assert((existingMaleHairline & fixMask)==fixMask);
    assert(hasDecalPair(existingMaleHairline));
    assert(classify(Material::hairTint,true,"HairLineMaleNord19","textures/hair/HairLong.dds",npc,existingMaleHairline)==Kind::other);
    assert(classify(Material::hairTint,true,"HairLineMaleNord07","textures/hair/HairLong.dds","facegeom/skyrim.esm/00013475.nif",existingMaleHairline)==Kind::other);
    assert(classify(Material::hairTint,true,"HairMaleNord19","textures/hair/HairLong.dds",npc,skaggiHair)==Kind::other);
    assert(classify(Material::hairTint,true,"HairMaleNord07","textures/hair/HairLong.dds",npc,alvorHair)==Kind::other);
    assert(classify(Material::hairTint,true,"AwFemScalpS","textures/hairline01.dds","",lydia | fixMask)==Kind::other);
    assert(classify(Material::hairTint,true,"HairLineFemaleNord12","","",original | fixMask)==Kind::other);
    assert(classify(Material::hairTint,true,"HairLineMaleNord19","","",existingMaleHairline & ~vertexAlpha)==Kind::hairline);
    assert(classify(Material::hairTint,true,"HairLineMaleNord19","","",existingMaleHairline & ~zBufferWrite)==Kind::hairline);
    assert(classify(Material::hairTint,true,"HairLineMaleNord19","","",existingMaleHairline & ~decalMask)==Kind::other);
    Group protectedHairline;
    protectedHairline.add(classify(Material::hairTint,true,"HairLineMaleNord19","","",existingMaleHairline));
    assert(!protectedHairline.eligible());
    protectedHairline.add(Kind::maleBrow);
    assert(!protectedHairline.eligible());
    // Beard, male brow and scar decal changes must not inherit the hairline guard.
    assert(classify(Material::hairTint,true,"HumanBeard08","textures/beard.dds",npc,beard | fixMask)==Kind::beard);
    assert(classify(Material::hairTint,true,"BrowsMaleHumanoid05","textures/malebrow.dds",npc,maleBrow | fixMask)==Kind::maleBrow);
    assert(classify(Material::skinTint,true,"MarksMaleHumanoid11LeftGash","textures/FaceDetails/FaceLeftSideGash11.dds",npc,scar | fixMask)==Kind::scar);
    // Actual legacy Bijin Lydia records from the successful mesh test.
    constexpr auto bijinBrow=0x000080A08E440303ULL;
    constexpr auto bijinHairline=0x000080A18E440303ULL;
    constexpr auto bijinHair=0x000080A18244030BULL;
    assert(classifyLateFace(Material::hairTint,true,"LydiaBrowsHP","actors/character/Lydia/femalebrows/femalebrow09.dds",bijinBrow)==Kind::brow);
    assert(fixedFlags(bijinBrow,false)==0x000080A18E44030BULL);
    assert(classifyLateFace(Material::hairTint,true,"LydiaHairlineHP2","data/textures/actors/character/lydia/hair/long.dds",bijinHairline)==Kind::hairline);
    assert(fixedFlags(bijinHairline,true)==bijinHair);
    assert(classifyLateFace(Material::hairTint,true,"LydiaHairlineHP","textures/dawn.dds",bijinHair)==Kind::other);
    assert(classifyLateFace(Material::hairTint,true,"LydiaHairHP","textures/dawn.dds",bijinHair)==Kind::other);
    assert(classifyLateFace(Material::hairTint,true,"HairLineMaleNord19","textures/hair/HairLong.dds",existingMaleHairline)==Kind::other);
    assert(classifyLateFace(Material::hairTint,true,"LydiaBrowsHP","textures/brow.dds",fixedFlags(bijinBrow,false))==Kind::other);
    assert(classifyLateFace(Material::hairTint,true,"LydiaHairlineHP2","textures/long.dds",bijinHair)==Kind::other);
    assert(classifyLateFace(Material::hairTint,false,"LydiaBrowsHP","textures/brow.dds",bijinBrow)==Kind::other);
    assert(classifyLateFace(Material::hairTint,true,"MaleBrows","textures/malebrow.dds",maleBrow)==Kind::other);
    assert(classifyLateFace(Material::hairTint,true,"HumanBeard08","textures/beard.dds",beard)==Kind::other);
    assert(classifyLateFace(Material::skinTint,true,"MarksMaleHumanoid11LeftGash","textures/FaceDetails/FaceLeftSideGash11.dds",scar)==Kind::other);
    assert(classifyLateFace(Material::hairTint,true,"LydiaHairHP","textures/hairline.dds",bijinHairline)==Kind::other);
    assert(classifyLateFace(Material::hairTint,true,"LydiaHairlineHP2","textures/long.dds",bijinHairline & ~decal)==Kind::other);
    std::cout<<"All shader policy assertions passed.\n";
}
