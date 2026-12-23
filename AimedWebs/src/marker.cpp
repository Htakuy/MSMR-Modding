// marker.cpp: the wall marker and the zip to it (docs/internals/web-moves-and-afterimages.md section 8.1c).
//
// Marker: after GatherZipToGroundTarget (exe+999470) finds no authored zip-to-ground target, the game's wall target is copied into that record
// (handle = Spider-Man's, transform = identity at the point), so the aim manager shows its zip-to-point marker there (prompt slot 4)
// [verified 2026-12-19, probe 0.0.2].
// Zip (the game's own press since 0.9.1): the zip-to-ground transition (slot 94, exe+97f1a0) follows the record's actor, so with Spider-Man's handle it circled him [verified
// 2026-12-19]. When the record is ours the hook runs the zip-to-wall transition instead (slot 90, exe+97e8a0, flags bit 0 = forced), which
// goes to the wall target itself [verified 2026-12-19, probe 0.0.3, with the game's L2+R2 press]. 0.2.0-0.9.0: the press was both bumpers; since 0.9.1 the game's own press again
// (exe+98fd40), so it follows the binding in use (L1+R2 with Definitive Swinging).
// Reach: the wall test stops at about 40 m (short "hop" swings, maintainer 2026-12-19). Past it, the marker shows a ray hit from the camera along its forward
// vector (view 0: records [exe+7a34dd0], active mask [exe+7a34dd8], 0x1f70 bytes each, forward +0x20, position +0x30; internals crime-director section 10),
// cast with common/game/rays (SpidyVR's method). Such a point takes webs, not the zip (the zip goes to the wall target).
// 0.2.5 (maintainer, 2026-12-19): one marker, the game's own and untinted, one point for both hands and the zip (0.2.5-0.8.1 hid it while both hands held a web).
// The zip goes to it wherever it is: a ray or perch point is written into the wall target just before the zip-to-wall transition [not run].
// (0.2.3-0.2.4 tried per-hand rings of the HUD's own; dropped as too busy on screen.)
#include "aimed.h"
#include "settings.h"

#include "entity.h"
#include "log.h"
#include "rays.h"
#include "memory.h"
#include "scan.h"

#include <MinHook.h>
#include <Windows.h>
#include <cmath>
#include <cstring>
#include <vector>

namespace aimed {
    std::atomic<bool> g_airborne{ false };
    std::atomic<bool> g_marker{ false };
    std::atomic<bool> g_marker_zip{ false };

    namespace {
        constexpr uintptr_t kWallTargetCount = 0x12aac, kWallTargetRecord = 0x12864, kRecPos = 0xb4, kRecNormal = 0xcc;
        // The zip-to-wall gate (exe+97e93f..97e968) [RE 2026-12-20]: a record whose normal y (+0xd0) is above 0.85 (0.9 with flag bit 11; 0.71 when +0x115
        // is 0) is a floor and passes; anything steeper passes only with +0x115 set. +0x116 non-zero makes a floor also need exe+b82630(pos).
        constexpr uintptr_t kRecWallOk = 0x115, kRecCheckFloor = 0x116;
        constexpr float kOffMeters = 0.15f;

        constexpr uintptr_t kGatherRva = 0x99d740;
        constexpr unsigned char kGatherPrologue[] = { 0x48, 0x8b, 0xc4, 0x48, 0x89, 0x58, 0x18, 0x48, 0x89, 0x70, 0x20, 0x55, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57 };
        constexpr uintptr_t kZgHandle = 0x12b70, kZgTransform = 0x12b74, kZgPos = 0x12bb4, kZgPending = 0x12bc0, kZgClear = 0x12bc1;

        constexpr uintptr_t kZipGroundTransitionRva = 0x983470;
        constexpr unsigned char kZipGroundPrologue[] = { 0x48, 0x89, 0x5c, 0x24, 0x10, 0x55, 0x56, 0x41, 0x56, 0x48, 0x81, 0xec, 0x00, 0x01, 0x00, 0x00 };
        constexpr uintptr_t kZipWallTransitionRva = 0x982b70;
        constexpr uintptr_t kZipPressRva = 0x994010;            // the zip-to-point press check, called by slot 94 at exe+97f27f
        constexpr unsigned char kZipPressPrologue[] = { 0x48, 0x8b, 0xc4, 0x53, 0x55, 0x41, 0x57, 0x48, 0x81, 0xec, 0x80, 0x00, 0x00, 0x00 };
        constexpr uintptr_t kContextGlobalRva = 0x7a50b38;
        constexpr uintptr_t kManagerContext = 0x8e0, kManagerFlags154 = 0x154;

        // The mover: HeroMoverManager +0xdb4 is its handle in the weak-reference table (exe+7a44320, count exe+7a44340; 16-byte entries
        // {object, generation}); mover vtable exe+4f70168, airborne byte +0x6ee. From saltyb's Web Swing Controls v0.4.4 (MoverBinding.cpp), GPL-3.0.
        constexpr uintptr_t kMoverHandle = 0xdb4, kRefTableRva = 0x7a15260, kRefCountRva = 0x7a15280, kMoverVtable = 0x4f47348, kMoverAirborne = 0x6ee;

        using GatherFn = void(__fastcall*)(uintptr_t);
        using TransitionFn = bool(__fastcall*)(uintptr_t, uint32_t);
        using PressFn = bool(__fastcall*)(uintptr_t);
        GatherFn g_gather = nullptr;
        TransitionFn g_zip_ground = nullptr;

        constexpr uintptr_t kViewRecordsRva = 0x7a05d10, kViewMaskRva = 0x7a05d18, kViewForward = 0x20, kViewPosition = 0x30;
        constexpr float kRayBack = 0.3f;              // the point sits this far back along the ray, off the surface

        SRWLOCK g_point_lock = SRWLOCK_INIT;
        float g_point[3]{};
        bool g_have_point = false;
        // The ray past the wall test, one question at a time.
        struct RaySlot { float from[3]{}, to[3]{}, hit[3]{}, normal[3]{}; bool have = false, have_normal = false; ULONGLONG at = 0; };
        RaySlot g_ray;
        float g_ray_normal[3]{};                       // the surface normal of the ray point the marker shows (game thread)
        bool g_ray_normal_ok = false;
        bool g_ray_out = false;
        ULONGLONG g_ray_asked = 0;

        bool Camera(float pos[3], float fwd[3]) {
            uintptr_t records = 0; uint64_t mask = 0;
            if (!memory::Read(scan::FromRva(kViewRecordsRva), records) || !records || !memory::Read(scan::FromRva(kViewMaskRva), mask) || !(mask & 1)) return false;
            if (!memory::SafeRead(records + kViewPosition, pos, 12) || !memory::SafeRead(records + kViewForward, fwd, 12)) return false;
            const float len = std::sqrt(fwd[0] * fwd[0] + fwd[1] * fwd[1] + fwd[2] * fwd[2]);
            if (!(len > 1e-4f)) return false;
            for (int i = 0; i < 3; ++i) fwd[i] /= len;
            return true;
        }

        // Game thread: take the last answer, ask the next question (answered inside one of the game's own casts).
        // 0.9.8 log (2026-12-21): not one camera point all session (192 "none", 191 "wall target", 178 webs refused for no marker), where 0.9.5 had
        // many; the cause is [?] (the ray hook cut out of the chain by another script's hook at exe+2e67010 is one guess). Counted here, logged by Tick.
        std::atomic<unsigned> g_rays_asked{ 0 }, g_rays_answered{ 0 }, g_rays_hit{ 0 }, g_rays_lost{ 0 };

        void Ray(float reach) {
            const ULONGLONG now = GetTickCount64();
            float share = 1;
            RaySlot& r = g_ray;
            if (g_ray_out && rays::Answer(share)) {
                g_ray_out = false;
                r.have = share < 1;
                g_rays_answered.fetch_add(1);
                if (r.have) g_rays_hit.fetch_add(1);
                r.have_normal = false;
                if (r.have) {
                    const float d[3] = { r.to[0] - r.from[0], r.to[1] - r.from[1], r.to[2] - r.from[2] };
                    const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                    const float back = len > 1e-3f ? kRayBack / len : 0;
                    // The surface's own normal (hit +0x10, rays::Normal; 0.9.3): the zip lands on the wall facing it. 0.2.5-0.9.2 gave the zip a normal
                    // toward the camera, which matches the wall only when it is faced square on; at an angle Spider-Man reached the wall and dropped
                    // (maintainer, 2026-12-20). The point then sits kOffMeters off the surface along it, like the wall target.
                    float n[3];
                    rays::Normal(n);
                    const float nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                    if (std::isfinite(nl) && nl > 0.5f && nl < 1.5f) {
                        for (float& v : n) v /= nl;
                        if (n[0] * d[0] + n[1] * d[1] + n[2] * d[2] > 0) for (float& v : n) v = -v;   // facing back along the ray
                        std::memcpy(r.normal, n, 12);
                        r.have_normal = true;
                        for (int i = 0; i < 3; ++i) r.hit[i] = r.from[i] + d[i] * share + n[i] * kOffMeters;
                    } else {
                        for (int i = 0; i < 3; ++i) r.hit[i] = r.from[i] + d[i] * (share - back);
                    }
                }
                r.at = now;
            }
            if (g_ray_out && now - g_ray_asked > 500) { g_ray_out = false; g_rays_lost.fetch_add(1); }     // never answered: ask again
            if (g_ray_out) return;
            if (reach <= 41.0f) { r.have = false; return; }
            float pos[3], fwd[3];
            if (!Camera(pos, fwd)) { r.have = false; return; }
            constexpr float kSkip = 3.0f;              // start past Spider-Man (the camera sits behind him)
            for (int i = 0; i < 3; ++i) { r.from[i] = pos[i] + fwd[i] * kSkip; r.to[i] = pos[i] + fwd[i] * reach; }
            const float from[1][3] = { { r.from[0], r.from[1], r.from[2] } }, to[1][3] = { { r.to[0], r.to[1], r.to[2] } };
            rays::Ask(from, to, 1);
            g_rays_asked.fetch_add(1);
            g_ray_out = true;
            g_ray_asked = now;
        }

        std::atomic<int> g_zip_checks_air{ 0 };      // slot 94 evaluations while airborne (does the game check it mid-swing? logged by Tick)
        std::atomic<int> g_mode{ 0 };                // 0 empty, 1 ours, 2 the game's own target

        bool Ours(uintptr_t tt) {
            uint32_t handle = 0;
            return memory::Read(tt + kZgHandle, handle) && handle && handle == g_hero_handle.load();
        }

        void SetPoint(const float* p) {
            AcquireSRWLockExclusive(&g_point_lock);
            g_have_point = p != nullptr;
            if (p) std::memcpy(g_point, p, sizeof(g_point));
            ReleaseSRWLockExclusive(&g_point_lock);
        }

        // HeroTraversalTargeting's perch / point-launch target, as exe+99aa40 reads it for the aim manager (exe+904a69, next to the HeroPerchTargeting
        // lookup): valid byte +0x12b04, position +0x12af4 [RE 2026-12-19; not run: whether it is the perch the game's perch prompt shows].
        bool PerchPoint(uintptr_t tt, float pos[3]) {
            uint8_t valid = 0;
            if (!memory::Read(tt + 0x12b04, valid) || !valid || !memory::SafeRead(tt + 0x12af4, pos, 12)) return false;
            return std::isfinite(pos[0]) && std::isfinite(pos[1]) && std::isfinite(pos[2]) && (pos[0] != 0 || pos[1] != 0 || pos[2] != 0);
        }

        // The game's own targets (ledge, wall, perch) are found around Spider-Man from his movement and the stick, not the camera: taken first and
        // unchecked, they put the marker on things beside or behind him at the screen's edge (maintainer, 2026-12-20). Since 0.9.6 one counts only near
        // the screen centre (within kCenterDegrees of the camera's forward) and within Reach of the camera; otherwise the camera point is used.
        constexpr float kCenterDegrees = 12.0f;
        std::atomic<unsigned> g_off_center{ 0 };
        bool NearCenter(const float pos[3], float reach) {
            float cam[3], fwd[3];
            if (!Camera(cam, fwd)) return false;
            const float d[3] = { pos[0] - cam[0], pos[1] - cam[1], pos[2] - cam[2] };
            const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            if (!(len > 1e-3f) || len > reach) return false;
            static const float kCos = std::cos(kCenterDegrees * 3.14159265f / 180.0f);
            return (d[0] * fwd[0] + d[1] * fwd[1] + d[2] * fwd[2]) / len >= kCos;
        }

        void __fastcall GatherDetour(uintptr_t tt) {
            g_gather(tt);
            if (tt != g_tt.load()) return;
            g_airborne.store(ReadAirborne());
            const settings::S s = settings::Get();
            Ray(s.reach);
            uint32_t native_handle = 0;
            memory::Read(tt + kZgHandle, native_handle);
            float pos[3];
            if (native_handle && native_handle != g_hero_handle.load() && memory::SafeRead(tt + kZgPos, pos, sizeof(pos)) && !NearCenter(pos, s.reach)) {
                native_handle = 0;                                  // the game's ledge is off to the side or behind: ours below replaces it
                g_off_center.fetch_add(1);
            }
            if (native_handle) {
                // the game's own zip-to-point target (a ledge): the marker is the game's, the zip its own; webs still go there (0.2.0 gave no web)
                if (memory::SafeRead(tt + kZgPos, pos, sizeof(pos))) { SetPoint(pos); g_marker.store(true); }
                else { SetPoint(nullptr); g_marker.store(false); }
                g_mode.store(2); g_marker_zip.store(false);
                return;
            }
            const uint32_t hero = g_hero_handle.load();
            bool zip = false;
            if (!s.marker || !hero) { g_mode.store(0); g_marker.store(false); g_marker_zip.store(false); SetPoint(nullptr); return; }
            // Candidates: the wall target (takes the zip) first, then the perch target, then the ray; the first two only near the screen centre (NearCenter).
            float wall[3], perch[3];
            bool have_wall = WallPoint(tt, wall), have_perch = s.perches && PerchPoint(tt, perch);
            if (have_wall && !NearCenter(wall, s.reach)) { have_wall = false; g_off_center.fetch_add(1); }
            if (have_perch && !NearCenter(perch, s.reach)) { have_perch = false; g_off_center.fetch_add(1); }
            if (have_wall) {                                        // what the game's own wall targets hold in the zip gate's flags (to confirm their meaning)
                static uint16_t said_flags = 0xffff;
                uint8_t f[2]{};
                float ny = 0;
                if (memory::SafeRead(tt + kWallTargetRecord + kRecWallOk, f, 2) && memory::Read(tt + kWallTargetRecord + kRecNormal + 4, ny) && uint16_t(f[0] | f[1] << 8) != said_flags) {
                    said_flags = uint16_t(f[0] | f[1] << 8);
                    LOG("marker: the game's wall target has +0x115 %u, +0x116 %u (normal y %.2f)", f[0], f[1], ny);
                }
            }
            int mode = 0;
            if (have_wall) { std::memcpy(pos, wall, sizeof(pos)); zip = true; mode = 1; }
            else if (have_perch) { std::memcpy(pos, perch, sizeof(pos)); mode = 4; }
            else if (g_ray.have) { std::memcpy(pos, g_ray.hit, sizeof(pos)); mode = 3; g_ray_normal_ok = g_ray.have_normal; if (g_ray.have_normal) std::memcpy(g_ray_normal, g_ray.normal, 12); }
            else { g_mode.store(0); g_marker.store(false); g_marker_zip.store(false); SetPoint(nullptr); return; }
            // A marker only where something can go to it (maintainer, 2026-12-21; 0.9.8): a web needs Spider-Man in the air (no swing starts from standing)
            // and the point at least MINIMUM HEIGHT above him; a zip needs WALL ZIPS on. Neither: no marker. Spider-Man's position: entity transform +0x30.
            if (!s.zip) {
                float hero_pos[3];
                uintptr_t entity = entity::FromHandle(hero), transform_ptr = 0;
                const bool known = entity && memory::Read(entity, transform_ptr) && transform_ptr && memory::SafeRead(transform_ptr + 0x30, hero_pos, 12);
                const bool web_ok = g_airborne.load() && (!known || pos[1] >= hero_pos[1] + s.min_height);
                if (!web_ok) { g_mode.store(0); g_marker.store(false); g_marker_zip.store(false); SetPoint(nullptr); return; }
            }
            const float transform[16] = { 1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  pos[0], pos[1], pos[2], 1 };
            memory::Write(tt + kZgHandle, hero);
            memory::SafeWrite(tt + kZgTransform, transform, sizeof(transform));
            memory::SafeWrite(tt + kZgPos, pos, sizeof(pos));
            memory::Write(tt + kZgPending, uint8_t(0));
            memory::Write(tt + kZgClear, uint8_t(1));
            SetPoint(pos);
            g_mode.store(mode);
            g_marker_zip.store(zip);
            g_marker.store(true);
        }

        bool AimWallTarget(uintptr_t tt);

        bool __fastcall ZipGroundDetour(uintptr_t manager, uint32_t skip_press) {
            const uintptr_t tt = g_tt.load();
            if (!tt || !Ours(tt)) return g_zip_ground(manager, skip_press);
            uint32_t flags = 0;
            memory::Read(manager + kManagerFlags154, flags);
            if (flags & (1u << 21)) return false;                                   // the original's first gate
            uint32_t context = 0;
            memory::Read(scan::FromRva(kContextGlobalRva), context);
            memory::Write(manager + kManagerContext, context);                       // keeps the slot 4 marker coming from this source
            const bool airborne = g_airborne.load();
            if (airborne) g_zip_checks_air.fetch_add(1);
            // The game's own zip-to-point press (0.9.1, maintainer 2026-12-20): exe+98fd40(manager), the check slot 94 itself makes (kWebZipToObject1/2;
            // L2+R2 in the stock game, L1+R2 with Definitive Swinging's binding), so the zip follows whatever binding is in use. 0.2.0-0.9.0 used both
            // bumpers through the action lookup instead. skip_press (the caller already checked) is honoured as the original does.
            if (!g_marker.load() || !settings::Get().zip) return false;
            if (!skip_press) {
                bool pressed = false;
                __try { pressed = reinterpret_cast<PressFn>(FindCodeNear(kZipPressRva, kZipPressPrologue, sizeof(kZipPressPrologue)))(manager); } __except (EXCEPTION_EXECUTE_HANDLER) { pressed = false; }
                if (!pressed) return false;
            }
            if (!g_marker_zip.load() && !AimWallTarget(tt)) { LOG("zip: no marker point to put into the wall target"); return false; }
            const bool started = reinterpret_cast<TransitionFn>(scan::FromRva(kZipWallTransitionRva))(manager, 1);
            // A held press is asked about every frame, twice; a refused zip (a far camera point) logged 106 lines in one 0.9.1 run: once a second.
            static ULONGLONG said_refused = 0;
            if (started || GetTickCount64() - said_refused > 1000) {
                if (!started) said_refused = GetTickCount64();
                LOG("zip (%s): zip-to-wall transition %s", airborne ? "air" : "ground", started ? "STARTED" : "refused");
            }
            return started;
        }

        // A ray or perch point is not the wall target: write it there (position, a normal facing the camera, count 1) so the zip-to-wall transition, which
        // reads that record, goes to it. Which other fields of the record the zip reads is unknown [not run, 0.2.5].
        bool AimWallTarget(uintptr_t tt) {
            float p[3], c[3], f[3], n[3];
            if (!MarkerPoint(p) || !Camera(c, f)) return false;
            const bool surface = g_mode.load() == 3 && g_ray_normal_ok;
            if (surface) {
                std::memcpy(n, g_ray_normal, 12);
                for (int i = 0; i < 3; ++i) p[i] -= n[i] * kOffMeters;          // the record holds the surface point; WallPoint adds the offset back
            } else {                                                            // a perch point: no surface normal known, face the camera as before
                for (int i = 0; i < 3; ++i) n[i] = c[i] - p[i];
                const float len = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                if (!(len > 1e-3f)) return false;
                for (float& v : n) v /= len;
            }
            uint32_t count = 0;
            uint8_t old_flags[2]{};
            memory::Read(tt + kWallTargetCount, count);
            memory::SafeRead(tt + kWallTargetRecord + kRecWallOk, old_flags, 2);
            // Far zips (0.9.4, maintainer 2026-12-20: "having them match will be nice"): the record kept whatever +0x115/+0x116 the last real wall target
            // left, so a steep camera point zipped only after one (0.9.3 log: 6 started, 8 refused, all on points written with the record empty).
            const uint8_t flags[2] = { 1, 0 };
            const bool ok = memory::SafeWrite(tt + kWallTargetRecord + kRecPos, p, 12) && memory::SafeWrite(tt + kWallTargetRecord + kRecNormal, n, 12) &&
                            memory::SafeWrite(tt + kWallTargetRecord + kRecWallOk, flags, 2) && memory::Write(tt + kWallTargetCount, uint32_t(1));
            static ULONGLONG said = 0;                                                // asked every frame while the press is held: once a second
            if (GetTickCount64() - said > 1000) {
                said = GetTickCount64();
                LOG("zip: %s point (%.1f %.1f %.1f) written into the wall target, facing (%.2f %.2f %.2f) %s (it held %u, flags +0x115 %u +0x116 %u -> 1 0)",
                    surface ? "camera" : "perch", p[0], p[1], p[2], n[0], n[1], n[2], surface ? "= the surface" : "= toward the camera", count, old_flags[0], old_flags[1]);
            }
            return ok;
        }
        uintptr_t FindCodeNear(uintptr_t rva, const unsigned char* prologue, size_t n) {
            const uintptr_t base = scan::FromRva(rva);
            std::vector<unsigned char> buf(n);
            for (intptr_t d = 0; d <= 0x2000; ++d) {
                if (memory::SafeRead(base + d, buf.data(), n) && std::memcmp(buf.data(), prologue, n) == 0) return base + d;
                if (d > 0 && memory::SafeRead(base - d, buf.data(), n) && std::memcmp(buf.data(), prologue, n) == 0) return base - d;
            }
            return base;
        }
        bool HookAt(uintptr_t rva, const unsigned char* prologue, size_t n, void* detour, void** original, const char* what) {
            const uintptr_t at = FindCodeNear(rva, prologue, n);
            std::vector<unsigned char> actual(n);
            if (!memory::SafeRead(at, actual.data(), n) || std::memcmp(actual.data(), prologue, n) != 0) {
                LOG("hook: %s (exe+%llx) is not the expected code (another hook or another build)", what, (unsigned long long)rva);
                return false;
            }
            if (MH_CreateHook(reinterpret_cast<void*>(at), detour, original) != MH_OK || MH_EnableHook(reinterpret_cast<void*>(at)) != MH_OK) {
                LOG("hook: could not hook %s", what);
                return false;
            }
            return true;
        }
    }

    bool WallPoint(uintptr_t tt, float pos[3]) {
        uint32_t count = 0;
        float n[3];
        if (!memory::Read(tt + kWallTargetCount, count) || !count) return false;
        if (!memory::SafeRead(tt + kWallTargetRecord + kRecPos, pos, 12) || !memory::SafeRead(tt + kWallTargetRecord + kRecNormal, n, sizeof(n))) return false;
        for (int i = 0; i < 3; ++i) pos[i] += n[i] * kOffMeters;
        return true;
    }

    bool MarkerPoint(float pos[3]) {
        AcquireSRWLockShared(&g_point_lock);
        const bool have = g_have_point;
        if (have) std::memcpy(pos, g_point, sizeof(g_point));
        ReleaseSRWLockShared(&g_point_lock);
        return have;
    }

    bool WebTarget(float pos[3]) { return g_marker.load() && MarkerPoint(pos); }

    bool ReadAirborne() {
        const uintptr_t manager = g_mover_manager.load();
        uint32_t handle = 0, count = 0, generation = 0;
        uintptr_t table = 0, mover = 0, vtable = 0;
        uint8_t airborne = 0;
        if (!manager || !memory::Read(manager + kMoverHandle, handle) || !memory::Read(scan::FromRva(kRefTableRva), table) ||
            !memory::Read(scan::FromRva(kRefCountRva), count) || !table) return false;
        const uint32_t index = handle & 0xfffff;
        if (!(handle >> 20) || index >= count) return false;
        const uintptr_t entry = table + uintptr_t(index) * 16;
        if (!memory::Read(entry + 8, generation) || generation != (handle >> 20) || !memory::Read(entry, mover) || !mover ||
            !memory::Read(mover, vtable) || vtable != scan::FromRva(kMoverVtable) || !memory::Read(mover + kMoverAirborne, airborne)) return false;
        return airborne != 0;
    }

    namespace marker {
        bool Install() {
            // the transition first: a marker with no safe zip behind it is what probe 0.0.2 did; its press check must be the expected code too
            static uintptr_t zip_press_at = FindCodeNear(kZipPressRva, kZipPressPrologue, sizeof(kZipPressPrologue));
            unsigned char press[sizeof(kZipPressPrologue)]{};
            if (!memory::SafeRead(zip_press_at, press, sizeof(press)) || std::memcmp(press, kZipPressPrologue, sizeof(press)) != 0) {
                LOG("hook: the zip press check (exe+%llx) is not the expected code; marker and zip off", (unsigned long long)kZipPressRva);
                return false;
            }
            LOG("hook: zip press found at exe+%llx", (unsigned long long)(zip_press_at - scan::Game().base));
            if (!HookAt(kZipGroundTransitionRva, kZipGroundPrologue, sizeof(kZipGroundPrologue), reinterpret_cast<void*>(&ZipGroundDetour),
                        reinterpret_cast<void**>(&g_zip_ground), "zip-to-ground transition")) return false;
            if (!HookAt(kGatherRva, kGatherPrologue, sizeof(kGatherPrologue), reinterpret_cast<void*>(&GatherDetour),
                        reinterpret_cast<void**>(&g_gather), "GatherZipToGroundTarget")) return false;
            LOG("marker: rays %s", rays::Install() ? "ready (reach past the wall test)" : "NOT available (the wall test's 40 m only)");
            return true;
        }

        // Sampler thread, every 100 ms: one log line per change.
        void Tick() {
            static int last_mode = -1;
            static bool last_air = false;
            const int mode = g_mode.load();
            static ULONGLONG said_off = 0;                         // the game's targets passed over for being off-centre (0.9.6), every 5 s
            if (GetTickCount64() - said_off > 5000) {
                said_off = GetTickCount64();
                const unsigned asked = g_rays_asked.exchange(0), answered = g_rays_answered.exchange(0), hit = g_rays_hit.exchange(0), lost = g_rays_lost.exchange(0);
                if (asked) LOG("rays: last 5 s, %u asked, %u answered (%u hit something), %u never answered", asked, answered, hit, lost);
                if (const unsigned n = g_off_center.exchange(0)) LOG("marker: passed over %u of the game's targets off the screen centre or out of reach (last 5 s)", n);
            }
            if (mode != last_mode) { LOG("marker: %s", mode == 2 ? "the game's own zip target" : mode == 1 ? "wall target" : mode == 3 ? "camera point" : mode == 4 ? "perch target (webs only)" : "none"); last_mode = mode; }
            const bool air = g_airborne.load();
            if (air != last_air) {
                if (!air) LOG("air: landed (zip checks in the air since take-off: %d)", g_zip_checks_air.exchange(0));
                else { LOG("air: airborne"); g_zip_checks_air.store(0); }
                last_air = air;
            }
        }
    }
}

namespace aimed {
    namespace {
        SRWLOCK g_web_lock = SRWLOCK_INIT;
        float g_web[3]{};
        ULONGLONG g_web_at = 0;
    }
    void NoteWebPoint(const float p[3]) { AcquireSRWLockExclusive(&g_web_lock); std::memcpy(g_web, p, 12); g_web_at = GetTickCount64(); ReleaseSRWLockExclusive(&g_web_lock); }
    bool WebPoint(float p[3], ULONGLONG& at) { AcquireSRWLockShared(&g_web_lock); std::memcpy(p, g_web, 12); at = g_web_at; ReleaseSRWLockShared(&g_web_lock); return at != 0; }
}
