/* Model-less loop carriers (map day/night ambience, stacked water, weather) live in cl.modelless_entities
 * rather than cl.active_entities. CL_AddEntities must feed them to S_UpdateLoopingSound on both full builds
 * and cached reuse frames so their loops play and stop cleanly (#3460). */
TEST(client_entities, modelless_entities_drive_looping_sounds_on_rebuild_and_reuse) {
    uint16_t const idx = 53;
    sState_t *saved_s = malloc(sizeof(s));
    sfxcache_t sample = { .length = 1, .loopstart = -1, .data = { 1000 } };
    centity_t const saved_ent = cl.ents[idx];
    uint32_t const saved_active = cl.num_active, saved_modelless = cl.num_modelless;
    uint32_t const saved_slot0 = cl.modelless_entities[0], saved_gen = cl.entities_generation;
    entityState_t *const saved_cursor = cl.cursorEntity;
    PATHSTR saved_cs;

    T_NOT_NULL(saved_s);
    if (!saved_s) return;
    *saved_s = s;
    strlcpy(saved_cs, cl.configstrings[CS_SOUNDS + 1], sizeof(saved_cs));

    memset(&s, 0, sizeof(s));
    s.initialized = true;
    s.known_sfx = calloc(1, sizeof(*s.known_sfx));
    T_NOT_NULL(s.known_sfx);
    if (!s.known_sfx) { s = *saved_s; free(saved_s); return; }
    ARRAY_COUNT(s.known_sfx) = s.known_sfx_capacity = 1;
    strlcpy(s.known_sfx[0].path, "modelless-loop.wav", sizeof(s.known_sfx[0].path));
    s.known_sfx[0].cache = &sample;
    strlcpy(cl.configstrings[CS_SOUNDS + 1], "modelless-loop.wav", sizeof(cl.configstrings[0]));

    cl.cursorEntity = NULL;
    cl.num_active = 0;
    cl.ents[idx] = (centity_t){
        .current = { .number = idx, .sound = 1, .sound_damp = 40, .flags = EF_SOUND_AMBIENT | EF_SOUND_EVERYWHERE },
    };
    cl.modelless_entities[0] = idx;
    cl.num_modelless = 1;
    cl.entities_generation = saved_gen + 1 ? saved_gen + 1 : 1;
    view_state.cached_generation = 0;

    /* First frame (rebuild) and second frame (cached reuse) both keep the model-less loop alive. */
    CL_AddEntities();
    T_ASSERT(s.channels[0].active && s.channels[0].looping);
    T_EQ(s.channels[0].entity, idx);
    T_EQ(s.channels[0].bus, S_BUS_AMBIENT);
    T_ASSERT(!s.channels[0].is_positional);

    cl.ents[idx].current.sound_damp = 120;
    CL_AddEntities();
    T_ASSERT(s.channels[0].active && s.channels[0].looping);
    T_FEQ(s.channels[0].master_vol, (255 - 120) / 255.0f, 0.01f);

    /* Clearing the sound retires the loop channel on the next frame. */
    cl.num_modelless = 0;
    CL_AddEntities();
    T_ASSERT(!s.channels[0].active);

    free(s.known_sfx);
    s = *saved_s;
    free(saved_s);
    strlcpy(cl.configstrings[CS_SOUNDS + 1], saved_cs, sizeof(cl.configstrings[0]));
    cl.ents[idx] = saved_ent;
    cl.num_active = saved_active;
    cl.modelless_entities[0] = saved_slot0;
    cl.num_modelless = saved_modelless;
    cl.entities_generation = saved_gen;
    view_state.cached_generation = 0;
    cl.cursorEntity = saved_cursor;
}
