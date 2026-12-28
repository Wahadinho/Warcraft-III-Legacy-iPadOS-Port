#ifdef BZ_TESTS
/*
 * t_shared_modal_switches.c — in a co-op campaign, an open menu dims only its own machine's screen, and the two
 * minimap switches (formation movement and creep camps) belong to each machine across rejoin and mission change (#3484).
 */
#include "t_utils.h"
#include "g_minimap_markers.h"
#include "hud/hud_window_state.h"
#include "units/creep_camp.h"

#define SMS_HOST 0
#define SMS_GUEST 1

static edict_t *sms_begin(void) {
    setup_test_world();
    G_ResetClientViews();
    UI_ResetHud();
    G_SetFormationOn(-1, true);
    G_SetCreepCampMarkersShown(-1, true);
    g_edicts[0].client->connected = true;
    g_edicts[0].client->modal_flags = 0;
    g_edicts[0].client->quest_dialog_open = false;
    level.script_paused = false;
    level.modal_paused = false;
    level.quest_paused = false;
    T_ASSERT(run_test_jass("function main takes nothing returns nothing\nendfunction\n"));
    level.started = level.scriptsStarted = true;
    return &g_edicts[0];
}

static void sms_end(void) {
    globals.ClientView(&g_edicts[0], SMS_GUEST, CLIENT_VIEW_GONE);
    G_ResetClientViews();
    UI_ResetHud();
    G_SetFormationOn(-1, true);
    G_SetCreepCampMarkersShown(-1, true);
    g_edicts[0].client->modal_flags = 0;
    g_edicts[0].client->quest_dialog_open = false;
    level.modal_paused = level.quest_paused = false;
    level.started = level.scriptsStarted = false;
}

static void sms_cmd(uint32_t view, uint32_t argc, cstring_t *argv) {
    globals.ClientView(&g_edicts[0], view, CLIENT_VIEW_ENTER);
    globals.ClientCommand(&g_edicts[0], argc, argv);
    globals.ClientView(&g_edicts[0], view, CLIENT_VIEW_EXIT);
}

static void sms_client_begin(uint32_t view) {
    globals.ClientView(&g_edicts[0], view, CLIENT_VIEW_ENTER);
    globals.ClientBegin(&g_edicts[0]);
    globals.ClientView(&g_edicts[0], view, CLIENT_VIEW_EXIT);
}

static int32_t sms_ask(uint32_t view, int32_t (*fn)(gameClient_t *c)) {
    int32_t out;
    globals.ClientView(&g_edicts[0], view, CLIENT_VIEW_ENTER);
    out = fn(g_edicts[0].client);
    globals.ClientView(&g_edicts[0], view, CLIENT_VIEW_EXIT);
    return out;
}

static int32_t sms_dim_alpha(gameClient_t *c) { return c->ps.cinefilter_color.a; }
static int32_t sms_blocked(gameClient_t *c) { return UI_HudBlocked(c) ? 1 : 0; }
static int32_t sms_formation(gameClient_t *c) { return G_OrderKeepsFormation(c) ? 1 : 0; }

/* Pressing F10 on the guest's machine dims and blocks only the guest's screen, never the host's, and never pauses
 * the co-op session. A shared script dialog dims both and clears both whichever machine clicks it. */
TEST(wc3_shared_modal_switches, menu_dims_only_its_own_screen_and_dialog_clears_both) {
    sms_begin();
    sms_client_begin(SMS_HOST);
    sms_client_begin(SMS_GUEST);

    sms_cmd(SMS_GUEST, 2, (cstring_t[]){ "pause", "1" });
    T_ASSERT(sms_ask(SMS_GUEST, sms_dim_alpha) > 0);
    T_EQ(sms_ask(SMS_GUEST, sms_blocked), 1);
    T_EQ(sms_ask(SMS_HOST, sms_dim_alpha), 0);
    T_EQ(sms_ask(SMS_HOST, sms_blocked), 0);
    T_ASSERT(!level.modal_paused);

    /* A frame's view pass keeps each machine's own dim state intact. */
    globals.RunFrame();
    T_ASSERT(sms_ask(SMS_GUEST, sms_dim_alpha) > 0);
    T_EQ(sms_ask(SMS_HOST, sms_dim_alpha), 0);

    /* Close guest menu and open host menu: now only the host is dimmed. */
    sms_cmd(SMS_GUEST, 2, (cstring_t[]){ "pause", "0" });
    sms_cmd(SMS_HOST, 2, (cstring_t[]){ "pause", "1" });
    T_ASSERT(sms_ask(SMS_HOST, sms_dim_alpha) > 0);
    T_EQ(sms_ask(SMS_HOST, sms_blocked), 1);
    T_EQ(sms_ask(SMS_GUEST, sms_dim_alpha), 0);
    T_EQ(sms_ask(SMS_GUEST, sms_blocked), 0);
    sms_cmd(SMS_HOST, 2, (cstring_t[]){ "pause", "0" });

    /* A script dialog dims both machines and clicking it on the guest clears both. */
    jassDialog_t *dlg = G_JassDialogCreate();
    jassDialogButton_t *btn = G_JassDialogAddButton(dlg, "OK", 0);
    G_JassDialogDisplay(&g_edicts[0].client->ps, dlg, true);
    T_ASSERT(sms_ask(SMS_HOST, sms_dim_alpha) > 0);
    T_ASSERT(sms_ask(SMS_GUEST, sms_dim_alpha) > 0);
    globals.ClientView(&g_edicts[0], SMS_GUEST, CLIENT_VIEW_ENTER);
    G_JassDialogClick(&g_edicts[0], dlg->id, btn->id);
    globals.ClientView(&g_edicts[0], SMS_GUEST, CLIENT_VIEW_EXIT);
    T_EQ(sms_ask(SMS_HOST, sms_dim_alpha), 0);
    T_EQ(sms_ask(SMS_GUEST, sms_dim_alpha), 0);
    G_JassDialogDestroy(dlg);
    sms_end();
}

static int sms_camp_model(cstring_t path) { (void)path; return 101; }

/* Formation movement and creep camp visibility stay independent per machine in co-op. */
TEST(wc3_shared_modal_switches, each_machine_has_its_own_formation_and_creep_camp_switches) {
    static char const misc_cfg[] =
        "[Misc]\nCreepCampPathingCellDistance=10\n"
        "[Minimap]\nMinimapMiddleCampThreshold=7\nMinimapToughCampThreshold=12\nMinimapMiddleCampScale=1.5\n"
        "MinimapWeakCampColor=255,1,201,2\nMinimapMiddleCampColor=255,250,120,3\nMinimapToughCampColor=255,210,4,5\n";
    static char const skin_cfg[] =
        "[Default]\nMinimapResource=UI\\Minimap\\MiniMap-Goldmine.mdl\n"
        "MinimapNeutral=UI\\Minimap\\MiniMap-NeutralBuilding.mdl\n"
        "MinimapCreepCamp=UI\\Minimap\\MiniMap-CreepLoc-Small.mdl\n"
        "MinimapCreepCampTough=UI\\Minimap\\MiniMap-CreepLoc-Large.mdl\n";
    static UnitBalance_t creep_bal = { .level = 3 };
    stbIniCache_t saved_misc, saved_theme;
    int (*saved_model)(cstring_t);

    sms_begin();
    ((mapInfo_t *)level.mapinfo)->flags |= masked_area_are_partially_visible;
    saved_misc = game.config.misc; saved_theme = game.config.theme;
    game.config.misc = (stbIniCache_t){ 0 }; game.config.theme = (stbIniCache_t){ 0 };
    T_ASSERT(Stb_IniCacheLoadBuffer(&game.config.misc, misc_cfg));
    T_ASSERT(Stb_IniCacheLoadBuffer(&game.config.theme, skin_cfg));
    saved_model = game_test_media.ModelIndex;
    game_test_media.ModelIndex = sms_camp_model;

    sms_client_begin(SMS_HOST);
    sms_client_begin(SMS_GUEST);

    T_EQ(sms_ask(SMS_HOST, sms_formation), 1);
    T_EQ(sms_ask(SMS_GUEST, sms_formation), 1);
    sms_cmd(SMS_GUEST, 1, (cstring_t[]){ "formation" });
    T_EQ(sms_ask(SMS_GUEST, sms_formation), 0);
    T_EQ(sms_ask(SMS_HOST, sms_formation), 1);

    /* A remembered fogged creep camp marker is hidden only for the machine that toggled camps off. */
    G_MinimapMarkersReset();
    G_FowInit();
    G_FowConnectPlayer(0);
    G_FowUpdate();
    edict_t *creep = alloc_test_unit(MAKEFOURCC('n','g','n','o'), 600.0f, 600.0f);
    creep->s.player = PLAYER_NEUTRAL_AGGRESSIVE;
    creep->svflags |= SVF_MONSTER;
    creep->s.model = 1;
    creep->data.UnitBalance = &creep_bal;
    creep->health.value = creep->health.max_value = 240.0f;
    gi.LinkEntity(creep);
    G_CreepGuardInit(creep);
    globals.RunFrame();

    edict_t *marker = NULL;
    FILTER_EDICTS(e, G_MinimapMarkerContact(e) == WC3_MINIMAP_CONTACT_CREEP_CAMP) { marker = e; break; }
    T_NOT_NULL(marker);
    if (marker) {
        globals.ClientView(&g_edicts[0], SMS_HOST, CLIENT_VIEW_ENTER);
        T_ASSERT(G_SnapshotCanSeeEntity(0, marker));
        globals.ClientView(&g_edicts[0], SMS_HOST, CLIENT_VIEW_EXIT);
        globals.ClientView(&g_edicts[0], SMS_GUEST, CLIENT_VIEW_ENTER);
        T_ASSERT(G_SnapshotCanSeeEntity(0, marker));
        globals.ClientView(&g_edicts[0], SMS_GUEST, CLIENT_VIEW_EXIT);

        sms_cmd(SMS_GUEST, 1, (cstring_t[]){ "creepcamps" });
        globals.ClientView(&g_edicts[0], SMS_GUEST, CLIENT_VIEW_ENTER);
        T_ASSERT(!G_SnapshotCanSeeEntity(0, marker));
        globals.ClientView(&g_edicts[0], SMS_GUEST, CLIENT_VIEW_EXIT);
        globals.ClientView(&g_edicts[0], SMS_HOST, CLIENT_VIEW_ENTER);
        T_ASSERT(G_SnapshotCanSeeEntity(0, marker));
        globals.ClientView(&g_edicts[0], SMS_HOST, CLIENT_VIEW_EXIT);
    }

    game_test_media.ModelIndex = saved_model;
    Stb_IniCacheFree(&game.config.misc); Stb_IniCacheFree(&game.config.theme);
    game.config.misc = saved_misc; game.config.theme = saved_theme;
    G_FowShutdown();
    sms_end();
}

/* Menu isolation and the two minimap switches survive a guest rejoin and a mission change. */
TEST(wc3_shared_modal_switches, menu_and_switches_survive_rejoin_and_next_mission) {
    sms_begin();
    sms_client_begin(SMS_HOST);
    sms_client_begin(SMS_GUEST);

    sms_cmd(SMS_HOST, 1, (cstring_t[]){ "formation" });
    sms_cmd(SMS_GUEST, 2, (cstring_t[]){ "pause", "1" });
    sms_cmd(SMS_GUEST, 1, (cstring_t[]){ "formation" });
    sms_cmd(SMS_GUEST, 1, (cstring_t[]){ "creepcamps" });

    /* Guest drops mid-mission with F10 open and both switches off; host keeps its own switch and stays un-dimmed. */
    globals.ClientView(&g_edicts[0], SMS_GUEST, CLIENT_VIEW_GONE);
    T_EQ(sms_ask(SMS_HOST, sms_formation), 0);
    T_EQ(sms_ask(SMS_HOST, sms_dim_alpha), 0);

    /* Host opens F10 while guest rejoins: rejoined guest starts clean (un-dimmed, switches on) and host stays dimmed. */
    sms_cmd(SMS_HOST, 2, (cstring_t[]){ "pause", "1" });
    sms_client_begin(SMS_GUEST);
    T_EQ(sms_ask(SMS_GUEST, sms_dim_alpha), 0);
    T_EQ(sms_ask(SMS_GUEST, sms_formation), 1);
    T_ASSERT(sms_ask(SMS_HOST, sms_dim_alpha) > 0);
    T_EQ(sms_ask(SMS_HOST, sms_formation), 0);
    sms_cmd(SMS_HOST, 2, (cstring_t[]){ "pause", "0" });

    /* Next mission resets views and both switches; both machines still keep independent menus and switches. */
    G_ResetClientViews();
    G_SetFormationOn(-1, true);
    G_SetCreepCampMarkersShown(-1, true);
    g_edicts[0].client->modal_flags = 0;
    sms_client_begin(SMS_HOST);
    sms_client_begin(SMS_GUEST);
    sms_cmd(SMS_GUEST, 2, (cstring_t[]){ "pause", "1" });
    sms_cmd(SMS_GUEST, 1, (cstring_t[]){ "formation" });
    T_ASSERT(sms_ask(SMS_GUEST, sms_dim_alpha) > 0);
    T_EQ(sms_ask(SMS_HOST, sms_dim_alpha), 0);
    T_EQ(sms_ask(SMS_GUEST, sms_formation), 0);
    T_EQ(sms_ask(SMS_HOST, sms_formation), 1);
    sms_end();
}
#endif
