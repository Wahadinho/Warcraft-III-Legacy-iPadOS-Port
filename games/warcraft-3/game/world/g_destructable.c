#include "g_local.h"
#include "g_destructable.h"
#include "core/map_media.h"
#include "units/death_timing.h"
#ifdef WC3_SC2API
#include "sc2api/sc2api_server.h"
#endif

#define DESTRUCTABLE_GRID 64.0f // world units; 1.29.2 truncates a destructable's point to this grid (#1639)

/* One axis of G_PutDestructableOnGrid: toward 0 to a multiple of 64, then 32 away from 0 when the turned pathing
 * texture is 2 cells past a multiple of 4 across, so that its edge lies on the 64 grid. */
static float G_DestructableGridAxis(float v, int cells) {
    /* TODO: #1639: no stock pathing texture is an odd number of cells across, so where retail puts one is unmeasured;
     * it gets the 64 grid of a 4x4. */
    return truncf(v / DESTRUCTABLE_GRID) * DESTRUCTABLE_GRID + (cells % 4 == 2 ? copysignf(DESTRUCTABLE_GRID / 2, v) : 0);
}

/* #1639: 1.29.2 moves every destructable with a pathing texture, map-placed or created by script, onto the pathing
 * grid (destructable-snap.j: 704 created and 10 off-grid war3map.doo placements). The grid is world-absolute, its
 * ties go toward 0, and the texture's extent counts as it is turned by the facing (CM_GetPathTexTransform). One with
 * no texture stays where it was put. Was: every destructable stood at the point it was given. */
void G_PutDestructableOnGrid(edict_t *ent) {
    pathTexTransform_t const turned = CM_GetPathTexTransform(ent);
    if (!ent->pathtex) return;
    ent->s.origin.x = G_DestructableGridAxis(ent->s.origin.x, turned.width);
    ent->s.origin.y = G_DestructableGridAxis(ent->s.origin.y, turned.height);
}

static void G_ApplyDestructableAlivePathing(edict_t *ent) {
    destructable_t *dstr = G_GetDestructable(ent);
    ent->pathtex = dstr->placement_solid
        ? dstr->alive_pathtex
        : NULL;
    ent->collision = dstr->placement_solid
        ? dstr->alive_collision
        : 0.0f;
    dstr->pathing_active = dstr->placement_solid &&
        (ent->pathtex || ent->collision > 0.0f);
    if (ent->data.DestructableData && ent->data.DestructableData->walkable &&
        dstr->placement_solid && !dstr->dead)
        ent->s.flags |= EF_GROUND_SURFACE;
    else
        ent->s.flags &= ~EF_GROUND_SURFACE;
}

static void G_ApplyDestructableDeathPathing(edict_t *ent) {
    destructable_t *dstr = G_GetDestructable(ent);
    assert(ent && dstr);
    ent->pathtex = dstr->placement_solid
        ? dstr->death_pathtex
        : NULL;
    ent->collision = 0.0f;
    dstr->pathing_active = dstr->placement_solid &&
        ent->pathtex != NULL;
    ent->s.flags &= ~EF_GROUND_SURFACE;
}

/* Derived from war3map.doo at spawn and load. A dynamic object reusing a slot has no map placement. */
static bool boundary[MAX_ENTITIES];

bool G_IsBoundaryDestructable(edict_t const *ent) {
    destructable_t const *dstr = G_GetDestructable(ent);
    return dstr && dstr->map_placed && boundary[ent->s.number];
}

static void G_BindDestructablePlacement(edict_t *ent, destructable_t *dstr, doodad_t const *placement) {
    boundary[ent->s.number] = placement->flags == 3; /* Lost Temple boundary trees, #1649 */
    dstr->drop_sets = placement->droppableItemSets;
    ARRAY_COUNT(dstr->drop_sets) = placement->num_droppedItemSets;
}

/* On Blight 1.29.2 draws a destructable's texFile with "Blight" put at its end as it is written, and the living texture
 * where that names no file, as for "MushroomTree.tga" and "Cliff1.tga" (input-tree-blight.j, #3142). Was: a green tint
 * over the living texture. The first Blight comes before the game begins, with an Undead player's town: a picture asked
 * for as one of the start told every client of his race (#2207). */
void G_SetDestructableBlightImage(edict_t *ent) {
    DestructableData_t const *row = ent->data.DestructableData;
    PATHSTR path;
    if (!row || !W3_AssetPath(row->textureFile)) return;
    snprintf(path, sizeof(path), "%sBlight.blp", row->textureFile);
    if (Game_FileExists(path)) ent->s.image = G_LaterImage(path);
}

/* The model and the texture a destructable's data names, at its spawn and after a load: the reloaded map numbers both
 * anew, and a tree made or blighted in play has one its start never asked for. */
void G_SetDestructableModel(edict_t *ent) {
    DestructableData_t const *row = ent->data.DestructableData;
    PATHSTR path = "";
    /* A destructable's variation file is taken without asking: the renderer drops a missing one's digit. */
    W3_ObjectModel(&(w3ObjectModel_t){ row->dir, row->file, row->numVar, ent->variation }, NULL, path, sizeof(path));
    ent->s.model = G_RegisterSceneryModel(path);
    /* texFile may include an extension; "_" means the model has no replacement texture. */
    ent->s.image = W3_AssetPath(row->textureFile) ? GI_ImageIndex(&gi, row->textureFile) : 0;
    if (G_GetDestructable(ent)->blighted) G_SetDestructableBlightImage(ent);
}

/* Saved records retain logical placement state; map/model pointers are rebuilt. */
void G_RestoreDestructableData(edict_t *ent) {
    destructable_t *dstr = G_GetDestructable(ent);
    DestructableData_t const *row;
    assert(ent && dstr);
    row = ent->data.DestructableData;
    /* gi.error drops the load and never returns; it used to return, and a missing placement went on to apply the
     * destructable's pathing (issue #479). */
    if (!row || !row->file) gi.error("WC3 LoadGame: missing DestructableData %.4s", (char const *)&ent->class_id);
    G_SetDestructableModel(ent);
    dstr->alive_pathtex = M_LoadPathTex(row->pathingTexture);
    dstr->death_pathtex = M_LoadPathTex(row->deathPathingTexture);
    if (dstr->map_placed) {
        bool found = false;
        FOR_EACH_LIST(doodad_t const, placement, CM_GetDoodads()) {
            if (placement->unitID != dstr->editor_id || placement->doodID != ent->class_id) continue;
            G_BindDestructablePlacement(ent, dstr, placement);
            found = true;
            break;
        }
        if (!found)
            gi.error("WC3 LoadGame: missing destructable placement %u %.4s", dstr->editor_id, (char const *)&ent->class_id);
    }
    if (dstr->dead) G_ApplyDestructableDeathPathing(ent);
    else G_ApplyDestructableAlivePathing(ent);
}

/*
 * Activate a preplaced war3map.doo placeholder when generated war3map.j
 * creates the corresponding destructable through CreateDestructable().
 */
void G_ActivateScriptedDestructable(edict_t *ent,
                                    float x,
                                    float y,
                                    float z,
                                    float facing,
                                    float scale,
                                    uint32_t variation) {
    if (!ent || !G_IsDestructable(ent)) {
        return;
    }

    ent->variation = variation;

    ent->s.origin.x = x;
    ent->s.origin.y = y;
    ent->s.origin.z = z;
    ent->facing = facing;
    ent->s.scale = scale;

    G_GetDestructable(ent)->dead = false;

    /*
     * CreateDestructable creates the normal active form, even when the
     * war3map.doo entry used as its placeholder had flags=0.
     */
    G_GetDestructable(ent)->placement_solid = true;

    ent->svflags &= ~SVF_DEADMONSTER;

    ent->s.renderfx &= ~RF_HIDDEN;
    ent->s.renderfx &= ~RF_NO_SHADOW;
    ent->s.flags &= ~EF_NOT_SELECTABLE;

    ent->health.value = ent->health.max_value;

    G_ApplyDestructableAlivePathing(ent);
    G_PutDestructableOnGrid(ent);
    G_DestructableStartAliveAnimation(ent, false);
    if (ent->s.flags & EF_FOW_BLOCKER) G_FowMarkBlockersDirty();

    gi.LinkEntity(ent);
}

bool G_IsDestructable(edict_t const *ent) {
    if (!ent || !ent->inuse || !ent->class_id) {
        return false;
    }
    if (G_GetDestructable(ent)) {
        return true;
    }
    /* Spawned units are never destructables.  Besides avoiding an object-data
     * lookup on every ordinary combat hit, this prevents a rawcode collision
     * between unit and destructable tables from changing the damage path. */
    if (ent->svflags & SVF_MONSTER) {
        return false;
    }
    return level.mapinfo && ent->data.DestructableData && ent->data.DestructableData->file != NULL;
}

bool G_DestructableIsAttackable(edict_t const *ent) {
    return G_IsDestructable(ent) && !G_GetDestructable(ent)->dead &&
        ent->health.value > 0.0f && ent->targtype != TARG_NONE &&
        !(ent->s.renderfx & RF_HIDDEN) &&
        !(ent->s.flags & EF_NOT_SELECTABLE);
}

bool G_DestructableIsWalkable(edict_t const *ent) {
    destructable_t *dstr = G_GetDestructable(ent);
    return G_IsDestructable(ent) && ent->data.DestructableData->walkable &&
        dstr->placement_solid && !dstr->dead;
}

/* Warcraft target flags are shared with ordinary unit weapon targeting;
 * G_TargetFlagForType() owns the TARGTYPE -> common.j bit conversion. */
bool G_DestructableCanBeAttackedBy(edict_t const *attacker, edict_t const *target) {
    uint32_t flag;

    if (!attacker || !G_DestructableIsAttackable(target) ||
        (attacker->unit_state->attack1.type == ATK_NONE && attacker->unit_state->attack2.type == ATK_NONE)) {
        return false;
    }
    /* Fix (#3008): trees too go by the weapon's list. 1.29.2's Footman and Archer, whose weapons list no "tree", never
     * attack one, and Impaling Bolt lets a Glaive Thrower by enabling its second attack, which lists it
     * (attack-tree-order.j). Every armed unit chopped trees down before. */
    flag = G_TargetFlagForType(target->targtype);
    return flag && ((attacker->unit_state->attack1.type != ATK_NONE && S_UnitAttackSlotEnabled(attacker, 0) && (attacker->unit_state->attack1.targetsAllowed & flag)) ||
                    (attacker->unit_state->attack2.type != ATK_NONE && S_UnitAttackSlotEnabled(attacker, 1) && (attacker->unit_state->attack2.targetsAllowed & flag)));
}

bool G_DestructableAcceptsSmartAttack(edict_t const *attacker, edict_t const *target) {
    /* Retail Smart/right-click treats attackable walls like gates as attack
     * targets. Bridges retain walk-to behavior unless explicitly attackable. */
    return G_DestructableCanBeAttackedBy(attacker, target) &&
        (target->targtype == TARG_DEBRIS || target->targtype == TARG_WALL);
}

static bool G_EnterDestructableDeathState(edict_t *ent,
                                          edict_t *killer,
                                          bool publish_event,
                                          bool rebuild_pathing) {
    void (*callback)(edict_t *, edict_t *);

    if (!G_IsDestructable(ent) || G_GetDestructable(ent)->dead) return false;

#ifdef WC3_SC2API
    if (publish_event) WC3_SC2API_RecordDeath(ent);
#endif
    G_GetDestructable(ent)->dead = true;
    ent->health.value = 0.0f;
    ent->svflags |= SVF_DEADMONSTER;
    ent->s.flags |= EF_NOT_SELECTABLE;

    /* Dead destructable remains keep their model but no longer cast the
     * alive destructable's blob/splat shadow. */
    ent->s.renderfx |= RF_NO_SHADOW;

    unit_leavecombat(ent);
    G_ApplyDestructableDeathPathing(ent);
    if (ent->s.flags & EF_FOW_BLOCKER) G_FowMarkBlockersDirty();
    G_DestructableStartDeathAnimation(ent);
    if (rebuild_pathing) {
        CM_BakeStaticObstacles();
    }
    /* Fix (#3497): 1.29.2 never drops items from war3map.doo directly; World Editor emits Doodad..._DropItems triggers
     * on EVENT_WIDGET_DEATH for every crate/barrel drop (HumanX01 with triggers stripped left 0 dropped items in 1.29.2).
     * Spawning war3map.doo drops here doubled every TFT campaign crate and barrel item. */
    if (publish_event)
        G_PublishEvent(ent, EVENT_WIDGET_DEATH); /* without a killer, also after a harvest or a shell (tree-death-more.j) */

    /* The lifecycle is complete before an optional compatibility callback is
     * invoked. tree_die is only the legacy entry point back into this function. */
    callback = ent->die;
    if (publish_event && callback && callback != tree_die) {
        callback(ent, killer);
    }
    return true;
}

void G_InitializeDestructablePlacement(edict_t *ent, doodad_t const *placement) {
    destructable_t *dstr = G_GetDestructable(ent);
    float life_fraction;
    bool visible;

    if (!ent || !placement || !dstr) {
        return;
    }

    dstr->map_placed = true;
    dstr->script_bound = false;

    dstr->editor_id = placement->unitID;
    dstr->item_table = placement->droppedItemSetPtr;
    G_BindDestructablePlacement(ent, dstr, placement);
    dstr->placement_solid = (placement->flags & 2) != 0;
    visible = placement->flags != 0;
    if (visible) {
        ent->s.renderfx &= ~RF_HIDDEN;
        ent->s.flags &= ~EF_NOT_SELECTABLE;
    } else {
        ent->s.renderfx |= RF_HIDDEN;
        ent->s.flags |= EF_NOT_SELECTABLE;
    }

    dstr->dead = false;
    ent->svflags &= ~SVF_DEADMONSTER;
    ent->s.renderfx &= ~RF_NO_SHADOW;
    G_ApplyDestructableAlivePathing(ent);

    life_fraction = (float)placement->treeLife / 100.0f;
    ent->health.value = MAX(0.0f, ent->health.max_value * life_fraction);
    if (ent->health.value <= 0.0f) {
        G_EnterDestructableDeathState(ent, NULL, false, false);
    }
}

bool G_KillDestructable(edict_t *ent, edict_t *killer) {
    return G_EnterDestructableDeathState(ent, killer, true, true);
}

bool G_SetDestructableDeadState(edict_t *ent, bool process_death) {
    return G_EnterDestructableDeathState(ent, NULL, process_death, true);
}

bool G_RemoveDestructable(edict_t *ent) {
    if (!G_IsDestructable(ent)) {
        return false;
    }
    unit_leavecombat(ent);
    G_FreeEdict(ent); /* Publishes removal of the static footprint. */
    return true;
}

/* Raises a dead destructable. 1.29.2 leaves the life of a standing one alone (tree-life-share.j); it was set here. */
bool G_RestoreDestructable(edict_t *ent, float life, bool birth) {
    destructable_t *dstr = G_GetDestructable(ent);
    if (!G_IsDestructable(ent) || !dstr->dead) return false;
    life = MIN(life, ent->health.max_value);
    if (life <= 0.0f) return false;

    ent->health.value = life;
    dstr->dead = false;
    ent->svflags &= ~SVF_DEADMONSTER;
    ent->aiflags &= ~AI_HOLD_FRAME;

    /* Restored destructables regain their normal shadow. */
    ent->s.renderfx &= ~RF_NO_SHADOW;

    if (!(ent->s.renderfx & RF_HIDDEN)) {
        ent->s.flags &= ~EF_NOT_SELECTABLE;
    }
    G_ApplyDestructableAlivePathing(ent);
    if (ent->s.flags & EF_FOW_BLOCKER) G_FowMarkBlockersDirty();
    G_DestructableStartAliveAnimation(ent, birth);
    CM_BakeStaticObstacles();
    return true;
}

/* A standing one falls under WIDGET_MIN_LIFE; it took 0 here. Any life raises a dead one. */
bool G_SetDestructableLife(edict_t *ent, float life) {
    if (!G_IsDestructable(ent)) return false;
    if (G_GetDestructable(ent)->dead) return G_RestoreDestructable(ent, life, false);
    if (life < WIDGET_MIN_LIFE) return G_KillDestructable(ent, NULL);
    ent->health.value = MIN(life, ent->health.max_value);
    return true;
}

/* SetDestructableMaxLife in 1.29.2 (tree-max-life.j, tree-life-share.j) takes whole points and keeps the share of its
 * life a standing one has, in whole points too and at least 1. It raises no death: a maximum of 0 leaves no life, and no
 * later one gives it back. The life was only cut to the new maximum here, and 0 killed with an event. */
void G_SetDestructableMaxLife(edict_t *ent, float max) {
    float const old = ent->health.max_value;
    /* TODO: 1.29.2 reads a negative maximum back, and the next positive one fills the life; no map is known to do it. */
    if (max < 0.0f) fprintf(stderr, "SetDestructableMaxLife: %.1f counts as 0\n", max);
    max = MAX(0.0f, roundf(max));
    if (max == old) return;
    ent->health.max_value = max;
    if (G_GetDestructable(ent)->dead) return;
    if (max <= 0.0f) G_SetDestructableDeadState(ent, false);
    else ent->health.value = MAX(1.0f, roundf(old > 0.0f ? ent->health.value * max / old : 0.0f));
}

bool G_DestructableApplyDamage(edict_t *ent, edict_t *attacker, float damage) {
    if (!G_IsDestructable(ent) || G_GetDestructable(ent)->dead || G_UnitHasFlag(ent, UNIT_FLAG_INVULNERABLE) || damage <= 0.0f) return false;

    if (ent->health.value - damage < WIDGET_MIN_LIFE) {
        return G_KillDestructable(ent, attacker);
    }

    ent->health.value -= damage;
    if (ent->pain) {
        ent->pain(ent);
    }
    return false;
}
