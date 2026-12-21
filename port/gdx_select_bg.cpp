/* port/gdx_select_bg.cpp -- optional per-pilot full-screen backgrounds for the machine settings screen.
 *
 * Stock draws a flat grey fill behind the settings screen and one shared framed image behind every pilot's
 * portrait. A texture pack can now ship one full-screen background per pilot at
 *     textures/pack/port/selectbg/<Pilot>      (native 320x240 RGBA32; any integer multiple, e.g. 1920x1440)
 * When the entry exists for the selected pilot, the settings screen draws it instead of the grey fill and hides
 * the shared portrait frame. Pilots without an entry keep the stock look, so packs can add them one at a time.
 *
 * Mechanism: the same one the G-NET card uses (AssetLoader.cpp). Each pilot gets a blank native buffer registered
 * under its key; the SETTIMG pack probe then swaps in the pack's hi-res image. Single-player only.
 */
#include "ship/Context.h"
#include "ship/resource/ResourceManager.h"
#include "ship/resource/archive/ArchiveManager.h"
#include <cstddef>
#include <cstdlib>
#include <string>

extern "C" void GDiffuser_RegisterLoadedAssetBuffer(const void* buffer, size_t size, const char* key);

namespace {
constexpr int kPilots = 30;
constexpr size_t kBufSize = 320 * 240 * 4; // RGBA32: full colour, no 5-bit banding

/* Same order as the CHARACTER_* enum (sPortraitCompTexInfos in decomp/src/overlays/ovl_i4/machine.c). */
const char* const kNames[kPilots] = {
    "CaptainFalcon", "DrStewart",    "Pico",          "SamuraiGoroh", "JodySummer",  "MightyGazelle",
    "MrEad",         "Baba",         "Octoman",       "GomarAndShioh", "KateAlen",   "RogerBuster",
    "JamesMcCloud",  "Leon",         "AntonioGuster", "BlackShadow",  "MichaelChain", "JackLevin",
    "SuperArrow",    "MrsArrow",     "JohnTanaka",    "Beastman",     "Zoda",        "DrClash",
    "SilverNeelsen", "BioRex",       "Draq",          "Billy",        "TheSkull",    "BloodFalcon",
};

void* sBuffers[kPilots];

std::string KeyFor(int pilot) {
    return std::string("port/selectbg/") + kNames[pilot];
}
} // namespace

/* Returns the registered native buffer for `pilot` when the mounted packs carry its background, else NULL.
 * Checked every call (one hash lookup), so packs toggled at runtime take effect on the next frame. */
extern "C" void* gdx_select_bg_texture(int pilot) {
    if ((pilot < 0) || (pilot >= kPilots)) {
        return nullptr;
    }
    auto ctx = Ship::Context::GetInstance();
    if (ctx == nullptr) {
        return nullptr;
    }
    auto rm = ctx->GetResourceManager();
    if ((rm == nullptr) || (rm->GetArchiveManager() == nullptr)) {
        return nullptr;
    }
    const std::string key = KeyFor(pilot);
    if (!rm->GetArchiveManager()->HasFile("textures/pack/" + key)) {
        return nullptr;
    }
    if (sBuffers[pilot] == nullptr) {
        sBuffers[pilot] = std::calloc(1, kBufSize);
        if (sBuffers[pilot] == nullptr) {
            return nullptr;
        }
        GDiffuser_RegisterLoadedAssetBuffer(sBuffers[pilot], kBufSize, key.c_str());
    }
    return sBuffers[pilot];
}
