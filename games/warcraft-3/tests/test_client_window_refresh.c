/*
 * test_client_window_refresh.c - a window sent with UI_WINDOW_REFRESH replaces the open window of its unique class and
 * is dropped when no such window is open. A multiplayer pause rewrites each player's open game menu, its Pause Game
 * turning into Resume Game, without opening the menu of a player who had closed it (issue #554).
 */
#include "test.h"
#include "../../client/client.h"

void test_client_stubs_init(void);

static char refresh_drawn[64];

static vec2_t refresh_text_size(drawText_t const *text) { (void)text; return MAKE(vec2_t, 0.018f, 0.012f); }
static void refresh_capture(drawText_t const *text) { snprintf(refresh_drawn, sizeof(refresh_drawn), "%s", text->text); }

/* One svc_window holding one frame, as the game writes a dialog; id 5 of unique class 55. `text` is its string 1. */
static void refresh_send_frame(uint32_t flags, uiFrame_t const *frame, cstring_t text) {
    uint8_t buf[512], arena[64] = { 0 };
    sizeBuf_t sb;
    uiFrame_t empty = { 0 };
    uint32_t const size = (uint32_t)strlen(text) + 2;
    SZ_Init(&sb, buf, sizeof(buf));
    snprintf((char *)arena + 1, sizeof(arena) - 1, "%s", text);
    MSG_WriteByte(&sb, svc_window); MSG_WriteByte(&sb, UI_WINDOW_OPEN);
    MSG_WriteLong(&sb, 5); MSG_WriteLong(&sb, 55); MSG_WriteLong(&sb, UI_WINDOW_MODAL | UI_WINDOW_UNIQUE | flags);
    MSG_WriteDeltaUIWindowFrame(&sb, &empty, frame, true);
    MSG_WriteByte(&sb, (int)frame->buffer.size); MSG_Write(&sb, frame->buffer.data, frame->buffer.size);
    MSG_WriteLong(&sb, 0); MSG_WriteShort(&sb, 0);
    MSG_WriteLong(&sb, size); MSG_Write(&sb, arena, size);
    sb.readcount = 0;
    CL_ParseServerMessage(&sb);
}

static void refresh_send(uint32_t flags, cstring_t text) {
    uiLabel_t label = { 0 };
    uiFrame_t const frame = { .number = 1, .flags = { .type = FT_TEXT }, .text = (cstring_t)(uintptr_t)1,
                              .size = { 0.2f, 0.1f }, .buffer = { &label, sizeof(label) } };
    refresh_send_frame(flags, &frame, text);
}

/* What the open windows draw, "" when none is open. */
static cstring_t refresh_draw(void) {
    refresh_drawn[0] = '\0';
    CL_WindowDraw();
    return refresh_drawn;
}

TEST(client_window, refresh_replaces_an_open_window_and_never_opens_one) {
    test_client_stubs_init(); CL_WindowClear();
    re.GetTextSize = refresh_text_size; re.DrawText = refresh_capture;
    refresh_send(UI_WINDOW_REFRESH, "Resume Game");
    T_ASSERT(!CL_WindowModalActive());
    T_STREQ(refresh_draw(), "");
    refresh_send(0, "Pause Game");
    T_ASSERT(CL_WindowModalActive());
    T_STREQ(refresh_draw(), "Pause Game");
    refresh_send(UI_WINDOW_REFRESH, "Resume Game");
    T_ASSERT(CL_WindowModalActive());
    T_STREQ(refresh_draw(), "Resume Game");
    CL_WindowClose(5);
    refresh_send(UI_WINDOW_REFRESH, "Pause Game");
    T_ASSERT(!CL_WindowModalActive());
    T_STREQ(refresh_draw(), "");
    CL_WindowClear();
}

static uint32_t refresh_lights;
static void refresh_light(drawImage_t const *image) { refresh_lights += image->texture == cl.pics[1]; }

static uint32_t refresh_lights_at(int x, int y) {
    CL_WindowMouseEvent(MENU_MOUSE_MOVE, x, y, 0);
    refresh_lights = 0;
    CL_WindowDraw();
    return refresh_lights;
}

/* A button is lit while the pointer is over it. Beside a modal window the client kept the last one, and compared its
 * window by the address of a layout long freed: Save was lit on the page that came back after a question (#3468). */
TEST(client_window, a_button_goes_dark_when_the_pointer_leaves_its_window) {
    uiGlueTextButton_t button = { .highlight.alphaFile = 1 };
    uiFrame_t save = { .number = 1, .flags = { .type = FT_GLUETEXTBUTTON }, .onclick = (cstring_t)(uintptr_t)1,
                       .size = { 0.2f, 0.2f }, .buffer = { &button, sizeof(button) } };
    save.points.x[FPP_MIN] = MAKE(uiFramePoint_t, .used = 1, .offset = 0.05f * UI_FRAMEPOINT_SCALE);
    save.points.y[FPP_MIN] = MAKE(uiFramePoint_t, .used = 1, .offset = -0.1f * UI_FRAMEPOINT_SCALE);
    test_client_stubs_init(); CL_WindowClear();
    cl.pics[1] = (texture_t *)&refresh_lights;
    re.DrawImageEx = refresh_light;
    refresh_send_frame(0, &save, "menu_save_ask");
    T_EQ(refresh_lights_at(128, 256), 1u);
    T_EQ(refresh_lights_at(900, 700), 0u);
    T_EQ(refresh_lights_at(128, 256), 1u);
    CL_WindowClear();
    test_client_stubs_init(); /* the planted picture is no one's to release */
}
