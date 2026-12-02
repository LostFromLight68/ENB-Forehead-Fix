// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/Policy.h"
#include <cassert>
#include <iostream>
using namespace browfix;
int main() {
    constexpr auto original=0x000080A18E440303ULL; // Delphine
    constexpr auto lydia=0x000080818E440303ULL; // Lydia HPH scalp
    constexpr auto cleanHair=0x0000808182440303ULL;
    assert(classify(true,true,"FemaleBrows","","",original)==Kind::brow);
    assert(classify(true,true,"HPH_Hair_Line.001","","",original)==Kind::hairline);
    assert(classify(true,true,"Generic","textures\\actors\\FemaleBrows.dds","",original)==Kind::brow);
    assert(classify(true,true,"Generic","","meshes\\brows\\FemaleBrowsV.nif",original)==Kind::brow);
    assert(classify(true,true,"Main Hair","textures/hairline.dds","",original)==Kind::other);
    assert(classify(true,true,"Head","textures/brows/skin.dds","",original)==Kind::other);
    assert(classify(true,false,"Eyebrows","","",original)==Kind::other);
    assert(classify(false,true,"Eyebrows","","",original)==Kind::other);
    assert(classify(true,true,"Hair","","facegeom/brow.nif",original)==Kind::other);
    assert(classify(true,true,"HairLineFemaleNord12","","facegeom/skyrim.esm/00013478.nif",original)==Kind::hairline);
    assert(classify(true,true,"AwFemScalpS","textures/hairline01.dds","facegeom/lydia.esp/000a2c8e.nif",lydia)==Kind::hairline);
    assert(classify(true,true,"AwFemHLLydia","textures/camellia2.dds","",cleanHair)==Kind::other);
    assert(classify(true,true,"AwFemHairLydia","textures/camellia2.dds","",cleanHair)==Kind::other);
    assert(classify(true,true,"AwFemScalpS","textures/hairline01.dds","",cleanHair)==Kind::other);
    assert(classify(true,true,"Scalp","textures/camellia2.dds","",lydia)==Kind::other);
    assert(classify(true,true,"SCALP","textures/HAIR_LINE01.DDS","",lydia)==Kind::hairline);
    assert(classify(true,true,"BrowHairline","textures/hairline01.dds","",lydia)==Kind::brow);
    assert(classify(true,true,"Scalp","textures/hairline01.dds","",lydia & ~decal)==Kind::other);
    assert(classify(true,false,"Scalp","textures/hairline01.dds","",lydia)==Kind::other);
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
    std::cout<<"All 34 shader policy assertions passed.\n";
}
