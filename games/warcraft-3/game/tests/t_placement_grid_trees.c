#ifdef BZ_TESTS
/*
 * t_placement_grid_trees.c - a snapshot gives the client the ground a destructable blocks, for the squares under a held
 * building (docs/games/warcraft-3/building-construction/placement-grid-preview.md).
 */
#include "t_utils.h"

#define PGT_WIDTH 4  // cells of the footprint, unlike its height, which shows the turn a destructable's facing gives it
#define PGT_HEIGHT 2

typedef struct {
    uint16_t width, height;
    color32_t map[PGT_WIDTH * PGT_HEIGHT];
} pgtFootprint_t;

static edict_t *pgt_destructable(float life, float x, float y) {
    edict_t *ent = G_Spawn();

    ent->class_id = MAKEFOURCC('B', '0', '0', 'X');
    ent->s.class_id = ent->class_id;
    G_BindEntityData(ent);
    ent->s.model = 1;
    ent->s.scale = 1.0f;
    ent->s.origin = (vec3_t){ x, y, 0.0f };
    ent->targtype = TARG_DEBRIS;
    ent->health.value = life;
    ent->health.max_value = life;
    G_AddDestructable(ent);
    G_GetDestructable(ent)->placement_solid = true;
    G_GetDestructable(ent)->alive_collision = 1.0f;
    G_GetDestructable(ent)->pathing_active = true;
    ent->collision = 1.0f;
    return ent;
}

static edict_t *pgt_tree(pgtFootprint_t *foot) {
    reset_entities();
    setup_test_world();
    *foot = (pgtFootprint_t){ .width = PGT_WIDTH, .height = PGT_HEIGHT };
    FOR_LOOP(i, PGT_WIDTH * PGT_HEIGHT) foot->map[i] = MAKE(color32_t, 255, 0, 255, 255);
    edict_t *tree = pgt_destructable(100.0f, 0.0f, 0.0f);
    tree->pathtex = G_GetDestructable(tree)->alive_pathtex = (pathTex_t *)foot;
    return tree;
}

static void pgt_expect(edict_t const *tree, uint32_t width, uint32_t height) {
    entityState_t state = tree->s;
    globals.CustomizeEntity(0, tree, &state);
    T_EQ(state.pathing_width, width);
    T_EQ(state.pathing_height, height);
}

/* A tree has no collision radius: without the footprint its squares were green. */
TEST(wc3_placement_grid_trees, a_tree_has_its_footprint_until_it_falls) {
    pgtFootprint_t foot;
    edict_t *tree = pgt_tree(&foot);
    T_FEQ(tree->s.collision, 0.0f, 0.001f);
    /* The textures lie across the world's axes: at facing 0 the height runs along x. */
    pgt_expect(tree, PGT_HEIGHT, PGT_WIDTH);
    tree->facing = M_PI / 2;
    pgt_expect(tree, PGT_WIDTH, PGT_HEIGHT);
    tree->pathtex = NULL; /* as a dead one without a death texture */
    pgt_expect(tree, 0, 0);
    reset_entities();
}

TEST(wc3_placement_grid_trees, a_hidden_one_and_a_bridge_have_none) {
    pgtFootprint_t foot;
    edict_t *tree = pgt_tree(&foot);
    tree->s.renderfx |= RF_HIDDEN;
    pgt_expect(tree, 0, 0);
    tree->s.renderfx &= ~RF_HIDDEN;
    tree->s.flags |= EF_GROUND_SURFACE;
    pgt_expect(tree, 0, 0);
    reset_entities();
}

#endif
