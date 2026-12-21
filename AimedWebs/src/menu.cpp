#include "menu.h"

#include "log.h"
#include "settings.h"

#include "../../common/modmenu/modmenu.h"

// The AIMED WEBS tab of the shared mod menu. One row per settings::Row; a choice is saved to the ini at once.
namespace menu {
namespace {
    bool Valid(int id) { return id >= 0 && id < settings::kRowCount; }
    int Rows(void*, int* ids, int max) {
        int n = 0;
        for (int i = 0; i < settings::kRowCount && n < max; i++) ids[n++] = i;
        return n;
    }
    void Row(void*, int id, modmenu::Row* out) {
        *out = {};
        if (!Valid(id)) { out->title = ""; out->heading = 1; return; }
        const settings::RowDef& d = settings::Def(id);
        out->title = d.title;
        if (!d.labels) { out->heading = 1; return; }   // a section heading
        out->help = d.help;
        out->choices = d.labels;
        out->choice_count = d.count;
    }
    int Value(void*, int id) { return Valid(id) ? settings::Choice(id) : 0; }
    int Default(void*, int id) { return Valid(id) ? settings::Def(id).def : 0; }
    void Set(void*, int id, int choice) { settings::SetChoice(id, choice); }
    void Reset(void*, int id) { if (Valid(id) && settings::Def(id).labels) Set(nullptr, id, settings::Def(id).def); }
    void ResetAll(void*) { for (int i = 0; i < settings::kRowCount; i++) if (settings::Def(i).labels) settings::SetChoice(i, settings::Def(i).def); }
    int TakeRebuild(void*) { return 0; }
    void Closed(void*) {}
    void LogLine(const char* line) { LOG("%s", line); }
}

    uint32_t Install() {
        modmenu::Mod mod{};
        mod.size = sizeof(mod);
        mod.name = "AIMED WEBS";
        mod.rows = &Rows;
        mod.row = &Row;
        mod.value = &Value;
        mod.default_choice = &Default;
        mod.set = &Set;
        mod.reset = &Reset;
        mod.reset_all = &ResetAll;
        mod.take_rebuild = &TakeRebuild;
        mod.closed = &Closed;
        const uint32_t code = modmenu::Register(mod, &LogLine);
        if (!code) LOG("menu: AIMED WEBS tab registered");
        return code;
    }
}
