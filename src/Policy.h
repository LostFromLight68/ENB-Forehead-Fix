// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string_view>

namespace browfix {
inline constexpr std::uint64_t vertexAlpha = UINT64_C(1) << 3;
inline constexpr std::uint64_t zBufferWrite = UINT64_C(1) << 32;
inline constexpr std::uint64_t decal = UINT64_C(1) << 26;
inline constexpr std::uint64_t dynamicDecal = UINT64_C(1) << 27;
inline constexpr std::uint64_t decalMask = decal | dynamicDecal;
inline constexpr std::uint64_t fixMask = vertexAlpha | zBufferWrite;
constexpr char lower(char c) noexcept {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a'-'A')) : c;
}
constexpr bool startsAt(std::string_view s, std::size_t pos, std::string_view needle) noexcept {
    if (pos > s.size() || needle.size() > s.size()-pos) return false;
    for (std::size_t j = 0; j < needle.size(); ++j) {
        if (lower(s[pos+j]) != needle[j]) return false;
    }
    return true;
}
constexpr bool contains(std::string_view s, std::string_view needle) noexcept {
    for (std::size_t i=0; i<s.size(); ++i) if (startsAt(s,i,needle)) return true;
    return false;
}
constexpr std::string_view basename(std::string_view s) noexcept {
    const auto slash=s.find_last_of("/\\");
    return slash == std::string_view::npos ? s : s.substr(slash+1);
}
constexpr bool hairline(std::string_view s) noexcept {
    for (std::size_t i=0; i<s.size(); ++i) {
        if (!startsAt(s,i,"hair")) continue;
        std::size_t j=i+4;
        while (j<s.size() && (s[j]==' ' || s[j]=='_' || s[j]=='.' || s[j]=='-')) ++j;
        if (startsAt(s,j,"line")) return true;
    }
    return false;
}
enum class Material { other, hairTint, skinTint };
enum class Kind { other, brow, hairline, maleBrow, beard, scar };
constexpr bool hasDecalPair(std::uint64_t flags) noexcept {
    return (flags & decalMask) == decalMask;
}
constexpr bool maleBrowMarker(std::string_view name, std::string_view diffuse,
                              std::string_view path) noexcept {
    // "female" contains "male". Explicit or conflicting female evidence
    // must keep the original additive-only brow treatment.
    const auto file = basename(path);
    if (contains(name,"female") || contains(diffuse,"female") || contains(file,"female"))
        return false;
    return contains(name,"male") || contains(diffuse,"male") ||
           contains(file,"male");
}
constexpr bool scarMarker(std::string_view s) noexcept {
    return (contains(s,"scar") && !contains(s,"scarf")) || contains(s,"gash");
}
constexpr bool characterMesh(std::string_view path) noexcept {
    return contains(path,"facegeom") || contains(path,"character") ||
           contains(path,"headpart") || contains(path,"!ube") ||
           contains(path,"highpoly") || contains(path,"high poly");
}
constexpr Kind classify(Material material, bool alpha, std::string_view name,
                        std::string_view diffuse, std::string_view nifPath,
                        std::uint64_t flags) noexcept {
    if (!alpha) return Kind::other;
    const auto texture = basename(diffuse);
    const auto file = basename(nifPath);
    const auto paired = hasDecalPair(flags);
    const auto standalone = !contains(nifPath,"facegeom");
    if (material == Material::skinTint) {
        // Only identifiable facial scar overlays, never the main skin,
        // generic masks, tattoos or unrelated Skin Tint materials.
        const bool faceContext = contains(diffuse,"facedetails") ||
                                 characterMesh(nifPath);
        const bool identified = scarMarker(name) || scarMarker(texture) ||
                                (standalone && scarMarker(file));
        return paired && faceContext && identified ? Kind::scar : Kind::other;
    }
    if (material != Material::hairTint) return Kind::other;
    // Preserve the original brow rule. Apply the new decal correction
    // only to explicitly male brows; female/ambiguous brows stay additive.
    if (contains(name,"brow") || contains(texture,"brow") ||
        (standalone && contains(file,"brow")))
        return maleBrowMarker(name,diffuse,nifPath) ? Kind::maleBrow : Kind::brow;
    // A hairline that already writes depth and uses vertex alpha is not
    // sufficient evidence of a fault. Preserve its original decal flags.
    // Vanilla male hairlines (including Skaggi and Alvor) need this guard.
    const bool hairlineNeedsFix = (flags & fixMask) != fixMask;
    if (hairline(name)) return hairlineNeedsFix ? Kind::hairline : Kind::other;
    // Only the paired-decal beard overlay qualifies, not ordinary opaque
    // beard strands (e.g. _1bit), nor any mesh by texture alone unless the
    // texture/file explicitly identifies facial hair.
    if (paired && !contains(name,"1bit") && !(standalone && contains(file,"1bit")) &&
        (contains(name,"beard") || contains(texture,"beard") ||
         (standalone && contains(file,"beard"))))
        return Kind::beard;
    // Retain the v1.1 scalp identification, with the same guard.
    if (contains(name,"scalp") && hairline(texture) && paired)
        return hairlineNeedsFix ? Kind::hairline : Kind::other;
    return Kind::other;
}
// Legacy Bethesda version-83 FaceGen meshes require a different geometry
// representation. Scope this experimental path to FaceGen files, and use
// only the confirmed paired-decal brow / hairline signature.
constexpr bool isLegacyFaceGen(std::uint32_t version,std::string_view path) noexcept {
    return version==83 && contains(path,"facegeom");
}
constexpr Kind classifyLegacyFace(std::uint32_t version, Material material, bool alpha,
                                 std::string_view name, std::string_view diffuse,
                                 std::string_view path, std::uint64_t flags) noexcept {
    if (!isLegacyFaceGen(version,path) || material != Material::hairTint || !alpha ||
        !hasDecalPair(flags) || (flags & fixMask) == fixMask) return Kind::other;
    const auto kind=classify(material,alpha,name,diffuse,path,flags);
    return kind==Kind::brow || kind==Kind::hairline ? kind : Kind::other;
}
constexpr bool decalEligible(Kind kind) noexcept {
    return kind==Kind::hairline || kind==Kind::maleBrow ||
           kind==Kind::beard || kind==Kind::scar;
}
constexpr const char* kindLabel(Kind kind) noexcept {
    switch (kind) {
        case Kind::brow: return "Brow";
        case Kind::maleBrow: return "Male brow";
        case Kind::hairline: return "Hairline";
        case Kind::beard: return "Beard";
        case Kind::scar: return "Scar";
        default: return "Other";
    }
}
constexpr std::uint64_t fixedFlags(std::uint64_t f, bool allowDecalRemoval=false) noexcept {
    const auto added = f | fixMask;
    return allowDecalRemoval && hasDecalPair(f) ? added & ~decalMask : added;
}
struct Group {
    bool anyTarget=false;
    bool anyOther=false;
    bool anyAdditiveOnly=false;
    constexpr void add(Kind kind) noexcept {
        anyTarget |= kind != Kind::other;
        anyOther |= kind == Kind::other;
        anyAdditiveOnly |= kind != Kind::other && !decalEligible(kind);
    }
    constexpr bool eligible() const noexcept { return anyTarget && !anyOther; }
    constexpr bool allowDecalRemoval() const noexcept { return eligible() && !anyAdditiveOnly; }
};
}
