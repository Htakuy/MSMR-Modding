// Aimed Webs 1.0.0. Parts in aimed.h; runs on its own or beside Definitive Swinging.
// History: probes 0.0.1-0.0.3 (2026-12-19) found and verified the wall marker and the zip to it (internals 8.1c).
// Commands: lines in Documents\Marvel's Spider-Man Remastered\AimedWebs\command.txt (find | mark <text> | state). Log: scripts\AimedWebs.log.
#include "aimed.h"
#include "menu.h"
#include "settings.h"

#include "entity.h"
#include "log.h"
#include "memory.h"
#include "natives.h"
#include "scan.h"

#include <MinHook.h>
#include <Windows.h>
#include <ShlObj.h>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace aimed {
    std::atomic<uintptr_t> g_tt{ 0 };
    std::atomic<uintptr_t> g_mover_manager{ 0 };
    std::atomic<uint32_t> g_hero_handle{ 0 };
}

namespace {
    using namespace aimed;

    constexpr uintptr_t kTraversalTargetingVtable = 0x38b4fb8;   // Hero::HeroTraversalTargeting
    constexpr uintptr_t kMoverManagerVtable = 0x38b2c98;         // Hero::HeroMoverManager (Web Swing Controls v0.4.4, MoverBinding.cpp)

    uintptr_t g_hero = 0;
    std::string g_folder;

    uintptr_t Hero() {
        uint32_t handle = 0;
        if (!memory::Read(scan::FromRva(natives::kHeroSystemRva) + 0x1C, handle) || !handle) return 0;
        return entity::FromHandle(handle);
    }

    uintptr_t Vtable(uintptr_t object) { uintptr_t v = 0; memory::Read(object, v); return v ? v - scan::Game().base : 0; }

    // Components by vtable. A respawn or a load rebuilds the hero, so this runs again whenever a cached one stops matching.
    bool Find() {
        const uintptr_t hero = Hero();
        if (!hero) { g_tt.store(0); g_mover_manager.store(0); g_hero = 0; return false; }
        uintptr_t tt = 0, mover = 0;
        entity::ForEachComponent(hero, [&](const std::string& name, uintptr_t c) {
            const uintptr_t v = Vtable(c);
            LOG("comp: %s vtable=0x%llx", name.c_str(), (unsigned long long)v);
            if (v == kTraversalTargetingVtable) tt = c;
            if (v == kMoverManagerVtable) mover = c;
        });
        if (hero != g_hero || tt != g_tt.load() || mover != g_mover_manager.load())
            LOG("find: hero %llx, traversal targeting %llx, mover manager %llx", (unsigned long long)hero, (unsigned long long)tt, (unsigned long long)mover);
        g_hero_handle.store(entity::HandleOf(hero));
        g_mover_manager.store(mover);
        g_tt.store(tt);
        g_hero = hero;
        return tt != 0;
    }

    bool StillValid() {
        const uintptr_t tt = g_tt.load();
        return tt && g_hero == Hero() && Vtable(tt) == kTraversalTargetingVtable;
    }

    void Run(const std::string& line) {
        std::istringstream in(line);
        std::string c;
        in >> c;
        LOG("cmd: %s", line.c_str());
        if (c == "find") Find();
        else if (c == "mark") { std::string rest; std::getline(in, rest); LOG("MARK%s", rest.c_str()); }
        else if (c == "state") LOG("state: airborne %d, marker %d/%d", int(g_airborne.load()), int(g_marker.load()), int(g_marker_zip.load()));
        else LOG("cmd: find | mark <text> | state");
    }

    std::string ModuleDir() {
        HMODULE self = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&ModuleDir, &self);
        char path[MAX_PATH];
        GetModuleFileNameA(self, path, MAX_PATH);
        std::string s(path);
        return s.substr(0, s.find_last_of("\\/"));
    }

    void Main() {
        logging::Init(ModuleDir() + "\\AimedWebs.log");
        LOG("Aimed Webs 1.0.0 loaded");
        settings::Load();
        const settings::S s = settings::Get();
        LOG("settings: marker %d, reach %.0f m, perches %d, zip %d, webs %d, without a marker %s, web height %.0f m", int(s.marker), s.reach, int(s.perches),
            int(s.zip), int(s.webs), s.native_without_marker ? "the game's point" : "no web", s.min_height);
        const MH_STATUS init = MH_Initialize();
        if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) { LOG("MinHook would not start; disabled"); return; }
        const int ok = natives::ResolveAll();
        LOG("%d/%d natives at expected addresses", ok, int(natives::Count));
        if (!natives::Get(natives::ActorTable) || !natives::Get(natives::ActorCount)) { LOG("actor table not found (wrong game build?); disabled"); return; }
        const uint32_t menu_code = menu::Install();
        if (menu_code) LOG("menu: tab not registered (code %u)", menu_code);
        char documents[MAX_PATH]{};
        if (SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, 0, documents) != S_OK) { LOG("no Documents folder; disabled"); return; }
        g_folder = std::string(documents) + "\\Marvel's Spider-Man Remastered\\AimedWebs";
        SHCreateDirectoryExA(nullptr, g_folder.c_str(), nullptr);
        const std::string commands = g_folder + "\\command.txt";
        DeleteFileA(commands.c_str());

        // Hooked once Spider-Man has been in the world a few seconds: other scripts (Definitive Swinging among them) hook at start-up, and the
        // swing hook must sit on top of theirs (rule 12: two never go in at once).
        while (!Find()) Sleep(1000);
        Sleep(4000);
        if (!marker::Install()) { LOG("marker and zip NOT available; disabled"); return; }
        LOG("marker and zip ready");
        if (GetModuleHandleA("TrueSwing.dll")) LOG("Definitive Swinging (TrueSwing.dll) is loaded: it keeps the triggers, the hold and the hands; Aimed Webs aims");
        LOG("webs to marker %s", swing::Install() ? "ready" : "NOT available");
        LOG("ready. commands: %s", commands.c_str());

        ULONGLONG checked = 0;
        for (;;) {
            Sleep(100);
            if (!StillValid()) Find();
            marker::Tick();
            if (GetTickCount64() - checked < 250) continue;
            checked = GetTickCount64();
            if (GetFileAttributesA(commands.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
            std::vector<std::string> lines;
            {
                std::ifstream f(commands);
                std::string l;
                while (std::getline(f, l)) if (!l.empty()) lines.push_back(l);
            }
            DeleteFileA(commands.c_str());
            for (const auto& l : lines) Run(l);
        }
    }
}

BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }

extern "C" __declspec(dllexport) void script_enable() { std::thread(Main).detach(); }
