/* test_menu_saved_games.c - the Load Saved Game screen (menu/screens/saved_games.c, issues #2968, #2962 and #3468): the
 * list and the map pane of 1.29.2's page, the automatic saves first and named so, the newest save of all selected as the
 * screen opens, a last row that tells of the saves another version of the game made, and below the list Delete and the
 * pop-up of how often a solo game saves itself. What a list row loads and deletes is in test_menu_fdf.c and
 * test_menu_list_activation.c. */
#include <string.h>

#include "test.h"
#include "../menu/menu_local.h"
#include "../menu/menu_screen.h"

void test_glue_setup(void);
void test_glue_tick(uint32_t msec);
extern char captured_command[8192];

#define MSV_KEY_ESCAPE 27 // the menu's key codes (client/keys.h)
#define MSV_KEY_DOWN 141 // the down arrow
#define MSV_MAP "Maps\\SlotList-forces.w3m" // a map among the fixtures, which every save is of but those named below

/* The saves folder of a test and its sv_autosave. */
static struct {
    cstring_t names; /* newest first, as the engine lists them, a '/' between two */
    char autosave[16], deleted[64];
    uint32_t loads;
    cstring_t (*cvar)(cstring_t, cstring_t);
} msv;

/* What the list drew last: the bars behind selected rows, the first one's place, and the picked name's text. */
static struct { uint32_t bars; rect_t bar, text; color32_t color; } msv_seen;

static uint32_t msv_list(string_t out, uint32_t size) {
    uint32_t count = 0, used = 0;
    for (cstring_t name = msv.names; *name;) {
        size_t const length = strcspn(name, "/");
        if (length != strlen(msv.deleted) || strncmp(name, msv.deleted, length)) {
            T_ASSERT(used + length + 2 <= size);
            memcpy(out + used, name, length);
            used += (uint32_t)length;
            out[used++] = '\0';
            count++;
        }
        name += length + (name[length] == '/');
    }
    out[used] = '\0';
    return count;
}

/* A save named "old..." is another version's, one named "torn..." a damaged file. */
static bool msv_foreign(cstring_t name) { return !strncmp(name, "old", 3); }

/* One named "away..." is of a map that is not on this computer, one named "frozen..." of a campaign map of the Frozen
 * Throne, which Reign of Chaos does not mount. */
static bool msv_map(cstring_t name, string_t out, uint32_t size) {
    if (msv_foreign(name) || !strncmp(name, "torn", 4)) return false;
    snprintf(out, size, "%s", !strncmp(name, "away", 4) ? "Maps\\Download\\Not Here.w3x" :
             !strncmp(name, "frozen", 6) ? "Maps\\FrozenThrone\\Campaign\\NightElfX01.w3x" : MSV_MAP);
    return true;
}
static bool msv_delete(cstring_t name) { snprintf(msv.deleted, sizeof(msv.deleted), "%s", name); return true; }
static void msv_load(cstring_t name) { (void)name; msv.loads++; }
static cstring_t msv_cvar(cstring_t name, cstring_t fallback) {
    return !strcmp(name, "sv_autosave") ? msv.autosave : msv.cvar(name, fallback);
}
static void msv_cvar_set(cstring_t name, cstring_t value) {
    if (!strcmp(name, "sv_autosave")) snprintf(msv.autosave, sizeof(msv.autosave), "%s", value);
}

static frameDef_t *msv_frame(cstring_t name) { return UI_FindChildFrame(UI_FindFrame("LoadSavedGameScreen"), name); }
static cstring_t msv_text(cstring_t name) { return msv_frame(name)->Text; }
static bool msv_enabled(cstring_t name) { return !msv_frame(name)->disabled; }
static cstring_t msv_title(void) { return UI_PopupTitleTextFrame(msv_frame("SavedGamesAutosaveMenu"))->Text; }

/* The question before a save is deleted is on the screen. */
static bool msv_asked(void) {
    frameDef_t const *modal = UI_FindFrame("SavedGameDeleteModal");
    return modal && !modal->hidden;
}

static void msv_go(cstring_t command) {
    Cmd_ExecuteString(command);
    test_glue_tick(667);
    test_glue_tick(1000);
}

/* Opens the screen on the saves `names` and returns its list. */
static uiMapListState_t const *msv_open(cstring_t names, cstring_t autosave) {
    frameDef_t const *list;
    memset(&msv, 0, sizeof(msv));
    test_glue_setup();
    msv.names = names, msv.cvar = mi.Cvar_String;
    snprintf(msv.autosave, sizeof(msv.autosave), "%s", autosave);
    mi.ListSaves = msv_list, mi.GetSaveMap = msv_map, mi.SaveIsForeign = msv_foreign, mi.DeleteSave = msv_delete;
    mi.LoadSavedGame = msv_load, mi.Cvar_String = msv_cvar, mi.Cvar_Set = msv_cvar_set;
    msv_go("menu_game");
    msv_go("menu_single_player_saved_games");
    T_ASSERT(UI_GetCurrentScreen() == &savedGamesScreen);
    T_NOT_NULL(list = msv_frame("MapListBox"));
    T_NOT_NULL(list->MapListControl.State);
    return list->MapListControl.State;
}

static void msv_close(menuImport_t const *saved) {
    Cmd_ExecuteString("menu_ingame");
    mi = *saved;
}

TEST(menu_saved_games, automatic_saves_stand_first_and_the_newest_of_all_is_selected) {
    menuImport_t saved = mi;
    uiMapListState_t const *rows = msv_open("Human02_2026-12-26_14-35-12/~Human02_2026-12-26_14-30-00/quick/"
                                            "~Orc01_2026-12-25_20-00-00/~mine", "5");

    T_EQ(rows->count, 5u);
    T_STREQ(rows->items[0].name, "Automatic: Human02_2026-12-26_14-30-00");
    T_STREQ(rows->items[0].path, "~Human02_2026-12-26_14-30-00");
    T_STREQ(rows->items[1].name, "Automatic: Orc01_2026-12-25_20-00-00");
    T_STREQ(rows->items[2].name, "Human02_2026-12-26_14-35-12");
    T_STREQ(rows->items[3].name, "Quick Save");
    T_STREQ(rows->items[4].name, "~mine"); /* the mark without the moment: a player's own */
    FOR_LOOP(i, 5) T_EQ(rows->items[i].kind, UI_MAP_ITEM_FILE); /* a sheet of paper before each, as in 1.29.2 */
    T_EQ(rows->selected, 2u);

    rows = msv_open("~Human02_2026-12-26_14-40-00/Human02_2026-12-26_14-35-12", "5");
    T_EQ(rows->count, 2u);
    T_EQ(rows->selected, 0u);
    T_ASSERT(msv_enabled("OKButton") && msv_enabled("SavedGamesDelete"));
    msv_close(&saved);
}

/* The saves were a bare list in the middle of the Single Player screen, with English words and no map (#3468). */
TEST(menu_saved_games, the_page_shows_the_map_of_the_selected_save) {
    menuImport_t saved = mi;
    uiMapListItem_t map = { .path = MSV_MAP };

    msv_open("here/away/frozen", "5");
    T_ASSERT(LAN_ParseMapInfo(&map) && map.name[0] && map.players);
    T_STREQ(msv_text("LoadSavedGameTitle"), "Fixture Load Saved Game");
    T_STREQ(msv_text("MapNameValue"), map.name);
    T_STREQ(msv_text("MapSizeValue"), map.mapSize);
    T_ASSERT(!msv_frame("MaxPlayersIcon")->hidden);

    Cmd_ExecuteString("menu_single_player_save_select 1");
    T_STREQ(msv_text("MapNameValue"), "Not Here");
    T_STREQ(msv_text("MapDescValue"), "Fixture map not found");
    T_ASSERT(msv_frame("MinimapImage")->hidden);

    Cmd_ExecuteString("menu_single_player_save_select 2"); /* there, but not mounted yet: no such words */
    T_STREQ(msv_text("MapNameValue"), "NightElfX01");
    T_STREQ(msv_text("MapDescValue"), " ");
    msv_close(&saved);
}

static void msv_draw_image(drawImage_t const *image) {
    color32_t const bar = UI_LIST_PICKED_BAR;
    if (image->texture || memcmp(&image->color, &bar, sizeof(bar))) return;
    if (!msv_seen.bars++) msv_seen.bar = image->screen;
}
static void msv_draw_text(drawText_t const *text) {
    if (!strcmp(text->text, "mine")) msv_seen.text = text->rect, msv_seen.color = text->color;
}

/* 1.29.2's rows, measured at 1024x768: 0.02 high and 0.013 inside the frame, the picked one a half dark blue over its
 * whole width with golden letters. */
TEST(menu_saved_games, the_rows_are_those_of_retails_file_list) {
    menuImport_t saved = mi;
    color32_t const gold = UI_LIST_PICKED_TEXT;
    rect_t list = { 0 };

    msv_open("a/mine", "5");
    Cmd_ExecuteString("menu_single_player_save_select 1");
    refExport_t *renderer = mi.GetRenderer();
    refExport_t const real = *renderer;
    memset(&msv_seen, 0, sizeof(msv_seen));
    renderer->DrawImageEx = msv_draw_image, renderer->DrawText = msv_draw_text;
    test_glue_tick(1);
    *renderer = real;

    T_ASSERT(UI_FrameLaidOutRect(msv_frame("MapListBox"), &list));
    T_EQ(msv_seen.bars, 1u);
    T_FEQ(msv_seen.bar.x, list.x + 0.013f, 0.0001f);
    T_FEQ(msv_seen.bar.y, list.y + 0.013f + 0.02f, 0.0001f);
    T_FEQ(msv_seen.bar.w, list.w - 0.026f, 0.0001f);
    T_FEQ(msv_seen.bar.h, 0.02f, 0.0001f);
    T_FEQ(msv_seen.text.x, msv_seen.bar.x + 0.02875f, 0.0001f); /* right of the sheet of paper */
    T_ASSERT(!memcmp(&msv_seen.color, &gold, sizeof(gold)));
    msv_close(&saved);
}

/* A question about deleting a save, answered with No, brought the selection back to the first row. */
TEST(menu_saved_games, the_selection_stays_until_the_next_visit) {
    menuImport_t saved = mi;
    uiMapListState_t const *rows = msv_open("a/b/c", "5");

    savedGamesScreen.key_event(MSV_KEY_DOWN, true);
    savedGamesScreen.key_event(MSV_KEY_DOWN, true);
    T_EQ(rows->selected, 2u);
    Cmd_ExecuteString("menu_single_player_save_delete_confirm");
    T_ASSERT(msv_asked());
    Cmd_ExecuteString("menu_single_player_save_keep"); /* No */
    T_ASSERT(!msv_asked());
    T_STREQ(msv.deleted, "");
    T_EQ(rows->selected, 2u);

    Cmd_ExecuteString("menu_single_player_save_delete_confirm");
    Cmd_ExecuteString("menu_single_player_save_delete"); /* Yes: the newest is selected then */
    T_ASSERT(!msv_asked());
    T_STREQ(msv.deleted, "c");
    T_EQ(rows->count, 2u);
    T_EQ(rows->selected, 0u);

    Cmd_ExecuteString("menu_single_player_save_select 1");
    T_EQ(rows->selected, 1u);
    msv_go("menu_game"); /* Back */
    msv_go("menu_single_player_saved_games");
    T_EQ(rows->selected, 0u);
    msv_close(&saved);
}

/* Out of the question first, then out of the page. */
TEST(menu_saved_games, escape_goes_one_step_back) {
    menuImport_t saved = mi;
    uiMapListState_t const *rows = msv_open("a/b", "5");

    Cmd_ExecuteString("menu_single_player_save_delete_confirm");
    T_ASSERT(msv_asked());
    T_STREQ(UI_FindChildFrame(UI_FindFrame("DialogWar3"), "DialogText")->Text, "Fixture delete save 'a'?");
    captured_command[0] = '\0';
    savedGamesScreen.key_event(MSV_KEY_DOWN, true); /* the question keeps the list from the keys and the commands */
    Cmd_ExecuteString("menu_single_player_save_select 1");
    Cmd_ExecuteString("menu_single_player_save_load");
    T_EQ(rows->selected, 0u);
    T_EQ(msv.loads, 0u);
    savedGamesScreen.key_event(MSV_KEY_ESCAPE, true);
    T_ASSERT(!msv_asked());
    T_STREQ(msv.deleted, "");
    T_STREQ(captured_command, "");
    savedGamesScreen.key_event(MSV_KEY_ESCAPE, true);
    T_STREQ(captured_command, "menu_game\n");
    msv_close(&saved);
}

TEST(menu_saved_games, the_pop_up_sets_how_often_a_game_saves_itself) {
    static struct { cstring_t value, title; } const cases[] = {
        { "0", "OFF" }, { "5", "Every 5 minutes" }, { "7", "Every 7 minutes" }, { "1", "Every minute" },
    };
    menuImport_t saved = mi;
    frameDef_t *menu;

    FOR_LOOP(i, sizeof(cases) / sizeof(*cases)) {
        msv_open("a", cases[i].value);
        T_STREQ(msv_title(), cases[i].title);
    }
    T_NOT_NULL(menu = UI_PopupMenuOf(msv_frame("SavedGamesAutosaveMenu")));
    T_STREQ(menu->OnClick, "menu_autosave %u"); /* with the entry's value, not its row */
    T_EQ(menu->Menu.ItemCount, 4u);
    FOR_LOOP(i, 4) T_EQ(menu->Menu.Items[i].value, (int32_t)(i * 5));
    T_STREQ(menu->Menu.Items[0].text, "OFF");
    T_STREQ(menu->Menu.Items[3].text, "Every 15 minutes");

    Cmd_ExecuteString("menu_autosave 15");
    T_STREQ(msv.autosave, "15");
    T_STREQ(msv_title(), "Every 15 minutes");
    Cmd_ExecuteString("menu_autosave 0");
    T_STREQ(msv.autosave, "0");
    T_STREQ(msv_title(), "OFF");
    msv_close(&saved);
}

/* They were left out of the list without a word, so a player whose save was gone after an update found no reason. */
TEST(menu_saved_games, saves_of_another_version_are_told_of) {
    static struct { cstring_t names, note; uint32_t saves; } const cases[] = {
        { "a/torn", NULL, 1 },
        { "a/old", "1 save of another version cannot be loaded.", 1 },
        { "old/old2/torn", "2 saves of another version cannot be loaded.", 0 },
        { "", "No saved games available.", 0 },
    };
    menuImport_t saved = mi;

    FOR_LOOP(i, sizeof(cases) / sizeof(*cases)) {
        uiMapListState_t const *rows = msv_open(cases[i].names, "5");
        T_EQ(rows->count, cases[i].saves + (cases[i].note != NULL));
        if (cases[i].note) {
            T_STREQ(rows->items[rows->count - 1].name, cases[i].note);
            T_EQ(rows->items[rows->count - 1].kind, UI_MAP_ITEM_NOTE);
        }
        T_EQ(msv_enabled("OKButton"), cases[i].saves != 0);
        T_EQ(msv_enabled("SavedGamesDelete"), cases[i].saves != 0);
        T_STREQ(msv_text("MapNameValue"), cases[i].saves ? msv_text("MapNameValue") : " ");
        Cmd_ExecuteString("menu_single_player_save_load"); /* the note is no save */
        T_EQ(msv.loads, cases[i].saves);
        Cmd_ExecuteString("menu_single_player_save_delete_confirm");
        T_EQ(msv_asked(), cases[i].saves != 0);
    }
    msv_close(&saved);
}
