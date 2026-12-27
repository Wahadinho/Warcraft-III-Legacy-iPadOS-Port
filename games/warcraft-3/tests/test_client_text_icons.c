/* #534. The renderer treats <Icon,1> as text only when the client supplies no icon table. */
#include <string.h>

#include "test.h"
#include "../../client/client.h"
#include "../../client/ui_layout.h"

void test_client_stubs_init(void);
void SCR_LayoutDrawListBox(uiFrame_t const *frame, rect_t const *screen);

static bool row_drawn;
static texture_t const **row_icons;

static void capture_row(drawText_t const *text) {
    row_drawn = true;
    T_STREQ(text->text, "<Icon,1>");
    row_icons = text->icons;
}

/* What a list drew: the picture before its first name, the bars over its rows, and the names. */
static uint8_t row_picture; /* stands in for a loaded texture */
static struct { rect_t picture, picked, hovered, name[2]; color32_t color[2]; uint32_t names; } rows_seen;

static void capture_name(drawText_t const *text) {
    T_ASSERT(rows_seen.names < 2);
    T_STREQ(text->text, rows_seen.names ? "Second" : "First"); /* without the picture's code */
    rows_seen.name[rows_seen.names % 2] = text->rect, rows_seen.color[rows_seen.names % 2] = text->color;
    rows_seen.names++;
}

static void capture_image(texture_t const *texture, rect_t const *screen, rect_t const *uv, color32_t color) {
    color32_t const picked = UI_LIST_PICKED_BAR, hovered = UI_LIST_HOVER_BAR;
    (void)uv;
    if (texture == (texture_t const *)&row_picture) rows_seen.picture = *screen;
    else if (!memcmp(&color, &picked, sizeof(color))) rows_seen.picked = *screen;
    else if (!memcmp(&color, &hovered, sizeof(color))) rows_seen.hovered = *screen;
}

TEST(client_layout, literal_icon_in_label) {
    uiLabel_t label = { .flags = UILABEL_CUT_AT_WRAP | UILABEL_MAX_LINES(2) };
    uiFrame_t frame = { .parent = UI_PARENT, .flags.type = FT_STRING };
    drawText_t text;
    test_client_stubs_init();
    text = SCR_GetDrawText(&frame, 0.1f, "<Icon,1>", &label);
    T_STREQ(text.text, "<Icon,1>");
    T_NULL(text.icons);
    label.flags |= UILABEL_ICONS;
    text = SCR_GetDrawText(&frame, 0.1f, "<Icon,1> 100", &label);
    T_ASSERT(text.icons == cl.pics);
    T_EQ(text.maxLines, 2);
}

TEST(client_layout, literal_icon_in_list_row) {
    uiListBox_t list = { .itemHeight = 0.020f, .selectedIndex = -1 };
    uiFrame_t frame = { .number = 1, .flags.type = FT_LISTBOX, .text = "<Icon,1>\tkey",
                        .size = { .width = 0.2f, .height = 0.1f } };
    rect_t screen = { 0, 0, 0.2f, 0.1f };
    test_client_stubs_init();
    SCR_Clear(NULL);
    frame.buffer.data = &list;
    frame.buffer.size = sizeof(list);
    row_drawn = false;
    re.DrawText = capture_row, re.DrawImage = capture_image; /* an earlier test's pointer may be over the row */
    SCR_LayoutDrawListBox(&frame, &screen);
    T_ASSERT(row_drawn);
    T_NULL(row_icons);
}

/* 1.29.2's rows (#3468): a row's picture is almost as high as the row and its name stands right of it; the picked row has
 * a blue bar over its whole width and a golden name, the row under the pointer a pale bar. The picture was drawn as a
 * letter of the text, 17 px of its 24, and the bar was smaller than the row, under a white name. */
TEST(client_layout, a_list_row_has_its_picture_its_bar_and_its_colour) {
    uiListBox_t list = { .itemHeight = UI_LIST_ROW_HEIGHT, .border = UI_LIST_INSET, .selectedIndex = 1, .text.flags = UILABEL_ICONS };
    uiFrame_t frame = { .number = 1, .flags.type = FT_LISTBOX, .text = "<Icon,1>First\ta\n<Icon,2>Second\tb",
                        .size = { .width = 0.2f, .height = 0.1f }, .buffer = { .data = &list, .size = sizeof(list) } };
    color32_t const gold = UI_LIST_PICKED_TEXT;
    test_client_stubs_init();
    SCR_WindowPrepare(NULL, NULL);
    SCR_LayoutSetPointer(NULL, 0, false);
    mouse.origin = (vec2_t){ 100, 20 };
    vec2_t const at = SCR_ScreenToUI(100, 20);
    rect_t const screen = { at.x - 0.05f, at.y - UI_LIST_INSET - 0.01f, 0.2f, 0.1f }; /* the pointer is over the first row */
    rect_t const first = { screen.x + 0.013f, screen.y + 0.013f, 0.2f - 0.026f, 0.02f };
    cl.pics[1] = (texture_t const *)&row_picture; /* the second row's is not loaded yet, which must not draw a white square */
    memset(&rows_seen, 0, sizeof(rows_seen));
    re.DrawText = capture_name, re.DrawImage = capture_image;
    SCR_LayoutDrawListBox(&frame, &screen);

    T_EQ(rows_seen.names, 2u);
    T_FEQ(rows_seen.picture.x, first.x + 0.005f, 0.0001f);
    T_FEQ(rows_seen.picture.y, first.y + (0.02f - 0.01875f) / 2, 0.0001f);
    T_FEQ(rows_seen.picture.w, 0.01875f, 0.0001f);
    T_FEQ(rows_seen.picture.h, 0.01875f, 0.0001f);
    FOR_LOOP(i, 2) T_FEQ(rows_seen.name[i].x, first.x + 0.02875f, 0.0001f);
    T_FEQ(rows_seen.hovered.y, first.y, 0.0001f);
    T_FEQ(rows_seen.picked.x, first.x, 0.0001f);
    T_FEQ(rows_seen.picked.y, first.y + 0.02f, 0.0001f);
    T_FEQ(rows_seen.picked.w, first.w, 0.0001f);
    T_FEQ(rows_seen.picked.h, 0.02f, 0.0001f);
    T_ASSERT(!memcmp(&rows_seen.color[1], &gold, sizeof(gold)));
    T_ASSERT(memcmp(&rows_seen.color[0], &gold, sizeof(gold)));
    cl.pics[1] = NULL;
}
