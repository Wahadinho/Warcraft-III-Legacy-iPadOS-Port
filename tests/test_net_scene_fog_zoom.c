/* The fog goes along with the player's own zoom (docs/games/warcraft-3/environmental-fog.md). Maps set it for a camera at
 * 1650; at 3000 the ground under the camera lay behind a fog that ends at 3000. */
#include "test.h"
#include "../client/client.h"

#define USUAL 1650.0f // world units; the camera distance maps are made for

static viewDef_t zoomed_fog(cstring_t fog, float distance, float zoom, uint32_t ui) {
    viewDef_t view = {0};
    float const old_zoom = cl.zoom;
    uint32_t const old_ui = cl.playerstate.client_ui_state;
    snprintf(cl.configstrings[CS_SCENE_FOG], sizeof(cl.configstrings[CS_SCENE_FOG]), "%s", fog);
    cl.zoom = zoom, cl.playerstate.client_ui_state = ui;
    V_UpdateSceneFog(&view, true);
    view.camerastate[0].distance = distance;
    V_ZoomSceneFog(&view, USUAL);
    cl.zoom = old_zoom, cl.playerstate.client_ui_state = old_ui;
    cl.configstrings[CS_SCENE_FOG][0] = '\0';
    return view;
}

TEST(client_view, scene_fog_follows_the_players_zoom_out) {
    static struct { float distance, zoom; uint32_t ui; float moved; } const rows[] = {
        { 1650, 1650, CLIENT_UI_GAME, 0 },
        { 1250, 1250, CLIENT_UI_GAME, 0 },         /* zoomed in */
        { 3000, 3000, CLIENT_UI_GAME, 1350 },
        { 3000, 1650, CLIENT_UI_GAME, 0 },         /* a script's distance */
        { 3000, 3000, CLIENT_UI_CINEMATIC, 0 },    /* a cutscene after the player zoomed out */
    };
    FOR_LOOP(i, sizeof(rows) / sizeof(*rows)) {
        viewDef_t const view = zoomed_fog("1 800 3500 0.5 0.2 0.3 0.4", rows[i].distance, rows[i].zoom, rows[i].ui);
        T_FEQ(view.fogStart, 800 + rows[i].moved, 0.01f);
        T_FEQ(view.fogEnd, 3500 + rows[i].moved, 0.01f);
    }
}

/* An exponential fog has no range: the ground at the camera's distance keeps its clarity through the density. */
TEST(client_view, exponential_scene_fog_thins_with_the_zoom) {
    viewDef_t const view = zoomed_fog("2 0 6000 0.0002 1 0 0", 3300, 3300, CLIENT_UI_GAME);
    T_FEQ(view.fogDensity, 0.0001f, 1e-9f);
}
