// SPDX-License-Identifier: GPL-3.0-or-later
#include "SKSE/SKSE.h"
#include "RE/Skyrim.h"
#include "Policy.h"
#include <algorithm>
#include <iterator>
#include <atomic>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace {
using Shader = RE::BSLightingShaderProperty;
using Flag = RE::BSShaderProperty::EShaderPropertyFlag;
using FlagIndex = RE::BSShaderProperty::EShaderPropertyFlag8;
constexpr REL::Version supported{1,7,104,0};
static_assert(static_cast<std::uint64_t>(Flag::kVertexAlpha) == browfix::vertexAlpha);
static_assert(static_cast<std::uint64_t>(Flag::kZBufferWrite) == browfix::zBufferWrite);
static_assert(static_cast<std::uint64_t>(Flag::kDecal) == browfix::decal);
static_assert(static_cast<std::uint64_t>(Flag::kDynamicDecal) == browfix::dynamicDecal);
std::atomic_uint64_t loads{0}, fixes{0}, decalFixes{0}, sharedSkips{0};
std::atomic_uint32_t errors{0}, unclassifiedMasks{0};
std::atomic_uint64_t lateCalls{0}, legacyScans{0};
thread_local RE::NiStream* activeStream = nullptr;

std::string_view sv(const char* s) noexcept { return s ? std::string_view{s} : std::string_view{}; }

struct Entry {
    browfix::Group select;
    std::string_view name;
    browfix::Kind kind=browfix::Kind::other;
};

void patchScene(RE::NiStream* stream, RE::NiAVObject* lateFace, std::string_view path)
{
    const bool late=lateFace!=nullptr;
    const auto lateNumber=late ? ++lateCalls : 0;
    const bool traceLegacy=stream && stream->header.version==83 &&
        browfix::contains(path,"facegeom") && ++legacyScans<=40;
    std::size_t matched=0, changed=0;
    std::unordered_map<Shader*,Entry> groups;
    std::unordered_set<RE::BSGeometry*> seen;
    auto consider = [&](RE::BSGeometry* geom) {
        if (!geom || !seen.insert(geom).second) return;
        auto& data=geom->GetGeometryRuntimeData();
        auto* prop=data.shaderProperty.get();
        if (!prop) return;
        auto* rtti=prop->GetRTTI();
        if (!rtti || sv(rtti->GetName())!="BSLightingShaderProperty") return;
        auto* shader=static_cast<Shader*>(prop);
        auto* mat=shader->material;
        if (!mat || mat->GetType()!=RE::BSShaderMaterial::Type::kLighting) return;
        using Feature = RE::BSShaderMaterial::Feature;
        const auto feature=mat->GetFeature();
        const auto material=feature==Feature::kHairTint ? browfix::Material::hairTint :
            feature==Feature::kFaceGenRGBTint ? browfix::Material::skinTint : browfix::Material::other;
        if (material==browfix::Material::other) return;
        const auto name=sv(geom->name.c_str());
        auto* lighting=static_cast<RE::BSLightingShaderMaterialBase*>(mat);
        const auto diffuse=lighting->textureSet
            ? sv(lighting->textureSet->GetTexturePath(RE::BSTextureSet::Texture::kDiffuse))
            : std::string_view{};
        const auto flags=shader->flags.underlying();
        const auto kind=late ? browfix::classifyLateFace(material,static_cast<bool>(data.alphaProperty),name,diffuse,flags)
            : browfix::classify(material,static_cast<bool>(data.alphaProperty),name,diffuse,path,flags);
        if (kind!=browfix::Kind::other) ++matched;
        // A player headpart may be loaded before its scar texture is assigned.
        // Log ambiguous face masks for diagnostics only; never modify them.
        if (!late && kind==browfix::Kind::other && material==browfix::Material::skinTint &&
            data.alphaProperty && browfix::hasDecalPair(shader->flags.underlying()) &&
            browfix::characterMesh(path) &&
            (browfix::contains(name,"maskleftside") || browfix::contains(name,"maskrightside") ||
             browfix::contains(browfix::basename(path),"maskleftside") ||
             browfix::contains(browfix::basename(path),"maskrightside"))) {
            if (++unclassifiedMasks<=30)
                spdlog::info("Unmodified ambiguous scar mask: {} | {} | {}",name,diffuse,path);
        }
        auto& entry=groups[shader];
        entry.select.add(kind);
        if (kind!=browfix::Kind::other) {
            entry.name=name;
            entry.kind=kind;
        }
    };
    auto visitRoot = [&](RE::NiObject* root) {
        if (!root) return;
        if (auto* geom=root->AsGeometry()) consider(geom);
        else if (auto* node=root->AsNode()) {
            RE::BSVisit::TraverseScenegraphGeometries(node,[&](RE::BSGeometry* geom) {
                consider(geom);
                return RE::BSVisit::BSVisitControl::kContinue;
            });
        }
    };
    if (stream) {
        for (const auto& obj: stream->objects) {
            if (obj) consider(obj->AsGeometry());
        }
        // Keep the original root traversal and shared-property safeguard.
        for (const auto& root: stream->topObjects) visitRoot(root.get());
    } else {
        visitRoot(lateFace);
    }
    for (const auto& [shader,entry]: groups) {
        if (!entry.select.eligible()) {
            if (entry.select.anyTarget && ++sharedSkips<=30)
                spdlog::warn("Skipped shared property with non-target shape: {}",entry.name);
            continue;
        }
        auto before=shader->flags.underlying();
        const auto expected=browfix::fixedFlags(before,entry.select.allowDecalRemoval());
        if (expected==before) continue;
        const bool removeDecals=(before & browfix::decalMask)!=(expected & browfix::decalMask);
        // Use the engine setter, not a hard-coded struct address or custom shader.
        if (!shader->flags.any(Flag::kVertexAlpha))
            shader->SetFlags(FlagIndex::kVertexAlpha,true);
        if (!shader->flags.any(Flag::kZBufferWrite))
            shader->SetFlags(FlagIndex::kZBufferWrite,true);
        // Change only the two confirmed decal bits, and only on properties
        // used exclusively by decal-eligible target shapes.
        if (removeDecals) {
            shader->SetFlags(FlagIndex::kDecal,false);
            shader->SetFlags(FlagIndex::kDynamicDecal,false);
        }
        const auto after=shader->flags.underlying();
        if (after!=expected) {
            if (++errors<=10) spdlog::warn("Unexpected shader flags: {} | {:016X} expected {:016X} got {:016X}",
                entry.name,before,expected,after);
            continue;
        }
        if (removeDecals) {
            const auto count=++decalFixes;
            if (count<=100 || count%500==0)
                spdlog::info("{} decal fix #{}: {} | {:016X} -> {:016X} | {}",
                    browfix::kindLabel(entry.kind),count,entry.name,before,after,path);
        }
        ++changed;
        if (late && changed<=20)
            spdlog::info("FaceGen fallback patched: {} | {:016X} -> {:016X}",entry.name,before,after);
        const auto count=++fixes;
        if (count<=100 || count%500==0)
            spdlog::info("Patched #{}: {} | {:016X} -> {:016X} | {}",count,
                entry.name,before,after,path);
    }
    if (traceLegacy)
        spdlog::info("Legacy FaceGen stream: {} | {} geometries | {} candidates | {} corrected",path,seen.size(),matched,changed);
    if (late && (lateNumber<=40 || changed))
        spdlog::info("FaceGen fallback #{}: {} | {} geometries | {} candidates | {} corrected",
            lateNumber,sv(lateFace->name.c_str()),seen.size(),matched,changed);
}

void patchStream(RE::NiStream* stream)
{
    const auto n=++loads;
    if (n <= 5) spdlog::info("NIF-load hook reached #{} ({} stream objects, {} roots)",n,
                              stream->objects.size(),stream->topObjects.size());
    const auto path = std::string_view(stream->inputFilePath,
        std::find(std::begin(stream->inputFilePath),std::end(stream->inputFilePath),'\0') -
        std::begin(stream->inputFilePath));
    patchScene(stream,nullptr,path);
}

// The pinned AE headers declare FixSkinInstances at slot 0x3E.
// A narrow, idempotent fallback after the original FaceGen skin setup;
// not an every-frame render hook. Whether legacy Bijin heads reach this
// exact hook needs to be established by the game log.
struct FaceGenHook {
    using Fn=void(*)(RE::BSFaceGenNiNode*,RE::NiNode*,bool);
    static inline REL::Relocation<Fn> original;
    static void thunk(RE::BSFaceGenNiNode* face, RE::NiNode* skeleton, bool arg) {
        original(face,skeleton,arg);
        if (!face) return;
        try { patchScene(nullptr,face,"facegeom/[assembled]"); }
        catch (const std::exception& e) {
            if (++errors<=10) spdlog::error("FaceGen fallback failed: {}",e.what());
        }
        catch (...) {
            if (++errors<=10) spdlog::error("FaceGen fallback failed");
        }
    }
    static void install() {
        REL::Relocation<std::uintptr_t> table{RE::BSFaceGenNiNode::VTABLE[0]};
        original=table.write_vfunc(0x3E,thunk);
    }
};

// Both classes override or own slot 0x0F in the pinned 7.1.0 headers.
// Hook each vtable separately and preserve its original. No inline code patches.
template<class Stream>
struct LoadHook {
    using Fn=bool(*)(Stream*);
    static inline REL::Relocation<Fn> original;
    static bool thunk(Stream* stream) {
        struct Scope {
            RE::NiStream* previous;
            explicit Scope(RE::NiStream* current): previous(activeStream){activeStream=current;}
            ~Scope(){activeStream=previous;}
        } scope(stream);
        const bool loaded=original(stream);
        if (loaded && stream && scope.previous!=stream) {
            try { patchStream(stream); }
            catch (const std::exception& e) {
                if (++errors<=10) spdlog::error("NIF scan failed: {}",e.what());
            }
            catch (...) {
                if (++errors<=10) spdlog::error("NIF scan failed");
            }
        }
        return loaded;
    }
    static void install() {
        REL::Relocation<std::uintptr_t> table{Stream::VTABLE[0]};
        original=table.write_vfunc(0x0F,thunk);
    }
};
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    if (!skse || skse->IsEditor() || skse->RuntimeVersion()!=supported) return false;
    SKSE::Init(skse);
    spdlog::flush_on(spdlog::level::info);
    spdlog::info("Experimental ENB Brow Runtime 0.4.0 (Bijin FaceGen fallback test); only Skyrim 1.7.104.0 is enabled");
    // Resolve all address-library vtables before altering any.
    const REL::Relocation<std::uintptr_t> ni{RE::NiStream::VTABLE[0]};
    const REL::Relocation<std::uintptr_t> bs{RE::BSStream::VTABLE[0]};
    const REL::Relocation<std::uintptr_t> fg{RE::BSFaceGenNiNode::VTABLE[0]};
    if (!ni.address() || !bs.address() || !fg.address() || ni.address()==bs.address() ||
        fg.address()==ni.address() || fg.address()==bs.address()) {
        spdlog::error("Unexpected stream or FaceGen addresses; no hooks installed");
        return false;
    }
    LoadHook<RE::NiStream>::install();
    LoadHook<RE::BSStream>::install();
    spdlog::info("Installed NiStream / BSStream LoadStream hooks");
    FaceGenHook::install();
    spdlog::info("Installed BSFaceGenNiNode FixSkinInstances fallback hook");
    return true;
}
