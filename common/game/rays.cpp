#include "rays.h"

#include "log.h"
#include "memory.h"
#include "scan.h"

#include <MinHook.h>
#include <Windows.h>
#include <intrin.h>
#include <atomic>
#include <cstdint>
#include <cstring>

// Source, build 4.0630.0.0, all from Ilya Mezerowsky's SpidyVR (GPL-3.0, src/native_rays.cpp): the physics query exe+2e67010(world, query, collector) is called by
// the game all the time; inside such a call, from one of two known callers and against the game's world ([exe+78939e8]), further rays can be cast with a copy of
// the game's own query: +0x14 the filter (its low 11 bits set to 0x410), +0x30 start, +0x40 displacement (w = 1), +0x50 its inverse. The collector (vtable
// exe+3d0a948) holds up to 16 hits of 0x90 bytes, each with the surface normal at +0x10 and the share of the ray at +0x20 (SpidyVR reads both).
namespace rays {
    namespace {
        constexpr uintptr_t kCastRva = 0x2e6b0a0, kWorldRva = 0x7864928, kCollectorRva = 0x3ce1b28, kWorkerQueryRva = 0x3ce1ba8, kCollectorStartRva = 0x6ae5a80;
        constexpr uintptr_t kWorkerReturnRva = 0x181c18e, kReturnRva = 0x181b461;
        constexpr uint32_t kMask = 0x410;

        using Cast = void (*)(void*, const void*, void*);
        Cast g_cast = nullptr;                                 // MinHook's trampoline; after a re-chain, the hook that cut ours out (see Heal)

        // Cut out by another script (Aimed Webs 0.9.8 beside Wall Slingshot, 2026-12-21: not one answer all session; loading Aimed Webs after the slingshots
        // fixed it) [verified]. Two DLLs hooking exe+2e67010 at once can both copy the original prologue: the later jump wins and the other hook is never
        // called. Heal notices that (questions asked for kQuiet ms, the hook never called once since it went in, and the entry no longer our jump) and
        // chains back in: our jump goes back at the entry, and our hook then calls the other script's instead of the original (the other's own trampoline
        // runs the original). Only a hook never called is touched: one called even once sat in a working chain, where the other's trampoline jumps to ours
        // and re-chaining would loop. (The game casts many times a frame, so a hook in the chain is called within moments; Aimed Webs asks at least every 0.5 s.)
        constexpr ULONGLONG kQuiet = 2000;
        constexpr unsigned kQuietAsks = 3;
        uintptr_t g_entry = 0;
        unsigned char g_ours[8]{};                             // the entry's first 8 bytes right after our hook went in
        std::atomic<unsigned> g_calls{ 0 }, g_asks{ 0 }, g_heals{ 0 };

        struct Question { float from[kMost][3], to[kMost][3]; int count; };
        SRWLOCK g_lock = SRWLOCK_INIT;
        Question g_question{};
        std::atomic<bool> g_asked{ false }, g_answered{ false };
        std::atomic<float> g_share{ 1 };
        float g_normal[3]{};                                   // the nearest hit's surface normal (under g_lock)

        // No C++ objects in these (SEH).
            float One(void* world, const void* native, const void* real_col, const float* from, const float* to, float* normal) {
            alignas(16) unsigned char query[0x70]{};
            std::memcpy(query, native, 0x30);
            uint32_t info = 0;
            std::memcpy(&info, query + 0x14, 4);
            info = (info & ~0x7ffu) | kMask;
            std::memcpy(query + 0x14, &info, 4);
            const float start[4] = { from[0], from[1], from[2], 0 }, delta[4] = { to[0] - from[0], to[1] - from[1], to[2] - from[2], 1 };
            float inverse[4];
            for (int i = 0; i < 4; ++i) inverse[i] = delta[i] != 0 ? 1.0f / delta[i] : 3.402823466e38f;
            std::memcpy(query + 0x30, start, 16);
            std::memcpy(query + 0x40, delta, 16);
            std::memcpy(query + 0x50, inverse, 16);
            alignas(16) unsigned char hits[16 * 0x90]{};
            alignas(16) unsigned char collector[0x50]{};
            const uintptr_t table = scan::FromRva(kCollectorRva), buffer = reinterpret_cast<uintptr_t>(hits);
            const uint32_t room = 16;
            std::memcpy(collector, real_col, 0x20);
            std::memcpy(collector + 0x38, &buffer, 8);
            std::memcpy(collector + 0x40, &room, 4);
            g_cast(world, query, collector);
            uint32_t count = 0;
            std::memcpy(&count, collector + 0xc, 4);
            float nearest = 1;
            for (uint32_t h = 0; h < count && h < room; ++h) {
                float share = 0;
                std::memcpy(&share, hits + h * 0x90 + 0x20, 4);
                if (share >= 0 && share < nearest) { nearest = share; std::memcpy(normal, hits + h * 0x90 + 0x10, 12); }
            }
            return nearest;
        }

         void Work(void* world, const void* native, const void* real_col, uintptr_t caller) {
            __try {
                const uintptr_t query = reinterpret_cast<uintptr_t>(native), at = reinterpret_cast<uintptr_t>(world);
                static bool logged_call = false;
                if (!logged_call) { logged_call = true; LOG("rays: first cast caller=exe+%llx world=%llx", (unsigned long long)caller, (unsigned long long)at); }
                if (caller != 0x1818b8a || *reinterpret_cast<const uintptr_t*>(query + 8) != *reinterpret_cast<const uintptr_t*>(at + 0x498)) return;
                if (!g_asked.exchange(false)) return;                 // one of the casting threads takes the question
                Question q;
                AcquireSRWLockShared(&g_lock);
                q = g_question;
                ReleaseSRWLockShared(&g_lock);
                float nearest = 1, normal[3] = { 0, 0, 0 };
                for (int i = 0; i < q.count && i < kMost; ++i) {
                    float n[3] = { 0, 0, 0 };
                    const float share = One(world, native, real_col, q.from[i], q.to[i], n);
                    if (share < nearest) { nearest = share; std::memcpy(normal, n, 12); }
                }
                AcquireSRWLockExclusive(&g_lock);
                std::memcpy(g_normal, normal, 12);
                ReleaseSRWLockExclusive(&g_lock);
                g_share = nearest;
                g_answered = true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }

        void CastHook(void* world, const void* query, void* collector) {
            g_calls.fetch_add(1, std::memory_order_relaxed);
            const uintptr_t caller = scan::Rva(reinterpret_cast<uintptr_t>(_ReturnAddress()));
            g_cast(world, query, collector);
            if (g_asked) Work(world, query, collector, caller);
        }
    }

    bool Install() {
        return false;
        const unsigned char bytes[] = { 0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18 };
        unsigned char actual[sizeof(bytes)]{};
        uintptr_t address = 0;
        const uintptr_t site = scan::FromRva(0x18173d1);
        for (intptr_t d = 0; d <= 0x2000; ++d) {
            for (intptr_t s : { d, -d }) {
                const uintptr_t p = site + s;
                unsigned char op = 0;
                int32_t rel = 0;
                if (memory::Read(p - 5, op) && op == 0xe8 && memory::Read(p - 4, rel)) {
                    const uintptr_t target = p + int64_t(rel);
                    if (memory::SafeRead(target, actual, sizeof(actual)) && std::memcmp(actual, bytes, sizeof(bytes)) == 0) {
                        address = target;
                        LOG("rays: resolved via call at exe+%llx -> exe+%llx", (unsigned long long)scan::Rva(p), (unsigned long long)scan::Rva(target));
                        break;
                    }
                }
            }
            if (address) break;
        }
        if (!memory::SafeRead(address, actual, sizeof(actual)) || (std::memcmp(actual, bytes, sizeof(bytes)) != 0 && actual[0] != 0xe9)) {
            LOG("rays: unexpected code at exe+%llx; no rays", (unsigned long long)kCastRva);
            return false;
        }
        void* at = reinterpret_cast<void*>(address);
        if (MH_CreateHook(at, reinterpret_cast<void*>(&CastHook), reinterpret_cast<void**>(&g_cast)) != MH_OK || MH_EnableHook(at) != MH_OK) return false;
        g_entry = address;
        memory::SafeRead(address, g_ours, sizeof(g_ours));
        return true;
    }

    namespace {
        // From Ask (the asking thread). The entry is 16-byte aligned, so its first 8 bytes are swapped in one locked write.
        void Heal() {
            static ULONGLONG since = 0;
            static unsigned calls_then = 0;
            const ULONGLONG now = GetTickCount64();
            g_asks.fetch_add(1, std::memory_order_relaxed);
            if (!since) { since = now; calls_then = g_calls.load(); g_asks = 0; return; }
            if (now - since < kQuiet) return;
            const unsigned calls = g_calls.load(), asks = g_asks.exchange(0);
            const bool quiet = calls == 0 && calls_then == 0 && asks >= kQuietAsks;
            since = now; calls_then = calls;
            if (!quiet || !g_entry || g_heals.load() >= 3 || (g_entry & 7)) return;
            unsigned char now_bytes[8]{};
            if (!memory::SafeRead(g_entry, now_bytes, 8) || std::memcmp(now_bytes, g_ours, 5) == 0 || now_bytes[0] != 0xe9 || g_ours[0] != 0xe9) {
                if (g_heals.load() == 0) { static bool said = false; if (!said) { said = true; LOG("rays: no casts reach the hook, but the entry is not another script's jump; left alone"); } }
                return;
            }
            int32_t rel = 0;
            std::memcpy(&rel, now_bytes + 1, 4);
            const uintptr_t other = g_entry + 5 + int64_t(rel);
            unsigned char patched[8];
            std::memcpy(patched, now_bytes, 8);
            std::memcpy(patched, g_ours, 5);
            DWORD old = 0;
            if (!VirtualProtect(reinterpret_cast<void*>(g_entry), 8, PAGE_EXECUTE_READWRITE, &old)) return;
            g_cast = reinterpret_cast<Cast>(other);            // set before the entry points at us again
            int64_t want = 0, expect = 0;
            std::memcpy(&want, patched, 8);
            std::memcpy(&expect, now_bytes, 8);
            const bool swapped = _InterlockedCompareExchange64(reinterpret_cast<volatile int64_t*>(g_entry), want, expect) == expect;
            VirtualProtect(reinterpret_cast<void*>(g_entry), 8, old, &old);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(g_entry), 8);
            g_heals.fetch_add(1);
            LOG("rays: another script's hook at exe+%llx had cut this one out (%u questions in %llu ms, no casts): chained back in ahead of it (%s)",
                (unsigned long long)kCastRva, asks, (unsigned long long)kQuiet, swapped ? "done" : "the entry changed meanwhile; not done");
        }
    }

    void Ask(const float (*from)[3], const float (*to)[3], int count) {
        AcquireSRWLockExclusive(&g_lock);
        g_question.count = count < kMost ? count : kMost;
        std::memcpy(g_question.from, from, sizeof(float) * 3 * g_question.count);
        std::memcpy(g_question.to, to, sizeof(float) * 3 * g_question.count);
        ReleaseSRWLockExclusive(&g_lock);
        g_asked = true;
        Heal();
    }

    bool Answer(float& share) {
        if (!g_answered.exchange(false)) return false;
        share = g_share;
        return true;
    }

    void Normal(float normal[3]) {
        AcquireSRWLockShared(&g_lock);
        std::memcpy(normal, g_normal, 12);
        ReleaseSRWLockShared(&g_lock);
    }
}
