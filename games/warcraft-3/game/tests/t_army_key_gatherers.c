#ifdef BZ_TESTS
/* The army key and a Ghoul that has cut wood (player/select_army.c, docs/games/warcraft-3/army-key.md): it stays at the
 * trees while it gathers and belongs to the army from its next order on. It keeps its last tree (resource_goal) for a
 * later harvest, which had it count as gathering for good. */
#include "test.h"
#include "t_utils.h"
#include "guard_terrain.h"
#include "../player/select_army.h"
#include "../skills/s_skills.h"

void harvest_start(edict_t *self, edict_t *target);
void SP_monster_tree(edict_t *self);

static UnitBalance_t const akg_balance = { .type = "undead", .speed = 270.0f };
static UnitAbilities_t const akg_abilities = { .abilList = "Ahrl" };

static void akg_frames(uint32_t frames) {
    FOR_LOOP(i, frames) level.time += FRAMETIME, globals.RunFrame();
}

/* A Ghoul at (0, 0), sent to the tree beside it. */
static edict_t *akg_begin(edict_t **tree) {
    reset_entities(), setup_test_world(), guard_terrain();
    level.time = 1000;
    T_ASSERT(run_test_jass("function main takes nothing returns nothing\nendfunction\n"));
    level.started = level.scriptsStarted = true;
    edict_t *ghoul = alloc_test_unit(MAKEFOURCC('h', 'f', 'o', 'o'), 0, 0);
    ghoul->svflags |= SVF_MONSTER, ghoul->s.flags |= EF_UNIT, ghoul->s.player = 0;
    ghoul->data.UnitBalance = &akg_balance, ghoul->data.UnitAbilities = &akg_abilities;
    ghoul->unit_state->attack1.type = ATK_NORMAL;
    ghoul->movetype = MOVETYPE_STEP, ghoul->stand = unit_stand;
    ghoul->health.value = ghoul->health.max_value = 340;
    unit_stand(ghoul);
    *tree = alloc_test_unit(MAKEFOURCC('L', 'T', 'l', 't'), 20, 0);
    SP_monster_tree(*tree);
    akg_frames(1);
    T_ASSERT(G_UnitIsArmy(ghoul));
    harvest_start(ghoul, *tree);
    akg_frames(2);
    T_ASSERT(!G_UnitIsArmy(ghoul));
    return ghoul;
}

static void akg_ordered(cstring_t order, bool point) {
    edict_t *tree, *ghoul = akg_begin(&tree);
    S_SetCarriedResource(ghoul, RETURN_RESOURCE_LUMBER, 10); /* wood in its hands does not matter */
    if (point) T_ASSERT(unit_issueorder(ghoul, order, &MAKE(vec2_t, 300, 300)));
    else T_ASSERT(unit_issueimmediateorder(ghoul, order));
    akg_frames(2);
    T_ASSERT(ghoul->orders->resource_goal == tree); /* still knows its tree */
    T_ASSERT(G_UnitIsArmy(ghoul));
    S_SetCarriedResource(ghoul, RETURN_RESOURCE_LUMBER, 0); /* with a full load and no mill it would stand */
    harvest_start(ghoul, tree);
    akg_frames(2);
    T_ASSERT(!G_UnitIsArmy(ghoul)); /* back at work */
    reset_entities();
}

TEST(wc3_army_key_gatherers, a_stopped_ghoul_belongs_to_the_army) { akg_ordered("stop", false); }
TEST(wc3_army_key_gatherers, one_on_hold_position_does) { akg_ordered("holdposition", false); }
TEST(wc3_army_key_gatherers, one_sent_away_does) { akg_ordered("move", true); }
TEST(wc3_army_key_gatherers, one_sent_to_attack_does) { akg_ordered("attack", true); }

#endif
