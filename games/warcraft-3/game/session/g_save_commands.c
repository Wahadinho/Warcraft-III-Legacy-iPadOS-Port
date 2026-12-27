/* g_save_commands.c - the commands of the Game Menu's Save Game and Load Game pages (hud/hud_menu.c) and of a quick save
 * or load (docs/games/warcraft-3/in-game-menu.md).
 *
 * The page's Save and Delete ask first, as 1.29.2's do (#3468): menu_save_ask over a save of that name and
 * menu_delete_ask show a question in the menu's window, whose first button runs menu_ask_yes. Saving over a save used
 * to replace it without a word. menu_save_named and menu_delete_named act at once, for a quick save and the console. */
#include "session/save_commands.h"
#include "common/save_names.h"
#include "hud/hud_parts.h"
#include <ctype.h>

/* The save each client slot's question is about. It is kept here because a button's command has no room for a long
 * name. Input state like the open page, so no save holds it. */
static struct {
    char name[CMDARG_LEN];
    bool deleting;
} save_asked[MAX_CLIENTS];

/* A typed name as its file's: without spaces around it and an ending of ours. */
static bool save_file_name(cstring_t input, string_t out, uint32_t out_size) {
    cstring_t begin, end;
    uint32_t len;

    if (!input || !out || out_size == 0) return false;
    out[0] = '\0';
    begin = input;
    while (*begin && isspace((unsigned char)*begin)) begin++;
    end = begin + strlen(begin);
    while (end > begin && isspace((unsigned char)end[-1])) end--;
    len = (uint32_t)(end - begin);
    if (!len || len >= out_size) return false;
    snprintf(out, out_size, "%.*s", (int)len, begin);

    len = (uint32_t)strlen(out);
    if (len >= 4 && !strcasecmp(out + len - 4, ".sav")) {
        out[len - 4] = '\0';
        len -= 4;
    }
    if (!len || !strcmp(out, ".") || !strcmp(out, "..") || out[len - 1] == '.')
        return false;
    for (uint32_t i = 0; out[i]; i++) {
        unsigned char ch = (unsigned char)out[i];
        if (ch < 0x20 || strchr("\\/:*?\"<>|", ch)) return false;
    }
    if (!strcasecmp(out, "Quick Save")) snprintf(out, out_size, "quick");
    return out[0] != '\0';
}

typedef struct {
    cstring_t typed;
    char found[CMDARG_LEN]; /* the save's own spelling, "" for none */
} saveLookup_t;

/* Case aside, as 1.29.2's Windows tells two files apart. A folder that holds both spellings gives the typed one. */
static void save_look(cstring_t name, void *context) {
    saveLookup_t *look = context;
    if (!strcasecmp(name, look->typed) && (!look->found[0] || !strcmp(name, look->typed)))
        snprintf(look->found, sizeof(look->found), "%s", name);
}

void CMD_MenuSaveGame(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    (void)argc; (void)argv;
    UI_ShowGameMenuSave(clent);
}

void CMD_MenuLoadGame(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    (void)argc; (void)argv;
    UI_ShowGameMenuLoad(clent);
}

void CMD_MenuSaveNamed(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    char name[CMDARG_LEN] = { 0 };

    if (argc < 2 || !save_file_name(WC3_TypedSaveName(argv[1]), name, sizeof(name))) {
        fprintf(stderr, "WC3 menu: invalid save name\n");
        return;
    }
    if (!G_IsSinglePlayer()) {
        G_MultiplayerSave(clent, name);
        return;
    }
    G_EndSaveSplash();
    gi.RequestSession(SESSION_SAVE_NAMED, name); /* written, and its box shown (G_SaveWritten), before this returns */
    /* A full disk. Only the missing box would tell it, and the game would be lost later (beyond 1.29.2's texts). */
    if (!level.mp_save.splash) G_ShowCommandNotificationText(clent, "The game could not be saved.");
}

void CMD_MenuLoadNamed(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    char name[CMDARG_LEN] = { 0 };

    (void)clent;
    if (!G_IsSinglePlayer() || argc < 2 || !save_file_name(argv[1], name, sizeof(name))) return;
    G_RequestLoadGameNamed(name);
}

void CMD_MenuDeleteNamed(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    char name[CMDARG_LEN] = { 0 };

    if (!G_IsSinglePlayer() || argc < 2 || !save_file_name(argv[1], name, sizeof(name))) {
        fprintf(stderr, "WC3 menu: invalid save name for deletion\n");
        return;
    }
    if (!gi.EditStorage(GAME_STORAGE_SAVE, GAME_STORAGE_REMOVE, name, NULL)) {
        fprintf(stderr, "WC3 menu: failed to delete save %s\n", name);
        return;
    }
    /* Replacing the unique window refreshes its rows without releasing modal pause ownership. */
    UI_ShowGameMenuSave(clent);
}

static void save_ask(edict_t *clent, cstring_t name, bool deleting) {
    uint32_t const slot = (uint32_t)(clent->client - game.clients);
    snprintf(save_asked[slot].name, sizeof(save_asked[slot].name), "%s", name);
    save_asked[slot].deleting = deleting;
    UI_AskGameMenuSave(clent, name, deleting);
}

/* menu_save_ask "name": the page's Save, and Enter in its name box. A new name is saved at once and the menu closes. A
 * name no file can have leaves the page as it is, where the menu used to close without a save. */
void CMD_MenuSaveAsk(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    char name[CMDARG_LEN];
    saveLookup_t look = { .typed = name };
    if (argc < 2 || !save_file_name(WC3_TypedSaveName(argv[1]), name, sizeof(name))) return;
    gi.VisitCatalog(G_IsSinglePlayer() ? GAME_CATALOG_SAVES : GAME_CATALOG_MULTIPLAYER_SAVES, "", save_look, &look);
    if (look.found[0]) {
        save_ask(clent, look.found, false);
        return;
    }
    CMD_MenuSaveNamed(clent, 2, (cstring_t[]){ argv[0], name });
    UI_CloseWindow(clent, BZ_WC3_WINDOW_MENU);
}

/* menu_delete_ask "name": the page's Delete. */
void CMD_MenuDeleteAsk(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    char name[CMDARG_LEN];
    if (G_IsSinglePlayer() && argc > 1 && save_file_name(argv[1], name, sizeof(name))) save_ask(clent, name, true);
}

/* menu_ask_yes: the question's Overwrite or Delete, once. A save closes the menu, a delete goes back to the list. */
void CMD_MenuAskYes(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    uint32_t const slot = (uint32_t)(clent->client - game.clients);
    char name[CMDARG_LEN];
    cstring_t args[] = { argv[0], name };
    (void)argc;
    if (!save_asked[slot].name[0]) return;
    snprintf(name, sizeof(name), "%s", save_asked[slot].name);
    save_asked[slot].name[0] = '\0';
    if (save_asked[slot].deleting) {
        CMD_MenuDeleteNamed(clent, 2, args);
        return;
    }
    CMD_MenuSaveNamed(clent, 2, args);
    UI_CloseWindow(clent, BZ_WC3_WINDOW_MENU);
}

void CMD_MenuSaveQuick(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    cstring_t args[] = { "menu_save_named", "Quick Save" };
    (void)argc; (void)argv;
    /* A multiplayer game saves only through its menu's panel: a quick save there was not measured in 1.29.2. */
    if (G_IsSinglePlayer()) CMD_MenuSaveNamed(clent, 2, args);
}

void CMD_MenuLoadQuick(edict_t *clent, uint32_t argc, cstring_t argv[]) {
    (void)clent; (void)argc; (void)argv;
    if (!G_IsSinglePlayer()) return;
    /* Loading owns a full server/map rebuild. Reuse the established deferred
     * front-end bridge rather than invoking ReadGame inside a game callback. */
    G_RequestLoadGameMenu();
}
