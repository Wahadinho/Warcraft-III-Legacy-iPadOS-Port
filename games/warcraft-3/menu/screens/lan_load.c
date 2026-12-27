/*
 * lan_load.c — the LAN screen's Load Game (docs/games/warcraft-3/multiplayer-save-load.md#loading-into-a-lobby).
 *
 * Retail 1.29.2's LocalMultiplayerLoad.fdf: the multiplayer saves (<save dir>/multiplayer) in its file list and the
 * selected save's map in the map info pane. The engine lists the files and reads a save's lobby (mi.ListMultiplayerSaves,
 * mi.ReadMultiplayerSave); Load Game, Return or a double click hosts a lobby on the save's map with the saved players'
 * rows fixed (game_setup.c, GameSetup_SetLoad), whose Start loads the save (server/sv_lobby_load.c).
 */
#include "../menu_local.h"
#include "../menu_screen.h"
#include "../generated/local_multiplayer_load.h"
#include "../generated/map_list_box.h"
#include "../generated/map_info_pane.h"

#define LL_KEY_ENTER 13 // the Return key (client/keys.h)
#define LL_KEY_ESCAPE 27 // the Escape key
#define LL_KEY_UP 140 // client/keys.h K_UPARROW
#define LL_KEY_DOWN 141 // client/keys.h K_DOWNARROW
#define LL_NAMES_BYTES 32768 // bytes of NUL-delimited save names; more than UI_MAX_MAP_LIST_ITEMS names fit

/* The screen's frames (retail's LocalMultiplayerLoad, with a MapListBox and a MapInfoPane in its containers) and the
 * save shown. */
typedef struct {
    LocalMultiplayerLoad_t f;
    MapListBox_t list_template, list_box;
    MapInfoPane_t pane_template, pane;
    uiMapListState_t list;
    saveLobby_t lobby;   /* the selected save's lobby */
    bool loadable;       /* lobby holds the selected save and its map is on this computer */
    uiMapListItem_t map; /* the selected save's map, as the map pane shows it */
} lanLoad_t;

static cstring_t const ll_left[] = { "GameSettingsPanel", NULL };

static lanLoad_t ll;

static bool LanLoad_LoadScreen(void) {
    return UI_EnsureFDF("UI\\FrameDef\\GlobalStrings.fdf") &&
           UI_EnsureFDF("UI\\FrameDef\\Glue\\StandardTemplates.fdf") && LocalMultiplayerLoad_Load(&ll.f) &&
           MapListBox_Load(&ll.list_template) && MapInfoPane_Load(&ll.pane_template);
}

/* Bind the loaded screen and give it its list, pane and commands; runs on each visit, as View Replay's. */
static bool LanLoad_Build(void) {
    frameDef_t *root;
    if (!ll.f.LocalMultiplayerLoad) return false;
    if ((root = UI_FillContainer(ll.f.FileListFrame, ll.list_template.MapListBox)) && MapListBox_Bind(&ll.list_box, root)) {
        UI_BindMapList(root, &ll.list, NULL, UI_FILE_LIST_ROWS, "menu_lan_load_select %u");
        UI_SetFileListRows(root);
        snprintf(root->MapListControl.ActivateCommand, sizeof(root->MapListControl.ActivateCommand), "menu_lan_load_ok");
    }
    if ((root = UI_FillContainer(ll.f.MapInfoPaneContainer, ll.pane_template.MapInfoPane)) && MapInfoPane_Bind(&ll.pane, root))
        UI_LayoutMapInfoPane(root);
    UI_SetOnClick(ll.f.OKButton, "menu_lan_load_ok");
    UI_SetOnClick(ll.f.CancelButton, "menu_multiplayer");
    return true;
}

/* The selected save's map into the pane, as the LAN screen shows a game's map; Load Game only for a save whose map is
 * here, since the lobby runs on it. */
static void LanLoad_Show(void) {
    uiMapListItem_t const *row = ll.list.selected < ll.list.count ? &ll.list.items[ll.list.selected] : NULL;
    bool const read = row && mi.ReadMultiplayerSave(row->path, &ll.lobby);
    memset(&ll.map, 0, sizeof(ll.map));
    if (read) snprintf(ll.map.path, sizeof(ll.map.path), "%s", ll.lobby.map);
    ll.loadable = read && LAN_ParseMapInfo(&ll.map);
    if (read && !ll.loadable) /* retail's words for a map not on this computer */
        snprintf(ll.map.description, sizeof(ll.map.description), "%s", UI_GetString("UNKNOWNMAP_DESCRIPTION"));
    UI_ShowPaneMap(&ll.pane, &ll.map);
    UI_SetEnabled(ll.f.OKButton, ll.loadable);
}

/* The saves on disk into the list, newest first, keeping the selected one selected. */
static void LanLoad_Fill(void) {
    static char names[LL_NAMES_BYTES];
    PATHSTR keep;
    uint32_t const generation = ll.list.generation + 1;
    snprintf(keep, sizeof(keep), "%s", ll.list.selected < ll.list.count ? ll.list.items[ll.list.selected].path : "");
    memset(&ll.list, 0, sizeof(ll.list));
    ll.list.generation = generation;
    mi.ListMultiplayerSaves(names, sizeof(names));
    for (cstring_t name = names; *name && ll.list.count < UI_MAX_MAP_LIST_ITEMS; name += strlen(name) + 1) {
        uiMapListItem_t *item = &ll.list.items[ll.list.count];
        size_t const len = strlen(name);
        if (strchr(name, '"') || len >= sizeof(item->name)) continue; /* `lobby_load "<name>"` must hold it */
        memcpy(item->path, name, len + 1); /* path is the larger of the two */
        memcpy(item->name, name, len + 1);
        item->kind = UI_MAP_ITEM_FILE;
        if (!strcmp(name, keep)) ll.list.selected = ll.list.count;
        ll.list.count++;
    }
}

static void LanLoad_Init(void) {
    if (!LanLoad_Build()) return;
    LanLoad_Fill();
    LanLoad_Show();
}

static void LanLoad_Refresh(int msec) { UI_MapListGlide(&ll.list, msec); }

static void LanLoad_Draw(void) {
    if (ll.f.LocalMultiplayerLoad) UI_DrawFrame(ll.f.LocalMultiplayerLoad);
}

void LanLoad_Select(uint32_t index) {
    if (index >= ll.list.count) return;
    ll.list.selected = index;
    UI_MapListReveal(&ll.list, UI_FILE_LIST_ROWS);
    LanLoad_Show();
}

/* Load Game: host the save's lobby. */
void LanLoad_Accept(void) {
    if (!ll.loadable || ll.list.selected >= ll.list.count) return;
    GameSetup_SetLoad(ll.list.items[ll.list.selected].path, &ll.lobby);
    LAN_HostSavedGame();
}

static void LanLoad_KeyEvent(int key, bool down) {
    if (!down || !ll.f.LocalMultiplayerLoad) return;
    if (key == LL_KEY_ENTER) LanLoad_Accept();
    else if (key == LL_KEY_ESCAPE) mi.Cmd_ExecuteText("menu_multiplayer\n");
    else if (key == LL_KEY_UP && ll.list.selected > 0) LanLoad_Select(ll.list.selected - 1);
    else if (key == LL_KEY_DOWN) LanLoad_Select(ll.list.selected + 1);
}

uiScreen_t lanLoadScreen = {
    .name = "lan-load",
    .left = ll_left,
    /* LocalMultiplayerLoad.fdf anchors its list and map pane where LocalMultiplayerJoin.fdf does */
    .glue = { .panel = UI_GLUE_BATTLENET_CUSTOM },
    .load = LanLoad_LoadScreen,
    .init = LanLoad_Init,
    .refresh = LanLoad_Refresh,
    .draw = LanLoad_Draw,
    .key_event = LanLoad_KeyEvent,
};
