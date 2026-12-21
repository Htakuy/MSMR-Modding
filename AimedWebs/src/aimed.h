// aimed.h: what the parts of Aimed Webs share.
//
// Aimed Webs does what its name says and nothing else; it runs on its own or beside a swing mod such as saltyb's Definitive Swinging, which keeps the
// triggers, the web hold and the hand animations. It does:
//   - marker: the game's zip-to-point marker on the wall target (internals 8.1c) [verified], or on a perch point or a ray hit from the camera past the
//             wall test's 40 m,
//   - webs:   in the air, the swing's candidate is the marker point [verified 2026-12-19],
//   - zip:    the game's own zip-to-point press (L2+R2; L1+R2 under Definitive Swinging) zips to the marker through the zip-to-wall move (forced
//             slot 90) [verified with L2+R2]. Nothing depends on another mod.
// Builds before 0.9.0 also owned the triggers, two webs, the hand animations and a swing physics simulation; all removed.
#pragma once

#include <atomic>
#include <cstdint>
#include <sstream>

namespace aimed {
    // Spider-Man's components, found by vtable on the sampler thread; 0 when not in the world.
    extern std::atomic<uintptr_t> g_tt;              // Hero::HeroTraversalTargeting (vtable exe+38b4fb8)
    extern std::atomic<uintptr_t> g_mover_manager;   // Hero::HeroMoverManager (vtable exe+38b2c98)
    extern std::atomic<uint32_t> g_hero_handle;

    // Written on the game thread each traversal update (marker.cpp).
    extern std::atomic<bool> g_airborne;             // the mover's airborne byte (+0x6ee)
    extern std::atomic<bool> g_marker;               // the marker shows a point of ours
    extern std::atomic<bool> g_marker_zip;           // ... and it is the wall target, so a zip can go there

    bool WallPoint(uintptr_t tt, float pos[3]);      // the wall target, 0.15 m off the surface
    bool MarkerPoint(float pos[3]);                  // the point the marker shows now (wall target or ray hit)
    bool WebTarget(float pos[3]);                    // where a web goes: the marker point
    bool ReadAirborne();

    namespace marker { bool Install(); void Tick(); }
    namespace swing { bool Install(); }
    void NoteWebPoint(const float p[3]);             // the point our last web was given (for the anchor check)
    bool WebPoint(float p[3], unsigned long long& at);   // ... and when (GetTickCount64)
}
