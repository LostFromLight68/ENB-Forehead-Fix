// SPDX-License-Identifier: GPL-3.0-or-later
#include "SKSE/SKSE.h"
#include "RE/Skyrim.h"
#include "RE/N/NiGeometry.h"
#include "RE/N/NiTriShape.h"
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
std::atomic_uint64_t legacyScans{0};
thread_local RE::NiStream* activeStream = nullptr;

std::string_view sv(const char* s) noexcept { return s ? std::string_view{s} : std::string_view{}; }

struct Entry {
    browfix::Group select;
    std::string_view name;
    browfix::Kind kind=browfix::Kind::other;
    bool legacyTarget=false;
};

void patchScene(RE::NiStream* stream, std::string_view path)
{
    const bool legacyFace=browfix::isLegacyFaceGen(stream->header.version,path);
    const bool traceLegacy=legacyFace && ++legacyScans<=40;
    std::size_t matched=0, changed=0, legacyMatched=0, legacyChanged=0, tracedObjects=0;
    std::unordered_map<Shader*,Entry> groups;
    std::unordered_set<RE::BSGeometry*> seen;
    std::unordered_set<RE::NiGeometry*> seenLegacy;
    auto propertyType = [](RE::NiProperty* prop) -> std::string_view {
        const auto* rtti=prop ? prop->GetRTTI() : nullptr;
        return rtti ? sv(rtti->GetName()) : std::string_view{};
    };
    // Both geometry representations share the same lighting property class.
    // Collect them into the same group map before changing any property.
    auto considerShader = [&](RE::NiProperty* prop, bool alpha, std::string_view name,
                              bool legacy, bool supportedShape) {
        if (propertyType(prop)!="BSLightingShaderProperty") return;
        auto* shader=static_cast<Shader*>(prop);
        auto* mat=shader->material;
        if (!mat || mat->GetType()!=RE::BSShaderMaterial::Type::kLighting) return;
        using Feature = RE::BSShaderMaterial::Feature;
        const auto feature=mat->GetFeature();
        const auto material=feature==Feature::kHairTint ? browfix::Material::hairTint :
            feature==Feature::kFaceGenRGBTint ? browfix::Material::skinTint : browfix::Material::other;
        if (material==browfix::Material::other) return;
        auto* lighting=static_cast<RE::BSLightingShaderMaterialBase*>(mat);
        const auto diffuse=lighting->textureSet
            ? sv(lighting->textureSet->GetTexturePath(RE::BSTextureSet::Texture::kDiffuse))
            : std::string_view{};
        const auto flags=shader->flags.underlying();
        const auto kind=legacy ? (supportedShape ? browfix::classifyLegacyFace(stream->header.version,material,alpha,name,diffuse,path,flags)
                                                : browfix::Kind::other)
            : browfix::classify(material,alpha,name,diffuse,path,flags);
        if (kind!=browfix::Kind::other) {
            ++matched;
            if (legacy) ++legacyMatched;
        }
        if (legacy && traceLegacy)
            spdlog::info("Legacy shader: {} | alpha={} | feature={} | flags={:016X} | {} | {}",
                name,alpha,static_cast<unsigned>(feature),flags,browfix::kindLabel(kind),diffuse);
        // A player headpart may be loaded before its scar texture is assigned.
        // Log ambiguous face masks for diagnostics only; never modify them.
        if (!legacy && kind==browfix::Kind::other && material==browfix::Material::skinTint &&
            alpha && browfix::hasDecalPair(flags) && browfix::characterMesh(path) &&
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
            entry.legacyTarget |= legacy;
        }
    };
    auto consider = [&](RE::BSGeometry* geom) {
        if (!geom || !seen.insert(geom).second) return;
        auto& data=geom->GetGeometryRuntimeData();
        considerShader(data.shaderProperty.get(),static_cast<bool>(data.alphaProperty),
                       sv(geom->name.c_str()),false,true);
    };
    auto considerObject = [&](RE::NiObject* object) {
        if (!object) return;
        if (auto* modern=object->AsGeometry()) { consider(modern); return; }
        if (!legacyFace) return;
        // AsGeometry only returns the SSE BSGeometry class. Older Bethesda
        // version-83 NIFs may retain a NiTriShape/NiGeometry instead.
        // Use the documented virtual type queries and the distinct layout
        // from the pinned CommonLib header. Never cast it to BSGeometry.
        auto* tri=object->AsNiTriShape();
        RE::NiGeometry* geom=tri ? static_cast<RE::NiGeometry*>(tri) : object->AsNiGeometry();
        if (!geom || !seenLegacy.insert(geom).second) return;
        const auto* rtti=object->GetRTTI();
        const auto shapeType=rtti ? sv(rtti->GetName()) : std::string_view{};
        const bool supportedShape=tri && shapeType=="NiTriShape";
        auto& data=geom->GetRuntimeData();
        auto* p1=data.spPropertyState.get();
        auto* p2=data.spEffectState.get();
        const auto type1=propertyType(p1), type2=propertyType(p2);
        const bool alpha=type1=="NiAlphaProperty" || type2=="NiAlphaProperty";
        const auto name=sv(geom->name.c_str());
        if (traceLegacy)
            spdlog::info("Legacy geometry: {} | {} | property1={} | property2={} | {}",name,shapeType,type1,type2,path);
        // Do not assume which legacy slot holds the alpha or lighting
        // property. Other legacy shape types are non-targets but still
        // participate in shared-property protection.
        considerShader(p1,alpha,name,true,supportedShape);
        if (p2!=p1) considerShader(p2,alpha,name,true,supportedShape);
    };
    auto visitRoot = [&](RE::NiObject* root) {
        if (!root) return;
        if (legacyFace) {
            if (traceLegacy) {
                const auto* rtti=root->GetRTTI();
                spdlog::info("Legacy root: {} | {}",rtti ? sv(rtti->GetName()) : std::string_view{},path);
            }
            if (auto* node=root->AsNode()) {
                RE::BSVisit::TraverseScenegraphObjects(node,[&](RE::NiAVObject* object) {
                    if (traceLegacy && tracedObjects++<40) {
                        const auto* rtti=object->GetRTTI();
                        spdlog::info("Legacy scene object: {} | {} | {}",sv(object->name.c_str()),
                            rtti ? sv(rtti->GetName()) : std::string_view{},path);
                    }
                    considerObject(object);
                    return RE::BSVisit::BSVisitControl::kContinue;
                });
            } else considerObject(root);
        } else if (auto* geom=root->AsGeometry()) consider(geom);
        else if (auto* node=root->AsNode()) {
            RE::BSVisit::TraverseScenegraphGeometries(node,[&](RE::BSGeometry* geom) {
                consider(geom);
                return RE::BSVisit::BSVisitControl::kContinue;
            });
        }
    };
    for (const auto& obj: stream->objects) {
        if (obj) considerObject(obj.get());
    }
    for (const auto& root: stream->topObjects) visitRoot(root.get());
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
        if (entry.legacyTarget) {
            ++legacyChanged;
            spdlog::info("Legacy FaceGen patched: {} | {:016X} -> {:016X} | {}",entry.name,before,after,path);
        }
        const auto count=++fixes;
        if (count<=100 || count%500==0)
            spdlog::info("Patched #{}: {} | {:016X} -> {:016X} | {}",count,
                entry.name,before,after,path);
    }
    if (traceLegacy || legacyChanged)
        spdlog::info("Legacy FaceGen stream: {} | {} modern geometries | {} legacy geometries | {} candidates ({} legacy) | {} corrected ({} legacy)",
            path,seen.size(),seenLegacy.size(),matched,legacyMatched,changed,legacyChanged);
}

void patchStream(RE::NiStream* stream)
{
    const auto n=++loads;
    if (n <= 5) spdlog::info("NIF-load hook reached #{} ({} stream objects, {} roots)",n,
                              stream->objects.size(),stream->topObjects.size());
    const auto path = std::string_view(stream->inputFilePath,
        std::find(std::begin(stream->inputFilePath),std::end(stream->inputFilePath),'\0') -
        std::begin(stream->inputFilePath));
    patchScene(stream,path);
}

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
    spdlog::info("Experimental ENB Brow Runtime 0.4.1 (legacy NiTriShape test); only Skyrim 1.7.104.0 is enabled");
    // Resolve all address-library vtables before altering any.
    const REL::Relocation<std::uintptr_t> ni{RE::NiStream::VTABLE[0]};
    const REL::Relocation<std::uintptr_t> bs{RE::BSStream::VTABLE[0]};
    if (!ni.address() || !bs.address() || ni.address()==bs.address()) {
        spdlog::error("Unexpected stream addresses; no hooks installed");
        return false;
    }
    LoadHook<RE::NiStream>::install();
    LoadHook<RE::BSStream>::install();
    spdlog::info("Installed NiStream / BSStream LoadStream hooks");
    spdlog::info("Legacy NiTriShape FaceGen scanner enabled (Bethesda version 83 only)");
    return true;
}
