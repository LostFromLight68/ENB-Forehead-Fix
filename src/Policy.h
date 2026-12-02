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
enum class Kind { other, brow, hairline };
constexpr bool hasDecalPair(std::uint64_t flags) noexcept {
    return (flags & decalMask) == decalMask;
}
constexpr Kind classify(bool hairTint, bool alpha, std::string_view name,
                        std::string_view diffuse, std::string_view nifPath,
                        std::uint64_t flags) noexcept {
    if (!hairTint || !alpha) return Kind::other;
    const auto texture = basename(diffuse);
    // Preserve the original brow rule, including standalone brow NIFs.
    if (contains(name,"brow") || contains(texture,"brow") ||
        (!contains(nifPath,"facegeom") && contains(basename(nifPath),"brow")))
        return Kind::brow;
    if (hairline(name)) return Kind::hairline;
    // Confirmed scalp case: a scalp-named shape using a hairline texture
    // and both decal bits. A hairline texture alone is insufficient.
    if (contains(name,"scalp") && hairline(texture) && hasDecalPair(flags))
        return Kind::hairline;
    return Kind::other;
}
constexpr std::uint64_t fixedFlags(std::uint64_t f, bool allowDecalRemoval=false) noexcept {
    const auto added = f | fixMask;
    return allowDecalRemoval && hasDecalPair(f) ? added & ~decalMask : added;
}
struct Group {
    bool anyTarget=false;
    bool anyOther=false;
    bool anyBrow=false;
    constexpr void add(Kind kind) noexcept {
        anyTarget |= kind != Kind::other;
        anyOther |= kind == Kind::other;
        anyBrow |= kind == Kind::brow;
    }
    constexpr bool eligible() const noexcept { return anyTarget && !anyOther; }
    constexpr bool allowDecalRemoval() const noexcept { return eligible() && !anyBrow; }
};
}
