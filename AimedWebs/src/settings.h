// settings.h: Aimed Webs' menu rows (MODS > AIMED WEBS). Each row is a list of choices; the chosen index is saved to
// <Documents>\Marvel's Spider-Man Remastered\AimedWebs\AimedWebs.ini, section [menu].
#pragma once

namespace settings {
    // The menu (maintainer 2026-12-20, 0.9.5): AIMING, REACH, FALLBACK, MINIMUM HEIGHT; WALL ZIPS added 2026-12-21 (0.9.7). Perch points and webs to the
    // marker are always on.
    enum Row { kMarker, kZip, kReach, kNoMarker, kHeight, kRowCount };

    struct RowDef {
        const char* key;               // ini key
        const char* title;             // menu title (upper case)
        const char* help;
        const char* const* labels;
        int count;
        int def;                       // default choice
    };
    const RowDef& Def(int row);
    int Choice(int row);
    void SetChoice(int row, int choice);   // saves the ini
    void Load();

    struct S {
        bool marker = true, perches = true, zip = true, webs = true, native_without_marker = false;
        float reach = 150.0f;          // web points farther than the wall test (metres); 40 = the wall test only
        float min_height = -1000.0f;   // a web point must be this far above Spider-Man (metres); ANY by default (maintainer 2026-12-19)
    };
    S Get();                           // thread safe copy
}
