#ifdef BZ_TESTS
/* #3461: Amulet of Spell Shield (spsh/ANss), Scroll of Animate Dead (sand/AIan), and the five flags + Battle Standard
 * (flag/nflg/oflg/uflg/btst -> AIfm/AIfn/AIfo/AIfe/AIfx). Measured in 1.29.2 with stock-items-3461.j and -3461b.j. */
#include "t_utils.h"
#include "../skills/s_skills.h"

static char const sif_ability_slk[] =
    "ID;PWXL;N;E\n"
    "C;Y1;X1;K\"alias\"\nC;X2;K\"code\"\nC;X3;K\"levels\"\nC;X4;K\"item\"\nC;X5;K\"targs1\"\nC;X6;K\"Rng1\"\n"
    "C;X7;K\"Area1\"\nC;X8;K\"Dur1\"\nC;X9;K\"HeroDur1\"\nC;X10;K\"Cool1\"\nC;X11;K\"DataA1\"\nC;X12;K\"DataB1\"\n"
    "C;X13;K\"DataC1\"\nC;X14;K\"DataD1\"\nC;X15;K\"DataE1\"\nC;X16;K\"BuffID1\"\n"
    "C;Y2;X1;K\"AInv\"\nC;X2;K\"AInv\"\nC;X3;K1\nC;X4;K0\nC;X5;K\"_\"\nC;X11;K6\nC;X13;K1\nC;X14;K1\nC;X15;K1\n"
    "C;Y3;X1;K\"ANss\"\nC;X2;K\"ANss\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"_\"\nC;X10;K40\nC;X16;K\"BNss\"\n"
    "C;Y4;X1;K\"AIan\"\nC;X2;K\"AIan\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"air,ground,dead\"\nC;X6;K400\nC;X7;K900\n"
    "C;X8;K40\nC;X9;K40\nC;X11;K6\nC;X12;K1\nC;X16;K\"BUan\"\n"
    "C;Y5;X1;K\"AIfl\"\nC;X2;K\"AIfl\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"_\"\n"
    "C;Y6;X1;K\"AIfm\"\nC;X2;K\"AIfm\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"_\"\n"
    "C;Y7;X1;K\"AIfn\"\nC;X2;K\"AIfn\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"_\"\n"
    "C;Y8;X1;K\"AIfo\"\nC;X2;K\"AIfo\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"_\"\n"
    "C;Y9;X1;K\"AIfe\"\nC;X2;K\"AIfe\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"_\"\n"
    "C;Y10;X1;K\"AIfx\"\nC;X2;K\"AIfl\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"_\"\n"
    "C;Y11;X1;K\"AIt6\"\nC;X2;K\"AIat\"\nC;X3;K1\nC;X4;K1\nC;X5;K\"_\"\nC;X11;K6\n"
    "C;Y12;X1;K\"AHtb\"\nC;X2;K\"AHtb\"\nC;X3;K1\nC;X4;K0\nC;X5;K\"air,ground,enemy,organic\"\nC;X6;K600\n"
    "C;X8;K5\nC;X9;K3\nC;X10;K9\nC;X11;K100\nC;X16;K\"BPSE\"\nE\n";

static char const sif_item_slk[] =
    "ID;PWXL;N;E\n"
    "C;Y1;X1;K\"itemID\"\nC;X2;K\"file\"\nC;X3;K\"abilList\"\nC;X4;K\"cooldownID\"\nC;X5;K\"uses\"\n"
    "C;X6;K\"usable\"\nC;X7;K\"perishable\"\nC;X8;K\"droppable\"\nC;X9;K\"drop\"\n"
    "C;Y2;X1;K\"spsh\"\nC;X2;K\"item.mdl\"\nC;X3;K\"ANss\"\nC;X4;K\"ANss\"\nC;X5;K0\nC;X6;K0\nC;X7;K0\nC;X8;K1\nC;X9;K0\n"
    "C;Y3;X1;K\"sand\"\nC;X2;K\"item.mdl\"\nC;X3;K\"AIan\"\nC;X4;K\"AIan\"\nC;X5;K1\nC;X6;K1\nC;X7;K1\nC;X8;K1\nC;X9;K0\n"
    "C;Y4;X1;K\"flag\"\nC;X2;K\"item.mdl\"\nC;X3;K\"AIfm\"\nC;X4;K\"_\"\nC;X5;K0\nC;X6;K0\nC;X7;K0\nC;X8;K1\nC;X9;K1\n"
    "C;Y5;X1;K\"btst\"\nC;X2;K\"item.mdl\"\nC;X3;K\"AIfx\"\nC;X4;K\"_\"\nC;X5;K0\nC;X6;K0\nC;X7;K0\nC;X8;K1\nC;X9;K1\n"
    "C;Y6;X1;K\"rat6\"\nC;X2;K\"item.mdl\"\nC;X3;K\"AIt6\"\nC;X4;K\"AIat\"\nC;X5;K0\nC;X6;K0\nC;X7;K0\nC;X8;K1\nC;X9;K0\nE\n";

static char const sif_config[] =
    "[ANss]\nCasterart=TestUI\\Models\\anim_pulse.mdx\nCasterattach=origin\n"
    "[AIfm]\nTargetart=TestUI\\Models\\anim_pulse.mdx\nTargetattach=hand,right\n"
    "[AIfx]\nTargetart=TestUI\\Models\\anim_projectile.mdx\nTargetattach=chest\n"
    "[spsh]\nArt=ReplaceableTextures\\CommandButtons\\BTNSpellShieldAmulet.blp\nName=Amulet of Spell Shield\n"
    "[flag]\nArt=ReplaceableTextures\\CommandButtons\\BTNHumanCaptureFlag.blp\nName=Human Flag\n"
    "[btst]\nArt=ReplaceableTextures\\CommandButtons\\BTNOrcBattleStandard.blp\nName=Battle Standard\n"
    "[rat6]\nArt=ReplaceableTextures\\CommandButtons\\BTNClawsOfAttack.blp\nName=Claws of Attack +6\n";

typedef struct {
    slkTestData_t *rows[2], *old[2];
    edict_t *hero, *enemy;
} sifFix_t;

static cstring_t const sif_tables[2] = { "AbilityData", "ItemData" };

static edict_t *sif_unit(uint32_t player, uint32_t class_id, float x, float y) {
    edict_t *unit = alloc_test_unit(class_id, x, y);
    unit->s.player = player;
    unit->svflags |= SVF_MONSTER;
    unit->targtype = TARG_GROUND;
    unit->s.model = 1;
    unit->collision = 16.0f;
    unit->health.value = unit->health.max_value = 650.0f;
    unit->mana.value = unit->mana.max_value = 300.0f;
    unit->stand = unit_stand;
    unit_stand(unit);
    return unit;
}

static void sif_begin(sifFix_t *fix) {
    static UnitAbilities_t inventory = { .abilList = "AInv" };
    char const *const text[2] = { sif_ability_slk, sif_item_slk };
    memset(fix, 0, sizeof(*fix));
    reset_entities();
    setup_test_world();
    level.time = 5000;
    memset(level.alliances, 0, sizeof(level.alliances));
    FOR_LOOP(i, 2) {
        game.clients[i].ps.number = i;
        ((mapInfo_t *)level.mapinfo)->players[i].playerType = kPlayerTypeHuman;
        fix->rows[i] = parse_slk_string(text[i]);
        fix->old[i] = G_SetSLKRows(sif_tables[i], fix->rows[i]);
    }
    T_ASSERT(G_TestPushAbilityConfig(sif_config));
    fix->hero = sif_unit(0, MAKEFOURCC('H','p','a','l'), 0.0f, 0.0f);
    fix->hero->data.UnitAbilities = &inventory;
    G_InitInventory(fix->hero);
    fix->enemy = sif_unit(1, MAKEFOURCC('H','m','k','g'), 200.0f, 0.0f);
}

static void sif_end(sifFix_t *fix) {
    reset_entities();
    G_TestPopAbilityConfig();
    FOR_LOOP(i, 2) {
        G_SetSLKRows(sif_tables[i], fix->old[i]);
        free_slk_rows(fix->rows[i]);
    }
}

static uint32_t sif_count_attached_effects(edict_t const *unit, uint32_t model) {
    uint32_t count = 0;
    FILTER_EDICTS(effect, effect->goalentity == unit && (effect->s.flags & EF_NAMED_ATTACHMENT) &&
                  (!model || effect->s.model == model)) {
        count++;
    }
    return count;
}

TEST(wc3_stock_items_flags, amulet_of_spell_shield_blocks_and_cools_down) {
    sifFix_t fix;
    edict_t *amulet, *direct;
    gameInventoryItem_t slot;
    uint32_t const anss = MAKEFOURCC('A','N','s','s');
    uint32_t const bnss = MAKEFOURCC('B','N','s','s');
    uint32_t const bolt = MAKEFOURCC('A','H','t','b');

    sif_begin(&fix);
    amulet = SP_SpawnAtLocation(MAKEFOURCC('s','p','s','h'), 0, &fix.hero->s.origin2);
    T_ASSERT(G_PickupItem(fix.hero, amulet));
    T_EQ(G_UnitAbilityLevel(fix.hero, anss), 1u);
    T_EQ(G_UnitAbilityLevel(fix.hero, bnss), 0u);
    T_EQ(G_GetInventory(fix.hero, &slot, 1), 1u);
    T_EQ(slot.cooldown_end_time, 0u);

    /* First hostile unit-target spell is blocked, plays Casterart and starts the 40 s item cooldown. */
    T_ASSERT(S_TryBlockSpellShield(fix.enemy, bolt, fix.hero));
    T_EQ(G_GetInventory(fix.hero, &slot, 1), 1u);
    T_ASSERT(slot.cooldown_end_time > level.time);
    T_ASSERT(!S_TryBlockSpellShield(fix.enemy, bolt, fix.hero));

    /* Dropping and re-picking up the amulet clears ability level while dropped but keeps the cooldown on the Hero. */
    T_ASSERT(G_DropItem(fix.hero, 0));
    T_EQ(G_UnitAbilityLevel(fix.hero, anss), 0u);
    T_ASSERT(G_PickupItem(fix.hero, amulet));
    T_EQ(G_UnitAbilityLevel(fix.hero, anss), 1u);
    T_ASSERT(!S_TryBlockSpellShield(fix.enemy, bolt, fix.hero));

    /* After the 40 s cooldown expires, the amulet blocks again; with Rune of Shielding too, ANss goes first. */
    level.time += 40001;
    T_ASSERT(unit_addstatus(fix.hero, "BNss", 1));
    T_ASSERT(S_TryBlockSpellShield(fix.enemy, bolt, fix.hero));
    T_ASSERT(unit_findstatus(fix.hero, bnss) != NULL);
    T_ASSERT(S_TryBlockSpellShield(fix.enemy, bolt, fix.hero));
    T_ASSERT(unit_findstatus(fix.hero, bnss) == NULL);

    /* Direct UnitAddAbility('ANss') also blocks on its own 40 s cooldown. */
    direct = sif_unit(0, MAKEFOURCC('h','f','o','o'), 100.0f, 100.0f);
    T_ASSERT(G_ActorAddSkill(direct, anss));
    T_ASSERT(S_TryBlockSpellShield(fix.enemy, bolt, direct));
    T_ASSERT(!S_TryBlockSpellShield(fix.enemy, bolt, direct));
    level.time += 40001;
    T_ASSERT(S_TryBlockSpellShield(fix.enemy, bolt, direct));
    sif_end(&fix);
}

TEST(wc3_stock_items_flags, scroll_of_animate_dead_raises_invulnerable_timed_corpses) {
    sifFix_t fix;
    edict_t *scroll;
    edict_t *corpses[6];
    uint32_t const aian = MAKEFOURCC('A','I','a','n');
    uint32_t const buan = MAKEFOURCC('B','U','a','n');

    spellTarget_t const none = { .type = SPELL_TARGET_NONE };

    sif_begin(&fix);
    scroll = SP_SpawnAtLocation(MAKEFOURCC('s','a','n','d'), 0, &fix.hero->s.origin2);
    T_ASSERT(G_PickupItem(fix.hero, scroll));
    T_EQ(G_UnitAbilityLevel(fix.hero, aian), 1u);

    /* With no nearby corpses the use fails and keeps the scroll. */
    T_ASSERT(!G_OrderUseItem(fix.hero, scroll, &none));
    T_EQ(G_ItemCharges(scroll), 1u);
    T_EQ(G_InventoryItem(fix.hero, 0), scroll);

    static UnitData_t const corpse_data = { .deathType = UNIT_DEATH_TYPE_RAISE | UNIT_DEATH_TYPE_DECAY };
    FOR_LOOP(i, 6) {
        corpses[i] = sif_unit(1, MAKEFOURCC('h','f','o','o'), 60.0f + 20.0f * (float)i, 0.0f);
        corpses[i]->data.UnitData = &corpse_data;
        unit_die(corpses[i], fix.hero);
    }
    T_ASSERT(G_OrderUseItem(fix.hero, scroll, &none));
    T_EQ(G_ItemCharges(scroll), 0u);
    FOR_LOOP(i, 6) {
        T_ASSERT(!M_IsDead(corpses[i]));
        T_EQ(corpses[i]->s.player, 0u);
        T_ASSERT(G_UnitHasFlag(corpses[i], UNIT_FLAG_INVULNERABLE));
        T_ASSERT(unit_findstatus(corpses[i], buan) != NULL);
    }
    level.time += 39000;
    G_RunEntities();
    FOR_LOOP(i, 6) T_ASSERT(!M_IsDead(corpses[i]));
    level.time += 2000;
    G_RunEntities();
    FOR_LOOP(i, 6) T_ASSERT(M_IsDead(corpses[i]));
    sif_end(&fix);
}

TEST(wc3_stock_items_flags, flags_and_battle_standard_drop_on_death_and_attach_art) {
    sifFix_t fix;
    edict_t *flag, *standard, *claws;
    uint32_t const flag_model = (uint32_t)G_RegisterModel("TestUI\\Models\\anim_pulse.mdx");
    uint32_t const std_model = (uint32_t)G_RegisterModel("TestUI\\Models\\anim_projectile.mdx");

    sif_begin(&fix);
    flag = SP_SpawnAtLocation(MAKEFOURCC('f','l','a','g'), 0, &fix.hero->s.origin2);
    standard = SP_SpawnAtLocation(MAKEFOURCC('b','t','s','t'), 0, &fix.hero->s.origin2);
    claws = SP_SpawnAtLocation(MAKEFOURCC('r','a','t','6'), 0, &fix.hero->s.origin2);
    T_ASSERT(G_PickupItem(fix.hero, flag));
    T_ASSERT(G_PickupItem(fix.hero, standard));
    T_ASSERT(G_PickupItem(fix.hero, claws));

    T_EQ(G_UnitAbilityLevel(fix.hero, MAKEFOURCC('A','I','f','m')), 1u);
    T_EQ(G_UnitAbilityLevel(fix.hero, MAKEFOURCC('A','I','f','x')), 1u);
    T_EQ(G_UnitAbilityLevel(fix.hero, MAKEFOURCC('A','I','t','6')), 1u);
    T_EQ(sif_count_attached_effects(fix.hero, flag_model), 1u);
    T_EQ(sif_count_attached_effects(fix.hero, std_model), 1u);

    /* Dropping the Battle Standard removes its attached art immediately. */
    T_ASSERT(G_DropItem(fix.hero, 1));
    T_EQ(sif_count_attached_effects(fix.hero, std_model), 0u);
    T_EQ(G_UnitAbilityLevel(fix.hero, MAKEFOURCC('A','I','f','x')), 0u);

    /* Re-pickup with explicit SetItemDropOnDeath(standard, false) overrides ItemData.drop. */
    T_ASSERT(G_PickupItem(fix.hero, standard));
    G_GetItem(standard)->drop_on_death_set = true;
    G_GetItem(standard)->drop_on_death = false;

    unit_die(fix.hero, fix.enemy);
    T_ASSERT(G_ItemState(flag)->in_world);
    T_ASSERT(G_ItemState(flag)->carrier == NULL);
    T_EQ(sif_count_attached_effects(fix.hero, flag_model), 0u);
    T_ASSERT(!G_ItemState(standard)->in_world);
    T_EQ(G_ItemState(standard)->carrier, fix.hero);
    T_ASSERT(!G_ItemState(claws)->in_world);
    T_EQ(G_ItemState(claws)->carrier, fix.hero);
    sif_end(&fix);
}

#endif
