#ifdef BZ_TESTS
#include "t_utils.h"
#include "world/effect_sight.h"

extern void ai_train_build(edict_t *ent);

static char const hrp_arev_cfg[] =
    "[Arev]\n"
    "Targetart=Revive\\Human.mdx,Revive\\Orc.mdx,Revive\\Undead.mdx,Revive\\NightElf.mdx,Revive\\Demon.mdx\n";

static char const hrp_misc_cfg[] =
    "[Misc]\nReviveBaseFactor=.40\nReviveLevelFactor=.10\nReviveBaseLumberFactor=0\n"
    "ReviveLumberLevelFactor=0\nReviveMaxFactor=4.0\nReviveTimeFactor=0.65\nReviveMaxTimeFactor=2.0\n";

static char const hrp_unit_data[] =
    "ID;PWXL;N;E\nB;X4;Y8;D0\n"
    "C;X1;Y1;K\"unitID\"\nC;X4;K\"race\"\n"
    "C;X1;Y2;K\"Hamg\"\nC;X4;K\"human\"\n"
    "C;X1;Y3;K\"Obla\"\nC;X4;K\"orc\"\n"
    "C;X1;Y4;K\"Udea\"\nC;X4;K\"undead\"\n"
    "C;X1;Y5;K\"Edem\"\nC;X4;K\"nightelf\"\n"
    "C;X1;Y6;K\"Npbm\"\nC;X4;K\"creeps\"\n"
    "C;X1;Y7;K\"Hvsh\"\nC;X4;K\"naga\"\n"
    "C;X1;Y8;K\"halt\"\nC;X4;K\"human\"\nE\n";

static char const hrp_balance[] =
    "ID;PWXL;N;E\nB;X5;Y8;D0\n"
    "C;X1;Y1;K\"unitBalanceID\"\nC;X2;K\"realHP\"\nC;X3;K\"bldtm\"\nC;X4;K\"isbldg\"\nC;X5;K\"fused\"\n"
    "C;X1;Y2;K\"Hamg\"\nC;X2;K500\nC;X3;K55\nC;X5;K5\n"
    "C;X1;Y3;K\"Obla\"\nC;X2;K550\nC;X3;K55\nC;X5;K5\n"
    "C;X1;Y4;K\"Udea\"\nC;X2;K650\nC;X3;K55\nC;X5;K5\n"
    "C;X1;Y5;K\"Edem\"\nC;X2;K575\nC;X3;K55\nC;X5;K5\n"
    "C;X1;Y6;K\"Npbm\"\nC;X2;K625\nC;X3;K55\nC;X5;K5\n"
    "C;X1;Y7;K\"Hvsh\"\nC;X2;K500\nC;X3;K55\nC;X5;K5\n"
    "C;X1;Y8;K\"halt\"\nC;X2;K900\nC;X3;K60\nC;X4;K1\nE\n";

static struct {
    char model[128];
    uint32_t model_calls;
    uint32_t pings;
    edict_t *ping_to;
    uint32_t ping_flags;
} hrp_seen;

static int hrp_model_index(cstring_t name) {
    int (*saved)(cstring_t) = game_test_media.ModelIndex;
    int idx;

    if (name && strstr(name, "Revive\\")) {
        strlcpy(hrp_seen.model, name, sizeof(hrp_seen.model));
        hrp_seen.model_calls++;
    }
    game_test_media.ModelIndex = NULL;
    idx = G_RegisterModel("TestUI\\Models\\anim_pulse.mdx");
    game_test_media.ModelIndex = saved;
    return idx;
}

static void hrp_ping(edict_t *to, vec2_t const *pos, float duration, color32_t color, uint32_t flags) {
    (void)pos; (void)duration; (void)color;
    hrp_seen.pings++;
    hrp_seen.ping_to = to;
    hrp_seen.ping_flags = flags;
}

typedef struct {
    slkTestData_t *data, *old_data, *bal, *old_bal;
    stbIniCache_t old_misc;
    __typeof__(gi.MinimapPing) old_ping;
    int (*old_model)(cstring_t);
    gameClient_t clients[3];
    gameClient_t *entity_client[3];
} hrpFix_t;

static void hrp_begin(hrpFix_t *f) {
    reset_entities();
    setup_test_world();
    level.time = 1000;
    f->data = parse_slk_string(hrp_unit_data);
    f->bal = parse_slk_string(hrp_balance);
    f->old_data = G_SetSLKRows("UnitData", f->data);
    f->old_bal = G_SetSLKRows("UnitBalance", f->bal);
    f->old_misc = game.config.misc;
    game.config.misc = (stbIniCache_t){ 0 };
    T_ASSERT(Stb_IniCacheLoadBuffer(&game.config.misc, hrp_misc_cfg));
    T_ASSERT(G_TestPushAbilityConfig(hrp_arev_cfg));
    FOR_LOOP(i, 3) {
        f->clients[i] = game.clients[i];
        f->entity_client[i] = g_edicts[i].client;
        game.clients[i] = (gameClient_t){ .connected = true, .ps = { .number = i, .race = kPlayerRaceHuman },
                                          .jass = { .handicap_revive = 1.0f } };
        g_edicts[i].inuse = true;
        g_edicts[i].client = &game.clients[i];
    }
    f->old_ping = gi.MinimapPing;
    f->old_model = game_test_media.ModelIndex;
    gi.MinimapPing = hrp_ping;
    game_test_media.ModelIndex = hrp_model_index;
    memset(&hrp_seen, 0, sizeof(hrp_seen));
}

static void hrp_end(hrpFix_t *f) {
    game_test_media.ModelIndex = f->old_model;
    gi.MinimapPing = f->old_ping;
    FOR_LOOP(i, 3) {
        game.clients[i] = f->clients[i];
        g_edicts[i].client = f->entity_client[i];
    }
    G_TestPopAbilityConfig();
    Stb_IniCacheFree(&game.config.misc);
    game.config.misc = f->old_misc;
    G_SetSLKRows("UnitData", f->old_data);
    G_SetSLKRows("UnitBalance", f->old_bal);
    free_slk_rows(f->data);
    free_slk_rows(f->bal);
    reset_entities();
    setup_test_world();
}

static edict_t *hrp_dead_hero(uint32_t id, uint32_t player, float x, float y) {
    edict_t *h = alloc_test_unit(id, x, y);
    h->s.player = player;
    h->svflags |= SVF_MONSTER | SVF_DEADMONSTER;
    h->s.flags |= EF_NOT_SELECTABLE;
    h->s.renderfx |= RF_HIDDEN;
    h->data.UnitData = G_UnitData(id);
    h->data.UnitBalance = G_UnitBalance(id);
    h->health.max_value = 500.0f;
    h->health.value = 0.0f;
    h->stand = unit_stand;
    if (!h->sound) h->sound = G_AllocSounds();
    *h->sound = (unitSounds_t){ .num_ready = 1, .ready = { 42 } };
    G_AddRevival(h)->awaiting = true;
    gi.LinkEntity(h);
    return h;
}

static edict_t *hrp_find_effect_on(edict_t const *hero, uint32_t *total) {
    edict_t *found = NULL;
    uint32_t n = 0;
    FILTER_EDICTS(e, e->unit_flags & UNIT_FLAG_SPECIAL_EFFECT) {
        n++;
        if (e->goalentity == hero) found = e;
    }
    if (total) *total = n;
    return found;
}

TEST(wc3_hero_revive_presentation, revive_hero_selects_hero_race_beam_ready_and_owner_ring) {
    static struct { uint32_t id; cstring_t expected; } const cases[] = {
        { MAKEFOURCC('H','a','m','g'), "Revive\\Human.mdx" },
        { MAKEFOURCC('O','b','l','a'), "Revive\\Orc.mdx" },
        { MAKEFOURCC('U','d','e','a'), "Revive\\Undead.mdx" },
        { MAKEFOURCC('E','d','e','m'), "Revive\\NightElf.mdx" },
        { MAKEFOURCC('N','p','b','m'), "Revive\\Demon.mdx" },
        { MAKEFOURCC('H','v','s','h'), "Revive\\Demon.mdx" },
    };
    hrpFix_t f;
    hrp_begin(&f);
    FOR_LOOP(i, sizeof(cases) / sizeof(*cases)) {
        edict_t *h = hrp_dead_hero(cases[i].id, 0, 0.0f, 0.0f);
        memset(&hrp_seen, 0, sizeof(hrp_seen));
        /* Call JASS ReviveHero directly on the prepared Hero via a helper function. */
        T_ASSERT(run_test_jass(
            "function DoRevive takes unit h, boolean fx returns boolean\n"
            "  return ReviveHero(h, 128.0, 64.0, fx)\n"
            "endfunction\n"
            "function main takes nothing returns nothing\nendfunction\n"));
        jass_pushfunction(level.vm, jass_functionbyname(level.vm, "DoRevive"));
        jass_pushlighthandle(level.vm, h, "unit");
        jass_pushboolean(level.vm, true);
        jass_call(level.vm, 2);
        T_ASSERT(!jass_rterror_pending(level.vm));
        T_ASSERT(jass_toboolean(level.vm, -1));

        T_EQ(hrp_seen.model_calls, 1u);
        T_STREQ(hrp_seen.model, cases[i].expected);
        T_EQ(hrp_seen.pings, 1u);
        T_ASSERT(hrp_seen.ping_to == &g_edicts[0]);
        T_ASSERT(hrp_seen.ping_flags & MINIMAP_PING_REMEMBER);
        T_EQ(h->sound->owner_pending, 42);

        edict_t *fx = hrp_find_effect_on(h, NULL);
        T_NOT_NULL(fx);
        if (fx) {
            T_EQ(fx->movetype, MOVETYPE_LINK);
            T_ASSERT(fx->s.flags & EF_NAMED_ATTACHMENT);
            G_FreeEdict(fx);
        }
        G_FreeEdict(h);
    }
    hrp_end(&f);
}

TEST(wc3_hero_revive_presentation, revive_hero_false_and_loc_honor_eyecandy_flag) {
    hrpFix_t f;
    edict_t *ha, *hb;
    uint32_t total = 0;

    hrp_begin(&f);
    ha = hrp_dead_hero(MAKEFOURCC('H','a','m','g'), 0, 0.0f, 0.0f);
    hb = hrp_dead_hero(MAKEFOURCC('O','b','l','a'), 0, 0.0f, 0.0f);
    T_ASSERT(run_test_jass(
        "function DoRevive takes unit h, boolean fx returns boolean\n"
        "  return ReviveHero(h, 64.0, 64.0, fx)\n"
        "endfunction\n"
        "function DoReviveLoc takes unit h, boolean fx returns boolean\n"
        "  local location p = Location(96.0, 32.0)\n"
        "  local boolean ok = ReviveHeroLoc(h, p, fx)\n"
        "  call RemoveLocation(p)\n"
        "  return ok\n"
        "endfunction\n"
        "function main takes nothing returns nothing\nendfunction\n"));

    jass_pushfunction(level.vm, jass_functionbyname(level.vm, "DoRevive"));
    jass_pushlighthandle(level.vm, ha, "unit");
    jass_pushboolean(level.vm, false);
    jass_call(level.vm, 2);
    T_ASSERT(jass_toboolean(level.vm, -1));
    T_EQ(hrp_seen.model_calls, 0u);
    T_EQ(hrp_seen.pings, 0u);
    T_EQ(ha->sound->owner_pending, 0);
    T_NULL(hrp_find_effect_on(ha, &total));
    T_EQ(total, 0u);

    /* Calling ReviveHero(..., true) on an already-living Hero emits nothing. */
    jass_pushfunction(level.vm, jass_functionbyname(level.vm, "DoRevive"));
    jass_pushlighthandle(level.vm, ha, "unit");
    jass_pushboolean(level.vm, true);
    jass_call(level.vm, 2);
    T_ASSERT(!jass_toboolean(level.vm, -1));
    T_EQ(hrp_seen.model_calls, 0u);
    T_EQ(hrp_seen.pings, 0u);

    /* ReviveHeroLoc(..., true) presents the Orc Hero's beam, Ready voice, and owner ring. */
    jass_pushfunction(level.vm, jass_functionbyname(level.vm, "DoReviveLoc"));
    jass_pushlighthandle(level.vm, hb, "unit");
    jass_pushboolean(level.vm, true);
    jass_call(level.vm, 2);
    T_ASSERT(jass_toboolean(level.vm, -1));
    T_EQ(hrp_seen.model_calls, 1u);
    T_STREQ(hrp_seen.model, "Revive\\Orc.mdx");
    T_EQ(hrp_seen.pings, 1u);
    T_EQ(hb->sound->owner_pending, 42);
    hrp_end(&f);
}

TEST(wc3_hero_revive_presentation, altar_revival_plays_hero_race_beam_ready_and_owner_ring) {
    hrpFix_t f;
    edict_t *altar, *hero;
    revival_t *rev;

    hrp_begin(&f);
    altar = alloc_test_unit(MAKEFOURCC('h','a','l','t'), -128.0f, 0.0f);
    altar->s.player = 0;
    altar->svflags |= SVF_MONSTER;
    altar->movetype = MOVETYPE_NONE;
    altar->collision = 64.0f;
    altar->data.UnitData = G_UnitData(MAKEFOURCC('h','a','l','t'));
    altar->data.UnitBalance = G_UnitBalance(MAKEFOURCC('h','a','l','t'));
    altar->health.value = altar->health.max_value = 900.0f;
    altar->stand = unit_stand;
    gi.LinkEntity(altar);

    /* Orc Hero revived at a Human Altar owned by a Human player -> Hero's race (Orc) picks the beam. */
    hero = hrp_dead_hero(MAKEFOURCC('O','b','l','a'), 0, -128.0f, 0.0f);
    hero->collision = 16.0f;
    rev = G_GetRevival(hero);
    rev->reviving = true;
    rev->producer = altar;
    rev->progress = 1000.0f;
    altar->build = hero;

    ai_train_build(altar);

    T_ASSERT(!(hero->svflags & SVF_DEADMONSTER));
    T_EQ(hrp_seen.model_calls, 1u);
    T_STREQ(hrp_seen.model, "Revive\\Orc.mdx");
    T_EQ(hrp_seen.pings, 1u);
    T_ASSERT(hrp_seen.ping_to == &g_edicts[0]);
    T_ASSERT(hrp_seen.ping_flags & MINIMAP_PING_REMEMBER);
    T_EQ(hero->sound->owner_pending, 42);
    T_NOT_NULL(hrp_find_effect_on(hero, NULL));
    hrp_end(&f);
}

TEST(wc3_hero_revive_presentation, enemy_revive_beam_is_seen_in_sight_hidden_in_fog_and_only_owner_pings) {
    hrpFix_t f;
    edict_t *enemy, *spotter, *fx;

    hrp_begin(&f);
    G_FowInit();
    G_FowConnectPlayer(0);
    G_FowConnectPlayer(2);
    enemy = hrp_dead_hero(MAKEFOURCC('H','a','m','g'), 2, 1024.0f, 1024.0f);
    T_ASSERT(run_test_jass(
        "function DoReviveAt takes unit h, real x, real y returns boolean\n"
        "  return ReviveHero(h, x, y, true)\n"
        "endfunction\n"
        "function main takes nothing returns nothing\nendfunction\n"));
    jass_pushfunction(level.vm, jass_functionbyname(level.vm, "DoReviveAt"));
    jass_pushlighthandle(level.vm, enemy, "unit");
    jass_pushnumber(level.vm, 1024.0f);
    jass_pushnumber(level.vm, 1024.0f);
    jass_call(level.vm, 3);
    T_ASSERT(jass_toboolean(level.vm, -1));

    /* Only Player 2 (the owner) gets the minimap ring. */
    T_EQ(hrp_seen.pings, 1u);
    T_ASSERT(hrp_seen.ping_to == &g_edicts[2]);
    fx = hrp_find_effect_on(enemy, NULL);
    T_NOT_NULL(fx);
    if (!fx) { hrp_end(&f); return; }

    /* Player 0 has no vision at (1024, 1024) -> beam hidden from Player 0, visible to owner Player 2. */
    G_FowUpdate();
    T_ASSERT(!G_EffectInSnapshot(0, fx));
    T_ASSERT(G_EffectInSnapshot(2, fx));

    /* Give Player 0 a spotter beside the revived enemy -> Player 0 now sees the beam. */
    spotter = alloc_test_unit(MAKEFOURCC('H','a','m','g'), 900.0f, 1024.0f);
    spotter->s.player = 0;
    spotter->svflags |= SVF_MONSTER;
    spotter->health.value = spotter->health.max_value = 500.0f;
    spotter->runtime.sight_radius.day = spotter->runtime.sight_radius.night = 800;
    gi.LinkEntity(spotter);
    G_FowUpdate();
    T_ASSERT(G_EffectInSnapshot(0, fx));
    hrp_end(&f);
}

#endif
