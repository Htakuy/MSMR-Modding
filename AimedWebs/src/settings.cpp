#include "settings.h"

#include "log.h"

#include <Windows.h>
#include <ShlObj.h>
#include <cstdio>
#include <mutex>
#include <string>

namespace settings {
    namespace {
        const char* const kOffOn[] = { "OFF", "ON" };
        const char* const kWithout[] = { "NO FALLBACK", "GAME" };
        const char* const kHeights[] = { "ANY", "1 M ABOVE", "3 M ABOVE", "6 M ABOVE" };
        const float kHeightV[] = { -1000.0f, 1.0f, 3.0f, 6.0f };
        const char* const kReaches[] = { "40 M", "60 M", "100 M", "150 M" };
        const float kReachV[] = { 40.0f, 60.0f, 100.0f, 150.0f };

        // Five rows (maintainer 2026-12-20, 0.9.5; WALL ZIPS 2026-12-21, 0.9.7). Each help names what every choice does: the menu shows one help per row, whatever the choice.
        // No button names (rule 6). The ini keys are those of 0.2-0.9.4.
        const RowDef kRows[kRowCount] = {
            { "marker", "AIMING",
              "ON: a marker shows the point you are aiming at, and webs and zips go there. OFF: webs and zips are the game's own; the rows below do nothing.",
              kOffOn, 2, 1 },
            { "zip", "WALL ZIPS",
              "ON: the zip-to-point press zips Spider-Man to the marker, landing on the surface there. OFF: that press does nothing at the marker; "
              "the game's own ledge zips still work, webs still go to the marker, and the marker shows only in the air, where a web can go to it.",
              kOffOn, 2, 1 },
            { "reach", "REACH",
              "How far away the marker can land. Within 40 m it sits on walls and roofs the game finds; past that it goes where the camera points.",
              kReaches, 4, 2 },
            { "no_marker", "FALLBACK",
              "What a web does in the air when no marker is showing. NO FALLBACK: nothing fires, so every web goes where you aim. GAME: the game picks a point, as usual.",
              kWithout, 2, 0 },
            { "height", "MINIMUM HEIGHT",
              "How far above Spider-Man the marker must be to take a web. ANY: points level with or below Spider-Man work too. A marker lower than the limit still takes a zip.",
              kHeights, 4, 0 },
        };

        int g_choice[kRowCount];
        bool g_init = false;
        std::mutex g_lock;

        void Init() {
            if (g_init) return;
            g_init = true;
            for (int i = 0; i < kRowCount; i++) g_choice[i] = kRows[i].def;
        }

        std::string IniPath() {
            char docs[MAX_PATH] = {};
            if (!SUCCEEDED(SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, SHGFP_TYPE_CURRENT, docs)) || !docs[0]) return "";
            return std::string(docs) + "\\Marvel's Spider-Man Remastered\\AimedWebs\\AimedWebs.ini";
        }

        void Save(int row) {
            const std::string path = IniPath();
            if (path.empty()) return;
            CreateDirectoryA(path.substr(0, path.find_last_of('\\')).c_str(), nullptr);
            char v[16];
            snprintf(v, sizeof(v), "%d", g_choice[row]);
            WritePrivateProfileStringA("menu", kRows[row].key, v, path.c_str());
        }

    }

    const RowDef& Def(int row) { return kRows[row]; }
    int Choice(int row) { std::lock_guard<std::mutex> g(g_lock); Init(); return g_choice[row]; }

    void SetChoice(int row, int choice) {
        std::lock_guard<std::mutex> g(g_lock);
        Init();
        if (row < 0 || row >= kRowCount || choice < 0 || choice >= kRows[row].count) return;
        g_choice[row] = choice;
        Save(row);
        LOG("settings: %s -> %s", kRows[row].title, kRows[row].labels[choice]);
    }

    void Load() {
        std::lock_guard<std::mutex> g(g_lock);
        Init();
        const std::string path = IniPath();
        if (path.empty() || GetFileAttributesA(path.c_str()) == INVALID_FILE_ATTRIBUTES) return;
        for (int i = 0; i < kRowCount; i++) {
            const int v = (int)GetPrivateProfileIntA("menu", kRows[i].key, kRows[i].def, path.c_str());
            g_choice[i] = (v >= 0 && v < kRows[i].count) ? v : kRows[i].def;
        }
    }

    S Get() {
        std::lock_guard<std::mutex> g(g_lock);
        Init();
        S s;
        s.marker = g_choice[kMarker] != 0;
        s.zip = g_choice[kZip] != 0;
        s.webs = s.perches = true;                         // no rows since 0.9.5: always on
        s.reach = kReachV[g_choice[kReach]];
        s.native_without_marker = g_choice[kNoMarker] != 0;
        s.min_height = kHeightV[g_choice[kHeight]];
        return s;
    }
}
