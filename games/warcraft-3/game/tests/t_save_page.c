#ifdef BZ_TESTS
/*
 * t_save_page.c - the Game Menu's Save Game and Load Game pages as 1.29.2 has them (#3468,
 * docs/games/warcraft-3/in-game-menu.md): Save asks before it writes over a save and Delete before it deletes, in the
 * menu's own window; Cancel and Escape go back to the list; the buttons wait for a name or a pick; and a written save
 * shows its box instead of a line of text. Filmed 2026-12-26 at 1024x768 on (2)PlunderIsle. A folder of names stands
 * in for the engine's.
 */
#include "t_utils.h"
#include "../hud/hud_parts.h"
#include "../hud/hud_window_state.h"

#define SPG_ROOM 8 // names; the stand-in save folder's size

static struct {
    char names[SPG_ROOM][CMDARG_LEN];
    uint32_t count, saves;  /* saves the game asked for */
    char last[CMDARG_LEN];  /* the name of the last one */
    char said[128];         /* the last text of the message layers */
    uint32_t boxes, box_ends, menu_ends; /* windows opened and closed: the save's box, the menu */
    gameCatalogKind_t kind; /* the folder looked through last */
    bool full;              /* the disk takes no save */
} spg;

static struct {
    __typeof__(gi.RequestSession) session;
    __typeof__(gi.VisitCatalog) catalog;
    __typeof__(gi.EditStorage) edit;
    __typeof__(gi.Write) write;
    __typeof__(gi.unicast) unicast;
    EscMenuMainPanelGame_t menu;
    EscMenuSaveGamePanel_t save_menu;
    DecoratedMapListBox_t art;
    FRAMEDEF list;
    mapInfo_t const *info;
} spg_old;
static mapInfo_t spg_info;
static uint32_t spg_state, spg_op, spg_id; /* svc_window header since the last unicast: byte svc_window, byte op, long id */

static void spg_write(pfWriteType_t type, void const *data) {
    int32_t const value = type == PF_BYTE || type == PF_LONG ? *(int32_t const *)data : -1;
    uiFrame_t const *frame = data;
    if (type == PF_UIFRAME && frame->text && *frame->text) snprintf(spg.said, sizeof(spg.said), "%s", frame->text);
    if (spg_state == 0) spg_state = type == PF_BYTE && value == svc_window ? 1 : 0;
    else if (spg_state == 1) spg_op = (uint32_t)value, spg_state = 2;
    else if (spg_state == 2) spg_id = (uint32_t)value, spg_state = 3;
}

static void spg_unicast(edict_t *ent) {
    (void)ent;
    if (spg_state == 3 && spg_id == BZ_WC3_WINDOW_SAVE_SPLASH) {
        if (spg_op == UI_WINDOW_OPEN) spg.boxes++;
        else if (spg_op == UI_WINDOW_CLOSE) spg.box_ends++;
    } else if (spg_state == 3 && spg_id == BZ_WC3_WINDOW_MENU && spg_op == UI_WINDOW_CLOSE) spg.menu_ends++;
    spg_state = 0;
}

static bool spg_has(cstring_t name) {
    FOR_LOOP(i, spg.count) if (!strcmp(spg.names[i], name)) return true;
    return false;
}

static bool spg_edit(gameStorageKind_t kind, gameStorageEdit_t edit, cstring_t name, cstring_t destination) {
    T_ASSERT(kind == GAME_STORAGE_SAVE && edit == GAME_STORAGE_REMOVE && !destination);
    FOR_LOOP(i, spg.count) if (!strcmp(spg.names[i], name)) {
        memmove(spg.names[i], spg.names[--spg.count], sizeof(spg.names[0]));
        return true;
    }
    return false;
}

static uint32_t spg_catalog(gameCatalogKind_t kind, cstring_t dir, gameCatalogVisit_t visit, void *context) {
    (void)dir;
    spg.kind = kind;
    FOR_LOOP(i, spg.count) visit(spg.names[i], context);
    return spg.count;
}

/* The server's part of a save (SV_SaveNamed). */
static void spg_session(sessionAction_t action, cstring_t name) {
    T_ASSERT(action == SESSION_SAVE_NAMED || action == SESSION_SAVE_MULTIPLAYER);
    spg.saves++;
    snprintf(spg.last, sizeof(spg.last), "%s", name);
    if (spg.full) return;
    if (!spg_has(name)) snprintf(spg.names[spg.count++], sizeof(spg.names[0]), "%s", name);
    G_Checkpoint(GAME_CHECKPOINT_SAVE_COMMITTED, name);
}

/* One person's game against a computer with two saves in the folder, and the menu's save pages as their FDF nests them. */
static edict_t *spg_begin(void) {
    EscMenuSaveGamePanel_t *p = &hud.save_menu;
    edict_t *player = &g_edicts[0];
    frameDef_t *backdrop;

    setup_test_world();
    spg_old.menu = hud.menu, spg_old.save_menu = hud.save_menu, spg_old.art = hud.save_list_art, spg_old.list = hud.save_list;
    spg_old.info = level.mapinfo, spg_old.write = gi.Write, spg_old.unicast = gi.unicast;
    spg_old.session = gi.RequestSession, spg_old.catalog = gi.VisitCatalog, spg_old.edit = gi.EditStorage;
    UI_ResetHud();
    memset(&spg, 0, sizeof(spg)), memset(&spg_info, 0, sizeof(spg_info)), memset(&level.mp_save, 0, sizeof(level.mp_save));
    spg_info.players[0].used = spg_info.players[1].used = true;
    spg_info.players[0].playerType = kPlayerTypeHuman, spg_info.players[1].playerType = kPlayerTypeComputer;
    level.mapinfo = &spg_info;
    snprintf(level.map_path, sizeof(level.map_path), "Maps\\Test\\SavePage.w3x");

    hud.menu.EscMenuMainPanel = UI_Spawn(FT_FRAME, NULL);
    hud.menu.EscMenuBackdrop = backdrop = UI_Spawn(FT_FRAME, hud.menu.EscMenuMainPanel);
    hud.menu.MainPanel = UI_Spawn(FT_FRAME, backdrop);
    p->EscMenuSaveGamePanel = UI_Spawn(FT_FRAME, backdrop);
    frameDef_t **const pages[] = { &p->EscMenuSaveLoadContainer, &p->EscMenuOverwriteContainer, &p->EscMenuDeleteContainer };
    frameDef_t **const inner[][8] = {
        { &p->FileListFrame, &p->SaveOnly, &p->LoadOnly, &p->SaveGameFileEditBox, &p->SaveGameSaveButton,
          &p->SaveGameDeleteButton, &p->SaveGameCancelButton, &p->LoadGameLoadButton },
        { &p->OverwriteMessageText, &p->OverwriteOverwriteButton, &p->OverwriteCancelButton },
        { &p->DeleteMessageText, &p->DeleteDeleteButton, &p->DeleteCancelButton },
    };
    FOR_LOOP(i, 3) {
        *pages[i] = UI_Spawn(FT_FRAME, p->EscMenuSaveGamePanel);
        UI_SetSize(*pages[i], i ? 0.336f : 0.432f, i ? 0.192f : 0.288f);
        FOR_LOOP(j, 8) if (inner[i][j]) *inner[i][j] = UI_Spawn(FT_GLUETEXTBUTTON, *pages[i]);
    }
    p->LoadGameCancelButton = UI_Spawn(FT_GLUETEXTBUTTON, p->EscMenuSaveLoadContainer);
    p->SaveGameFileEditBoxText = UI_Spawn(FT_TEXT, p->SaveGameFileEditBox);
    UI_SetSize(p->FileListFrame, 0.362f, 0.135f);
    T_ASSERT(UI_MakeFileList(&MAKE(uiFileList_t, .list = &hud.save_list, .art = &hud.save_list_art, .slot = p->FileListFrame,
        .edit = p->SaveGameFileEditBox, .text = p->SaveGameFileEditBoxText, .name = "SaveFileList")));

    player->client = &game.clients[0];
    player->client->connected = true, player->client->ps.number = 0, player->client->ps.cinefade = 0;
    player->client->mapplayer = spg_info.players;
    gi.Write = spg_write, gi.unicast = spg_unicast, gi.RequestSession = spg_session;
    gi.VisitCatalog = spg_catalog, gi.EditStorage = spg_edit;
    snprintf(spg.names[0], sizeof(spg.names[0]), "Mine"), snprintf(spg.names[1], sizeof(spg.names[1]), "quick");
    spg.count = 2, spg_state = 0;
    return player;
}

static void spg_end(void) {
    G_EndSaveSplash();
    gi.Write = spg_old.write, gi.unicast = spg_old.unicast, gi.RequestSession = spg_old.session;
    gi.VisitCatalog = spg_old.catalog, gi.EditStorage = spg_old.edit;
    level.mapinfo = spg_old.info;
    memset(&level.mp_save, 0, sizeof(level.mp_save)), memset(&level.pause, 0, sizeof(level.pause));
    game.clients[0].mapplayer = NULL, game.clients[0].ps.cinefade = 0;
    UI_ResetHud();
    hud.menu = spg_old.menu, hud.save_menu = spg_old.save_menu, hud.save_list_art = spg_old.art, hud.save_list = spg_old.list;
}

static void spg_command(edict_t *player, cstring_t command, cstring_t arg) {
    G_ClientCommand(player, arg ? 2 : 1, (cstring_t[]){ command, arg });
}

/* Which of the three pages the menu's window shows. */
static frameDef_t const *spg_page(void) {
    EscMenuSaveGamePanel_t const *p = &hud.save_menu;
    frameDef_t const *const pages[] = { p->EscMenuSaveLoadContainer, p->EscMenuOverwriteContainer, p->EscMenuDeleteContainer };
    frameDef_t const *shown = NULL;
    FOR_LOOP(i, 3) if (!pages[i]->hidden) {
        T_NULL(shown); /* never two */
        shown = pages[i];
    }
    return p->EscMenuSaveGamePanel->hidden ? NULL : shown;
}

static void spg_escape(edict_t *player) {
    char id[16];
    snprintf(id, sizeof(id), "%u", (unsigned)BZ_WC3_WINDOW_MENU);
    spg_command(player, UI_WINDOW_ESCAPE_COMMAND, id);
}

TEST(wc3_save_page, a_new_name_is_saved_at_once_and_the_menu_closes) {
    edict_t *player = spg_begin();
    spg_command(player, "menu_save_game", NULL);
    T_EQ(spg_page(), hud.save_menu.EscMenuSaveLoadContainer);
    T_STREQ(hud.save_menu.SaveGameSaveButton->OnClick, "menu_save_ask \"{SaveGameFileEditBox}\"");
    spg_command(player, "menu_save_ask", " First attack.sav ");
    T_EQ(spg.saves, 1u);
    T_STREQ(spg.last, "First attack");
    T_EQ(spg.menu_ends, 1u);
    /* No file can have this name: the page stays, where the menu used to close without a save. */
    spg_command(player, "menu_save_game", NULL);
    spg_command(player, "menu_save_ask", "a/b");
    T_EQ(spg.saves, 1u);
    T_EQ(spg.menu_ends, 1u);
    spg_end();
}

TEST(wc3_save_page, saving_over_a_save_asks_first) {
    edict_t *player = spg_begin();
    spg_command(player, "menu_save_game", NULL);
    spg_command(player, "menu_save_ask", "mine");
    T_EQ(spg.saves, 0u);
    T_EQ(spg.menu_ends, 0u);
    T_EQ(spg_page(), hud.save_menu.EscMenuOverwriteContainer);
    T_FEQ(hud.menu.EscMenuBackdrop->Width, 0.336f, 0.0001f);
    T_FEQ(hud.menu.EscMenuBackdrop->Height, 0.192f, 0.0001f);
    T_STREQ(hud.save_menu.OverwriteMessageText->Text, "Fixture overwrite save 'Mine'?"); /* the save's own spelling */
    T_STREQ(hud.save_menu.OverwriteOverwriteButton->OnClick, "menu_ask_yes");
    spg_command(player, "menu_ask_yes", NULL);
    T_EQ(spg.saves, 1u);
    T_STREQ(spg.last, "Mine");
    T_EQ(spg.count, 2u);
    T_EQ(spg.menu_ends, 1u);
    /* The button answers one question once. */
    spg_command(player, "menu_ask_yes", NULL);
    T_EQ(spg.saves, 1u);

    /* The quick save's file has a name of its own, and the question names it as the list does. */
    spg_command(player, "menu_save_ask", "Quick Save");
    T_STREQ(hud.save_menu.OverwriteMessageText->Text, "Fixture overwrite save 'Quick Save'?");
    spg_command(player, "menu_ask_yes", NULL);
    T_STREQ(spg.last, "quick");
    /* A quick save itself never asks. */
    spg_command(player, "menu_save_quick", NULL);
    T_EQ(spg.saves, 3u);
    spg_end();
}

TEST(wc3_save_page, cancel_and_escape_go_back_to_the_list) {
    edict_t *player = spg_begin();
    cstring_t const asks[] = { "menu_save_ask", "menu_delete_ask" };
    FOR_LOOP(i, 2) {
        frameDef_t const *cancel = i ? hud.save_menu.DeleteCancelButton : hud.save_menu.OverwriteCancelButton;
        spg_command(player, asks[i], "Mine");
        T_EQ(spg_page(), i ? hud.save_menu.EscMenuDeleteContainer : hud.save_menu.EscMenuOverwriteContainer);
        T_STREQ(cancel->OnClick, "menu_save_game");
        spg_escape(player);
        T_EQ(spg_page(), hud.save_menu.EscMenuSaveLoadContainer);
        T_ASSERT(!hud.save_menu.SaveOnly->hidden && hud.save_menu.LoadOnly->hidden);
        T_FEQ(hud.menu.EscMenuBackdrop->Width, 0.432f, 0.0001f);
    }
    T_EQ(spg.saves + spg.menu_ends, 0u);
    T_EQ(spg.count, 2u);
    spg_end();
}

TEST(wc3_save_page, delete_asks_first) {
    edict_t *player = spg_begin();
    spg_command(player, "menu_save_game", NULL);
    spg_command(player, "menu_delete_ask", "Mine");
    T_EQ(spg.count, 2u);
    T_EQ(spg_page(), hud.save_menu.EscMenuDeleteContainer);
    T_STREQ(hud.save_menu.DeleteMessageText->Text, "Fixture delete save 'Mine'?");
    spg_command(player, "menu_ask_yes", NULL);
    T_ASSERT(!spg_has("Mine") && spg_has("quick"));
    T_EQ(spg_page(), hud.save_menu.EscMenuSaveLoadContainer);
    T_EQ(spg.menu_ends, 0u);
    spg_end();
}

/* The question's button has no room for a name, and a name in braces looks like a control's to the client. */
TEST(wc3_save_page, a_long_name_and_one_in_braces_are_saved_whole) {
    edict_t *player = spg_begin();
    char name[CMDARG_LEN];
    memset(name, 'n', sizeof(name) - 1), name[sizeof(name) - 1] = '\0';
    spg_command(player, "menu_save_named", name);
    spg_command(player, "menu_save_named", "{SaveFileList}");
    spg_command(player, "menu_save_ask", name);
    spg_command(player, "menu_ask_yes", NULL);
    T_STREQ(spg.last, name);
    spg_command(player, "menu_delete_ask", "{SaveFileList}");
    spg_command(player, "menu_ask_yes", NULL);
    T_ASSERT(!spg_has("{SaveFileList}") && spg_has(name));
    T_EQ(spg.count, 3u);
    spg_end();
}

/* 1.29.2 greys Save until the box holds a name, and Delete and Load until a row is picked. */
TEST(wc3_save_page, the_buttons_wait_for_a_name_or_a_pick) {
    edict_t *player = spg_begin();
    spg_command(player, "menu_save_game", NULL);
    T_EQ(hud.save_list.ListBox.Enables, hud.save_menu.SaveGameDeleteButton);
    spg_command(player, "menu_load_game", NULL);
    T_EQ(hud.save_list.ListBox.Enables, hud.save_menu.LoadGameLoadButton);
    spg_info.players[1].playerType = kPlayerTypeHuman; /* a LAN game deletes nothing there */
    spg_command(player, "menu_save_game", NULL);
    T_NULL(hud.save_list.ListBox.Enables);
    spg_command(player, "menu_delete_ask", "Mine");
    T_EQ(spg_page(), hud.save_menu.EscMenuSaveLoadContainer);
    spg_end();
}

TEST(wc3_save_page, a_lan_game_asks_about_the_multiplayer_saves) {
    edict_t *player = spg_begin();
    spg_info.players[1].playerType = kPlayerTypeHuman;
    spg_command(player, "menu_save_ask", "mine");
    T_EQ(spg.kind, GAME_CATALOG_MULTIPLAYER_SAVES);
    T_EQ(spg.saves, 0u);
    T_EQ(spg_page(), hud.save_menu.EscMenuOverwriteContainer);
    spg_command(player, "menu_ask_yes", NULL);
    T_EQ(spg.saves, 1u);
    spg_end();
}

/* The box stands for a moment over the dimmed world, also when a script holds the game, and no text follows it. */
TEST(wc3_save_page, a_written_save_shows_its_box_and_no_line) {
    edict_t *player = spg_begin();
    FOR_LOOP(paused, 2) {
        spg.boxes = spg.box_ends = 0;
        spg_command(player, "menu_save_quick", NULL);
        T_EQ(spg.boxes, 1u);
        color32_t const text = UI_FindFrame("GameSaveSplashText")->Font.Color;
        T_ASSERT(text.r == 0 && text.g == 255 && text.b == 0);
        T_FEQ(game.clients[0].ps.cinefade, WC3_PAUSE_DIM, 0.0001f);
        FOR_LOOP(i, 4) paused ? G_PausedFrame(FRAMETIME) : G_RunSaveSplash(FRAMETIME);
        T_EQ(spg.box_ends, 0u);
        paused ? G_PausedFrame(FRAMETIME) : G_RunSaveSplash(FRAMETIME); /* 1.29.2's stood 0.43 s */
        T_EQ(spg.box_ends, 1u);
        T_FEQ(game.clients[0].ps.cinefade, 0.0f, 0.0001f);
    }
    T_STREQ(spg.said, "");
    spg_end();
}

/* Two saves in a row show the box twice, and a full disk is said: only the missing box told it. */
TEST(wc3_save_page, a_save_that_could_not_be_written_is_said) {
    edict_t *player = spg_begin();
    spg_command(player, "menu_save_quick", NULL);
    spg_command(player, "menu_save_quick", NULL);
    T_EQ(spg.boxes, 2u);
    T_STREQ(spg.said, "");
    spg.full = true;
    spg_command(player, "menu_save_named", "Second");
    T_EQ(spg.boxes, 2u);
    T_STREQ(spg.said, "The game could not be saved.");
    T_ASSERT(!level.mp_save.splash);
    spg_end();
}
#endif
