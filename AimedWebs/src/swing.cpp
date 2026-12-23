// swing.cpp: in the air, a web goes to the marker point.
//
// The swing anchor comes from the game's SwingPointHunter: its update fills up to 16 candidates, SwingPointSubmit (exe+871f60) turns the selected one into
// the swing. This hook replaces the bank with one candidate at the marker point first [verified 2026-12-19 in 0.1.0: the swing goes there].
// Hunter layout from saltyb's Web Swing Controls v0.4.4 (ManualWebRuntime.cpp), GPL-3.0: origin +0xe8b0, actor right +0xe880, selected valid +0xea18,
// bank +0xea1c (16 x 0x60), count +0xf01c, pending +0xf020; candidate pivot +0x24, alternate hand point +0x3c, score +0x58, valid +0x5c, uses alternate +0x5d,
// rejected +0x5e. The other bytes of a candidate are not known, so a real candidate is the template.
// The hand is not ours (0.9.0: Aimed Webs only aims): the game, or a swing mod hooked under ours (this hook goes in later, so it runs first), picks it.
// Without a marker point (FALLBACK): no web, or the game's own candidates untouched. 0.2.2-0.8.1 also forced the hand and kept webs; removed.
#include "aimed.h"
#include "settings.h"

#include "log.h"
#include "memory.h"
#include "scan.h"

#include <MinHook.h>
#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace aimed::swing {
    namespace {
        using SubmitFn = bool(__fastcall*)(void*, void*, void*, void*);
        using AggregateFn = void(__fastcall*)(void*);
        SubmitFn g_submit = nullptr;
        constexpr uintptr_t kSubmitRva = 0x876230, kAggregateRva = 0x879230, kHunterVtable = 0x38833f0;
        constexpr unsigned char kSubmitPrologue[] = { 0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57 };
        constexpr uintptr_t kActorRight = 0xe880, kOrigin = 0xe8b0, kSelectedRecord = 0xe9bc, kSelectedValid = 0xea18, kBank = 0xea1c, kCount = 0xf01c, kPending = 0xf020;
        constexpr uintptr_t kStride = 0x60, kPivot = 0x24, kAltHand = 0x3c, kScore = 0x58, kValid = 0x5c, kUsesAlt = 0x5d, kRejected = 0x5e;
        constexpr uint32_t kMaxCandidates = 16;

        bool SemanticRight(const float right[3], float& rx, float& rz) {      // x and z of the actor-right row negated
            rx = -right[0]; rz = -right[2];
            const float len = std::sqrt(rx * rx + rz * rz);
            if (!(len > 1e-4f)) return false;
            rx /= len; rz /= len;
            return true;
        }

        bool NoWeb(uintptr_t hunter, void* hunter_object, void* origin_out, void* pivot_out, void* visible_out, const char* why) {
            memory::Write(hunter + kCount, uint32_t(0));
            memory::Write(hunter + kSelectedValid, uint8_t(0));
            static ULONGLONG said = 0;
            if (GetTickCount64() - said > 1000) { said = GetTickCount64(); LOG("web: %s; no web", why); }
            return g_submit(hunter_object, origin_out, pivot_out, visible_out);
        }

        unsigned char g_template[kStride]{};
        bool g_have_template = false;

        // Keep the best valid candidate the game found as the template (its unknown bytes belong to a real anchor).
        void TakeTemplate(uintptr_t hunter, uint32_t count) {
            int best = -1;
            float best_score = -1e30f;
            for (uint32_t i = 0; i < count && i < kMaxCandidates; ++i) {
                const uintptr_t r = hunter + kBank + i * kStride;
                uint8_t valid = 0, rejected = 0;
                float score = 0;
                if (!memory::Read(r + kValid, valid) || !memory::Read(r + kRejected, rejected) || !memory::Read(r + kScore, score)) return;
                if (valid && !rejected && std::isfinite(score) && score > best_score) { best = int(i); best_score = score; }
            }
            if (best >= 0 && memory::SafeRead(hunter + kBank + best * kStride, g_template, kStride)) g_have_template = true;
        }

        bool __fastcall SubmitDetour(void* hunter_object, void* origin_out, void* pivot_out, void* visible_out) {
            const uintptr_t hunter = reinterpret_cast<uintptr_t>(hunter_object);
            const settings::S s = settings::Get();
            uintptr_t vtable = 0;
            const uintptr_t tt = g_tt.load();
            if (!tt || !memory::Read(hunter, vtable)) return g_submit(hunter_object, origin_out, pivot_out, visible_out);
            const uintptr_t vrva = vtable - scan::Game().base;
            static uintptr_t logged_vrva = 0;
            if (vrva != logged_vrva) { logged_vrva = vrva; LOG("swing: hunter vtable=0x%llx", (unsigned long long)vrva); }
            if (vrva < 0x3883000 || vrva > 0x3883800) return g_submit(hunter_object, origin_out, pivot_out, visible_out);
            float origin[3]{}, right[3]{};
            if (!memory::SafeRead(hunter + kOrigin, origin, sizeof(origin)) || !memory::SafeRead(hunter + kActorRight, right, sizeof(right)))
                return g_submit(hunter_object, origin_out, pivot_out, visible_out);
            // AIM MARKER off: webs are the game's whatever the other rows say (0.9.2; it gave no web at all with WITH NO MARKER = NO WEB)
            if (!s.webs || !s.marker || !g_airborne.load()) return g_submit(hunter_object, origin_out, pivot_out, visible_out);

            uint8_t pending = 0;
            if (memory::Read(hunter + kPending, pending) && pending) {
                __try { reinterpret_cast<AggregateFn>(scan::FromRva(kAggregateRva))(hunter_object); } __except (EXCEPTION_EXECUTE_HANDLER) {}
                memory::Write(hunter + kPending, uint8_t(0));
            }
            uint32_t count = 0;
            float point[3]{}, rx = 0, rz = 0;
            if (!memory::Read(hunter + kCount, count) || count > kMaxCandidates || !SemanticRight(right, rx, rz)) return g_submit(hunter_object, origin_out, pivot_out, visible_out);
            TakeTemplate(hunter, count);
            if (!(WebTarget(point) && point[1] >= origin[1] + s.min_height)) {
                if (!s.native_without_marker) return NoWeb(hunter, hunter_object, origin_out, pivot_out, visible_out, "no marker point (or too low)");
                return g_submit(hunter_object, origin_out, pivot_out, visible_out);   // the game's own point
            }
            const float side = (point[0] - origin[0]) * rx + (point[2] - origin[2]) * rz;
            NoteWebPoint(point);

            unsigned char record[kStride]{};
            if (g_have_template) std::memcpy(record, g_template, kStride);
            const float score = 1000.0f;
            std::memcpy(record + kPivot, point, 12);
            std::memcpy(record + kAltHand, point, 12);
            std::memcpy(record + kScore, &score, 4);
            record[kValid] = 1;
            record[kUsesAlt] = 0;                                                  // the pivot's side is the hand's side
            record[kRejected] = 0;
            memory::SafeWrite(hunter + kBank, record, kStride);
            memory::Write(hunter + kCount, uint32_t(1));
            // Submit swings on the SELECTED record (+0xe9bc, valid +0xea18), which the aggregate copies from the bank; writing only the bank left the
            // game's own earlier choice there, 10-60 m from the marker (0.2.1 "anchor:" lines, 2026-12-19).
            memory::SafeWrite(hunter + kSelectedRecord, record, kStride);
            memory::Write(hunter + kSelectedValid, uint8_t(1));
            memory::Write(hunter + kPending, uint8_t(0));
            static ULONGLONG said = 0;
            static bool said_result = false;
            const bool result = g_submit(hunter_object, origin_out, pivot_out, visible_out);
            // Where the web really goes: the pivot Submit hands back (after any swing mod's hook under ours) against the marker
            // (0.9.3; the maintainer asked whether webs land exactly on it). The out pointer's layout is [?]: a vec3 first is assumed and logged as read.
            float pivot[3]{};
            const bool have_pivot = result && pivot_out && memory::SafeRead(reinterpret_cast<uintptr_t>(pivot_out), pivot, 12) && std::isfinite(pivot[0]);
            const float off = have_pivot ? std::sqrt((pivot[0] - point[0]) * (pivot[0] - point[0]) + (pivot[1] - point[1]) * (pivot[1] - point[1]) + (pivot[2] - point[2]) * (pivot[2] - point[2])) : -1.0f;
            if (result != said_result || GetTickCount64() - said > 500) LOG("web: marker (%.1f %.1f %.1f), %.1f m %s of and %.1f m %s Spider-Man, template %s -> %s; pivot out (%.1f %.1f %.1f), %.2f m from the marker",
                point[0], point[1], point[2], std::fabs(side), side < 0 ? "left" : "right", std::fabs(point[1] - origin[1]), point[1] >= origin[1] ? "above" : "below", g_have_template ? "a game candidate" : "NONE (zeros)", result ? "swing" : "refused",
                pivot[0], pivot[1], pivot[2], off);
            said = GetTickCount64();
            said_result = result;
            return result;
        }
    }

    bool Install() {
                uintptr_t at = scan::FromRva(kSubmitRva);
        unsigned char probe[sizeof(kSubmitPrologue)]{};
        for (intptr_t d = 0; d <= 0x2000; ++d) {
            if (memory::SafeRead(at + d, probe, sizeof(probe)) && std::memcmp(probe, kSubmitPrologue, sizeof(probe)) == 0) { at = at + d; break; }
            if (d > 0 && memory::SafeRead(at - d, probe, sizeof(probe)) && std::memcmp(probe, kSubmitPrologue, sizeof(probe)) == 0) { at = at - d; break; }
        }
        unsigned char actual[sizeof(kSubmitPrologue)]{};
        if (!memory::SafeRead(at, actual, sizeof(actual))) return false;
        const bool original = std::memcmp(actual, kSubmitPrologue, sizeof(actual)) == 0;
        if (!original && actual[0] != 0xe9) { LOG("hook: SwingPointSubmit (exe+%llx) is not the expected code; webs to marker off", (unsigned long long)kSubmitRva); return false; }
        if (MH_CreateHook(reinterpret_cast<void*>(at), reinterpret_cast<void*>(&SubmitDetour), reinterpret_cast<void**>(&g_submit)) != MH_OK ||
            MH_EnableHook(reinterpret_cast<void*>(at)) != MH_OK) { LOG("hook: could not hook SwingPointSubmit; webs to marker off"); return false; }
        LOG("hook: SwingPointSubmit hooked (%s)", original ? "unchanged code" : "on top of another mod's hook (Definitive Swinging?): ours runs first");
        return true;
    }
}
