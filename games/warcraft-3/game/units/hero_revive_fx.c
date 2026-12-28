#include "units/hero_revive_fx.h"

/* Index into [Arev].Targetart (CommonAbilityFunc.txt: Human, Orc, Undead, NightElf, Demon).
 * Measured in 1.29.2 (#3469): the Hero's own UnitData.race picks the beam, not the player's
 * race, and Creeps/Naga/other races fall through to slot 4 (ReviveDemon). */
static uint32_t hero_revive_art_index(edict_t const *hero) {
    unitRace_t const race = hero && hero->data.UnitData
        ? WC3_RaceFromString(hero->data.UnitData->race) : RACE_UNKNOWN;
    switch (race) {
        case RACE_HUMAN:    return 0;
        case RACE_ORC:      return 1;
        case RACE_UNDEAD:   return 2;
        case RACE_NIGHTELF: return 3;
        default:            return 4;
    }
}

/* Retail 1.29.2 (#3469): Altar revival and ReviveHero/ReviveHeroLoc with doEyecandy=true attach
 * the Hero-race Arev Targetart beam (carrying SNDXAHRV on the four melee races) to the Hero's
 * origin, queue the Hero's Ready voice line, and emit an owner-only green minimap ring. */
void G_HeroPresentRevival(edict_t *hero) {
    if (!hero || !hero->inuse || !G_UnitIsHero(hero)) return;
    G_SpawnAbilityEffectTarget(MAKEFOURCC('A', 'r', 'e', 'v'), WC3_EFFECT_TARGET,
                               hero_revive_art_index(hero), hero, "origin", true);
    G_QueueReadySound(hero);
    G_SendOwnerMinimapAlert(hero);
}
