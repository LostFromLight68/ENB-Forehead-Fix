// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/Policy.h"
#include <cassert>
#include <iostream>
using namespace browfix;
int main() {
    assert(target(true,true,"FemaleBrows","",""));
    assert(target(true,true,"HPH_Hair_Line.001","",""));
    assert(target(true,true,"Generic","textures\\actors\\FemaleBrows.dds",""));
    assert(target(true,true,"Generic","","meshes\\brows\\FemaleBrowsV.nif"));
    assert(!target(true,true,"Main Hair","textures/hairline.dds",""));
    assert(!target(true,true,"Head","textures/brows/skin.dds",""));
    assert(!target(true,false,"Eyebrows","",""));
    assert(!target(false,true,"Eyebrows","",""));
    assert(!target(true,true,"Hair","","facegeom/brow.nif"));
    assert(fixedFlags(0)==0x100000008ULL);
    assert(fixedFlags(0xFFFFFFFF00000000ULL)==0xFFFFFFFF00000008ULL);
    assert(fixedFlags(fixedFlags(0x12345678))==fixedFlags(0x12345678));
    Group both; both.add(true); both.add(false); assert(!both.eligible());
    Group yes; yes.add(true); yes.add(true); assert(yes.eligible());
    Group no; no.add(false); assert(!no.eligible());
    std::cout<<"All 15 shader policy assertions passed.\n";
}
