// Wall-Running Unlocked: wall runs in every direction, steered relative to the camera (wallrun.cpp, with the animations swapped by clips.cpp), and a wall slide on
// the dodge button (slide.cpp). Each has a switch in MODS > WALL-RUNNING UNLOCKED. Spider-Man.exe 4.0630.0.0 only. Log: scripts\WallRunningUnlocked.log.
#include "camerahold.h"
#include "charge.h"
#include "menu.h"
#include "settings.h"
#include "slide.h"
#include "wallrun.h"

#include "actions.h"

#include "entity.h"
#include "gamethread.h"
#include "log.h"
#include "memory.h"
#include "natives.h"
#include "scan.h"

#include <MinHook.h>
#include <Windows.h>
#include <string>
#include <thread>

namespace {
    std::string ModuleDir() {
        HMODULE self = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&ModuleDir, &self);
        char path[MAX_PATH];
        GetModuleFileNameA(self, path, MAX_PATH);
        std::string s(path);
        return s.substr(0, s.find_last_of("\\/"));
    }

    bool HeroThere() {
        uint32_t handle = 0;
        return memory::Read(scan::FromRva(natives::kHeroSystemRva) + 0x1C, handle) && handle && entity::FromHandle(handle);
    }

    void Main() {
        logging::Init(ModuleDir() + "\\WallRunningUnlocked.log");
        LOG("Wall-Running Unlocked 1.0.1 loaded");
        settings::Load();
        const MH_STATUS init = MH_Initialize();
        if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) { LOG("MinHook would not start; disabled"); return; }
        const int found = natives::ResolveAll();
        LOG("%d/%d game addresses as expected", found, int(natives::Count));
        const bool actors = natives::Get(natives::ActorTable) && natives::Get(natives::ActorCount);
        const bool running = actors && wallrun::Install();
        LOG("wall run %s", running ? "ready" : "NOT available (unexpected code)");
        const bool sliding = running && slide::Install();
        LOG("wall slide %s", sliding ? "ready" : "NOT available (unexpected code)");
        const uint32_t code = menu::Install();
        if (code) LOG("menu: not added (error %u); the ini file still works", code);
        bool in_world = !running;        // nothing more to hook without the wall run
        ULONGLONG connected_at = 0;
        for (;;) {
            const settings::S s = settings::Get();
            wallrun::SetFree(s.wall_run);
            wallrun::SetSlideRate(s.slide_rate);
            slide::SetEnabled(s.wall_slide);
            charge::Set(s.charge && sliding, s.charge_power, s.charge_seconds);
            charge::Tick();
            // hooked once Spider-Man is in the world: by then every other script has put its own hooks in, and two never go in at once
            if (!in_world && HeroThere()) {
                in_world = true;
                LOG("steering %s", wallrun::InstallStick() ? "ready" : "NOT available (unexpected code); wall running will not follow the stick");
                if (sliding) {
                    LOG("input %s", slide::Connect() ? "connected" : "NOT available (unexpected code); no wall slide");
                    connected_at = GetTickCount64();
                    LOG("game thread %s", gamethread::Install() ? "hooked" : "NOT hooked; no rumble while charging");
                }
                LOG("camera hold %s", camerahold::Install() ? "ready" : "NOT available (unexpected code)");
            }
            // the game asks about its actions every frame: say whether those questions reach this mod
            if (connected_at && GetTickCount64() - connected_at > 5000) {
                connected_at = 0;
                if (actions::Questions()) LOG("input: the game's questions are arriving");
                else LOG("input: nothing arrives (another script's hook took this one's place); no wall slide this session");
            }
            Sleep(30);
        }
    }
}

BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }

extern "C" __declspec(dllexport) void script_enable() { std::thread(Main).detach(); }
