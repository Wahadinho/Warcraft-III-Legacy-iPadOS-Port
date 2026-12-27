/*
 * gathering.c - which units gather, as the snapshot tells it (EF_GATHERING): the army key leaves a Ghoul at the trees
 * out (docs/games/warcraft-3/army-key.md), and so can the client's drag box.
 */
#include "s_skills.h"
#include "gathering.h"

/* Whether a unit gathers now, by what it does and not by its resource_goal: a unit keeps that after it is told to stop,
 * walk or attack, so a Ghoul that once cut a tree counted as one at the trees for good and the army key left it out. */
static bool unit_gathers(edict_t const *unit) {
    if (!unit->currentmove) return false;
    __typeof__(unit->currentmove->proc) const proc = unit->currentmove->proc;
    if (proc == CAbilityHarvest || proc == CAbilityGoldMine || proc == CAbilityWispHarvest || proc == CAbilityAcolyteHarvest)
        return true;
    /* a Wisp on its way into an Entangled Gold Mine boards it, as others do a Burrow */
    edict_t const *goal = unit->orders ? unit->orders->resource_goal : NULL;
    return proc == CAbilityBattlestations && goal && goal->inuse && (goal->s.flags & EF_RESOURCE_SOURCE);
}

/* The client needs only this recipient-safe activity bit for the gamepad
 * bulk-select filter; do not replicate a unit's target or order details. */
void G_UpdateGatheringFlags(void) {
    FILTER_EDICTS(unit, unit->inuse && (unit->s.flags & EF_UNIT)) {
        if (unit_gathers(unit)) unit->s.flags |= EF_GATHERING;
        else unit->s.flags &= ~EF_GATHERING;
    }
}
