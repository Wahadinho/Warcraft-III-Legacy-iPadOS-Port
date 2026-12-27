/* #3462: ground units lean along terrain slopes up to UnitUI.slk maxPitch / maxRoll (plus war3map.w3u overrides),
 * while flyers, buildings, lifted units, bridge-supported units, and portraits remain level. */

static w3UnitSlopeRow_t const slope_test_rows[] = {
    { MAKEFOURCC('h','k','n','i'), 0, 30.0f, 45.0f, 10.0f }, /* Knight: elevPts '-' */
    { MAKEFOURCC('o','c','a','t'), 4, 50.0f, 45.0f, 45.0f }, /* Demolisher: 4 points */
    { MAKEFOURCC('o','k','o','d'), 2, 50.0f, 45.0f, 10.0f }, /* Kodo Beast: 2 points */
    { MAKEFOURCC('h','m','t','t'), 3, 50.0f, 45.0f, 45.0f }, /* Siege Engine: 3 points */
    { MAKEFOURCC('h','f','o','o'), 0, 20.0f, 10.0f, 10.0f }, /* Footman: 10 deg cap */
};

static void slope_make_ramp(war3map_t *map, war3mapVertex_t *verts, uint32_t size, int32_t step_per_tile) {
    memset(map, 0, sizeof(*map));
    memset(verts, 0, sizeof(*verts) * size * size);
    map->width = size;
    map->height = size;
    map->vertices = verts;
    FOR_LOOP(y, size) {
        FOR_LOOP(x, size) {
            verts[x + y * size].accurate_height = (uint16_t)(8192 + (int32_t)y * step_per_tile);
        }
    }
}

static modelPose_t slope_eval_pose(renderEntity_t const *ent) {
    modelPose_t pose = { .origin = ent->origin, .angles.yaw = ent->angle, .scale = ent->scale };
    R_EntityPose(ent, &pose);
    return pose;
}

TEST(renderer_unit_slope, ground_units_lean_by_unitui_limits_and_non_ground_stay_level) {
    war3mapVertex_t verts[25];
    war3map_t map;
    struct render_globals saved = tr;
    /* 1 tile = 128 world units; DECODE_HEIGHT(step=256) = 64 units -> atan2(64, 128) = 26.565 deg north ramp. */
    float const ramp_rad = atan2f(64.0f, 128.0f);
    float const ten_deg = 10.0f * (float)M_PI / 180.0f;
    renderEntity_t ent = {
        .origin = { 256.0f, 256.0f, 128.0f },
        .angle = (float)M_PI * 0.5f, /* facing uphill (+Y north) */
        .scale = 1.0f,
        .flags = RF_UNIT | RF_GROUND_CONFORM,
    };
    modelPose_t pose;
    mat4_t mat;

    slope_make_ramp(&map, verts, 5, 256);
    tr.world = &map;
    tr.viewDef.rdflags = 0;
    R_W3UnitSlopeSetTestRows(slope_test_rows, sizeof(slope_test_rows) / sizeof(slope_test_rows[0]));
    R_W3UnitSlopeClearOverrides();

    /* Knight (maxPitch 45, maxRoll 10, elevPts -): leans full 26.57 deg uphill, clamps roll to 10 deg sideways. */
    ent.class_id = MAKEFOURCC('h','k','n','i');
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, ramp_rad, 0.02f);
    T_FEQ(pose.angles.roll, 0.0f, 0.02f);
    /* Verify the resulting entity matrix lifts the local +X front nose upward (+Z). */
    R_TestEntityMatrixFromEnts(&ent, &mat);
    T_ASSERT(mat.v[2] > 0.4f);

    /* Facing downhill (-Y south): nose pitches down (negative pitch). */
    ent.angle = -(float)M_PI * 0.5f;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, -ramp_rad, 0.02f);
    T_FEQ(pose.angles.roll, 0.0f, 0.02f);
    R_TestEntityMatrixFromEnts(&ent, &mat);
    T_ASSERT(mat.v[2] < -0.4f);

    /* Facing east (0 rad): left (+Y) is uphill, so Knight rolls +10 deg (clamped from 26.57 deg). */
    ent.angle = 0.0f;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, 0.0f, 0.02f);
    T_FEQ(pose.angles.roll, ten_deg, 0.02f);

    /* Demolisher (45/45, 4 pts), Siege Engine (45/45, 3 pts), and Kodo Beast (45/10, 2 pts). */
    ent.class_id = MAKEFOURCC('o','c','a','t');
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.roll, ramp_rad, 0.02f);
    ent.class_id = MAKEFOURCC('h','m','t','t');
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.roll, ramp_rad, 0.02f);
    ent.class_id = MAKEFOURCC('o','k','o','d');
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.roll, ten_deg, 0.02f);

    /* Footman (10/10): clamps pitch uphill to 10 deg. */
    ent.class_id = MAKEFOURCC('h','f','o','o');
    ent.angle = (float)M_PI * 0.5f;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, ten_deg, 0.02f);

    /* Flyer (RF_RING_ALOFT), building (RF_BUILDING), bridge surface, lifted unit, and portrait stay level. */
    ent.class_id = MAKEFOURCC('o','c','a','t');
    ent.flags = RF_UNIT | RF_GROUND_CONFORM | RF_RING_ALOFT;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, 0.0f, 0.001f);
    T_FEQ(pose.angles.roll, 0.0f, 0.001f);

    ent.flags = RF_UNIT | RF_GROUND_CONFORM | RF_BUILDING;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, 0.0f, 0.001f);

    ent.flags = RF_UNIT | RF_GROUND_CONFORM | RF_GROUND_SURFACE_SUPPORT;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, 0.0f, 0.001f);

    ent.flags = RF_UNIT | RF_GROUND_CONFORM;
    ent.ground_offset = 40.0f;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, 0.0f, 0.001f);

    ent.ground_offset = 0.0f;
    tr.viewDef.rdflags = RDF_PORTRAIT;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, 0.0f, 0.001f);

    R_W3UnitSlopeSetTestRows(NULL, 0);
    tr = saved;
}

TEST(renderer_unit_slope, w3u_custom_unit_inherits_base_and_applies_overrides) {
    war3mapVertex_t verts[25];
    war3map_t map;
    struct render_globals saved = tr;
    uint8_t buf[64];
    size_t pos = 0;
    uint32_t u;
    float f = 15.0f;
    renderEntity_t ent = {
        .origin = { 256.0f, 256.0f, 128.0f },
        .angle = (float)M_PI * 0.5f,
        .scale = 1.0f,
        .flags = RF_UNIT | RF_GROUND_CONFORM,
        .class_id = MAKEFOURCC('h','0','0','1'),
    };
    modelPose_t pose;

    /* Version 2 W3U: 0 modified standard units, 1 custom unit h001 derived from hkni with umxp = 15.0 deg. */
    u = 2; memcpy(buf + pos, &u, 4); pos += 4;
    u = 0; memcpy(buf + pos, &u, 4); pos += 4;
    u = 1; memcpy(buf + pos, &u, 4); pos += 4;
    u = MAKEFOURCC('h','k','n','i'); memcpy(buf + pos, &u, 4); pos += 4;
    u = MAKEFOURCC('h','0','0','1'); memcpy(buf + pos, &u, 4); pos += 4;
    u = 1; memcpy(buf + pos, &u, 4); pos += 4;
    u = MAKEFOURCC('u','m','x','p'); memcpy(buf + pos, &u, 4); pos += 4;
    u = 1; memcpy(buf + pos, &u, 4); pos += 4;
    memcpy(buf + pos, &f, 4); pos += 4;
    u = 0; memcpy(buf + pos, &u, 4); pos += 4;

    slope_make_ramp(&map, verts, 5, 256);
    tr.world = &map;
    tr.viewDef.rdflags = 0;
    R_W3UnitSlopeSetTestRows(slope_test_rows, sizeof(slope_test_rows) / sizeof(slope_test_rows[0]));
    R_W3UnitSlopeClearOverrides();
    R_W3UnitSlopeApplyW3UBuffer(buf, pos);

    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.pitch, 15.0f * (float)M_PI / 180.0f, 0.02f);
    ent.angle = 0.0f;
    pose = slope_eval_pose(&ent);
    T_FEQ(pose.angles.roll, 10.0f * (float)M_PI / 180.0f, 0.02f); /* inherited from hkni */

    R_W3UnitSlopeClearOverrides();
    R_W3UnitSlopeSetTestRows(NULL, 0);
    tr = saved;
}

static cstring_t slope_test_slk_text;

static uint32_t slope_test_load_slk(cstring_t path, slkField_t const *schema, void **rows, uint32_t stride) {
    if (!path || strcmp(path, "Units\\UnitUI.slk") || !slope_test_slk_text) return 0;
    return Stb_SlkLoadBuffer(slope_test_slk_text, schema, rows, stride);
}

TEST(renderer_unit_slope, unitui_slk_schema_parses_first_column_key_and_slope_fields) {
    static char const slk[] =
        "ID;PWXL;N;E\n"
        "C;Y1;X1;K\"unitUIID\"\nC;X2;K\"elevPts\"\nC;X3;K\"elevRad\"\nC;X4;K\"maxPitch\"\nC;X5;K\"maxRoll\"\n"
        "C;Y2;X1;K\"hkni\"\nC;X2;K\"-\"\nC;X3;K30\nC;X4;K45\nC;X5;K10\n"
        "C;Y3;X1;K\"ocat\"\nC;X2;K4\nC;X3;K50\nC;X4;K45\nC;X5;K45\nE\n";
    refImport_t const saved_ri = ri;
    w3UnitSlopeRow_t const *hkni, *ocat;

    R_W3UnitSlopeSetTestRows(NULL, 0);
    R_W3UnitSlopeClearOverrides();
    slope_test_slk_text = slk;
    ri.LoadSlk = slope_test_load_slk;
    R_W3LoadUnitSlopeData();
    hkni = R_W3FindUnitSlope(MAKEFOURCC('h','k','n','i'));
    ocat = R_W3FindUnitSlope(MAKEFOURCC('o','c','a','t'));
    T_ASSERT(hkni != NULL);
    T_ASSERT(ocat != NULL);
    T_EQ(hkni->elev_pts, 0);
    T_FEQ(hkni->elev_rad, 30.0f, 0.01f);
    T_FEQ(hkni->max_pitch_deg, 45.0f, 0.01f);
    T_FEQ(hkni->max_roll_deg, 10.0f, 0.01f);
    T_EQ(ocat->elev_pts, 4);
    T_FEQ(ocat->max_roll_deg, 45.0f, 0.01f);
    R_W3FreeUnitSlopeData();
    slope_test_slk_text = NULL;
    ri = saved_ri;
}
