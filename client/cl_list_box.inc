/* cl_list_box.inc - the rows of a list box and of a pop-up's menu, and how far they scroll. A part of cl_scrn.c: it
 * draws with that file's layout state. */

static int SCR_LayoutListBoxVisibleRows(uiFrame_t const *frame, rect_t const *view) {
    uiListBox_t const *lb;
    float item_height;

    if (!frame || !view || (frame->flags.type != FT_LISTBOX && frame->flags.type != FT_MENU) ||
        !frame->buffer.data || frame->buffer.size < sizeof(uiListBox_t) || view->h <= 0.0f) return 0;
    lb = frame->buffer.data;
    item_height = lb->itemHeight > 0.0f ? lb->itemHeight : 0.018f;
    /* A view authored to hold exactly N rows must not lose the last one to float rounding. */
    return MAX((int)floorf(view->h / item_height + 0.0001f), 1);
}

static int SCR_LayoutListBoxMaxScroll(uiFrame_t const *frame) {
    uiListBox_t const *lb;
    rect_t view;
    int count = 0, visible;

    if (!frame || (frame->flags.type != FT_LISTBOX && frame->flags.type != FT_MENU) || !frame->buffer.data ||
        frame->buffer.size < sizeof(uiListBox_t)) return 0;
    lb = frame->buffer.data;
    view = Rect_inset(SCR_LayoutRect(frame), lb->border);
    if (!strcmp(lb->fetchCommand, "FRAME_ROWS")) {
        FOR_LOOP(i, SCR_NumFrames()) {
            uiFrame_t const *child = SCR_Frame(i);
            if (child && child->parent == frame->number && child->flags.type != FT_SCROLLBAR) count++;
        }
    } else if (frame->text && *frame->text) {
        count = 1;
        for (cstring_t p = frame->text; *p; p++) if (*p == '\n') count++;
    }
    visible = SCR_LayoutListBoxVisibleRows(frame, &view);
    return MAX(count - visible, 0);
}

/* Whether the pointer is over this row of the window being drawn. */
static bool SCR_ListRowHovered(rect_t const *row) {
    vec2_t const point = SCR_ScreenToUI((int)mouse.origin.x, (int)mouse.origin.y);
    return layout_current_window && layout_current == layout_hovered && Rect_contains(row, &point);
}

/* One row: its bars, the picture its text begins with (<Icon,N>, in a list that takes pictures) and the text, cut at the
 * row's own edges, so no letter reaches the next row or the frame. A list's rows are 1.29.2's (#3468). Ours had a dim
 * blue bar smaller than the row, white text on it, no shadow, a picture no higher than a letter and no sign of the
 * pointer. A pop-up's rows (FT_MENU) still have that bar. */
static void SCR_DrawListRow(uiFrame_t const *frame, rect_t const *row, cstring_t text, bool picked) {
    uiListBox_t const *lb = frame->buffer.data;
    bool const menu = frame->flags.type == FT_MENU;
    rect_t const whole = { 0, 0, 1, 1 };
    drawText_t dt = SCR_GetDrawText(frame, row->w, text, &lb->text);
    unsigned icon;
    int taken = 0;

    dt.rect = dt.clip = *row;
    dt.flags = DRAW_CLIP;
    dt.halign = FONT_JUSTIFYLEFT;
    dt.valign = FONT_JUSTIFYMIDDLE;
    if (!dt.color.a) dt.color = COLOR32_WHITE;
    if (menu) {
        rect_t const bar = { row->x + 0.0025f, row->y + 0.0020f, MAX(0.0f, row->w - 0.0050f), MAX(0.0f, row->h - 0.0040f) };
        if (picked) re.DrawImage(CL_Pic(0), &bar, &whole, MAKE(color32_t, 32, 64, 180, 128));
        dt.shadowColor.a = 0;
        re.DrawText(&dt);
        return;
    }
    if (picked) re.DrawImage(CL_Pic(0), row, &whole, UI_LIST_PICKED_BAR), dt.color = UI_LIST_PICKED_TEXT;
    if (SCR_ListRowHovered(row)) re.DrawImage(CL_Pic(0), row, &whole, UI_LIST_HOVER_BAR);
    if (dt.icons && sscanf(text, "<Icon,%u>%n", &icon, &taken) == 1 && taken) {
        rect_t const at = { row->x + UI_LIST_ICON_X, row->y + (row->h - UI_LIST_ICON_SIZE) * 0.5f, UI_LIST_ICON_SIZE, UI_LIST_ICON_SIZE };
        texture_t const *picture = CL_Pic(icon); /* none while its file is loading; NULL draws a white square */
        if (picture) re.DrawImage(picture, &at, &whole, COLOR32_WHITE);
        dt.text = text + taken + strspn(text + taken, " ");
        dt.rect.x += UI_LIST_ICON_TEXT_X, dt.rect.w -= UI_LIST_ICON_TEXT_X;
        dt.textWidth = dt.rect.w;
    }
    re.DrawText(&dt);
}

void SCR_LayoutDrawListBox(uiFrame_t const *frame, rect_t const *screen) {
    uiListBox_t const *lb = frame->buffer.data;
    rect_t list_rect = Rect_inset(screen, lb->border);
    float item_height = lb->itemHeight > 0 ? lb->itemHeight : 0.018f;
    int16_t selectedIndex = lb->selectedIndex;
    uint32_t scrollOffset = 0;
    char items[MAX_LIST_FETCH_TEXT];

    SCR_LayoutDrawBackdrop2(frame->color, screen, &lb->background);

    uiFrame_t const *scrollbar = NULL;
    FOR_LOOP(i, SCR_NumFrames()) {
        uiFrame_t const *child = SCR_Frame(i);
        if (child && child->parent == frame->number && child->flags.type == FT_SCROLLBAR) {
            scrollbar = child; break;
        }
    }
    uint32_t maxScroll = (uint32_t)SCR_LayoutListBoxMaxScroll(frame);
    /* The rows end before the scroll bar, which is drawn only when they overflow; a short list's use its place. */
    if (scrollbar && maxScroll) {
        float sw = MAX(SCR_LayoutRect(scrollbar)->w, 0.0f);
        if (sw > 0 && sw < list_rect.w) list_rect.w -= sw;
    }
    scrollOffset = maxScroll
        ? (uint32_t)lroundf(MIN(MAX(frame->value, 0.0f), 1.0f) * maxScroll)
        : 0;
    if (scrollbar) ((uiFrame_t *)scrollbar)->value = maxScroll ? scrollOffset / (float)maxScroll : 0.0f;
    if (!frame->text || !*frame->text) return;

    snprintf(items, sizeof(items), "%s", frame->text);
    char *save = NULL;
    char *line = strtok_r(items, "\n", &save);
    int index  = 0;
    while (line && index < (int)scrollOffset) { line = strtok_r(NULL, "\n", &save); index++; }

    /* Warsmash creates floor(viewHeight / itemHeight) row frames.  Keep the
     * renderer on the same whole-row count used by scrolling and hit-testing;
     * drawing a partial extra row makes the visual list disagree with both. */
    uint32_t const visible_rows = (uint32_t)SCR_LayoutListBoxVisibleRows(frame, &list_rect);
    rect_t row = { list_rect.x, list_rect.y, list_rect.w, item_height };
    for (uint32_t drawn = 0; line && drawn < visible_rows; drawn++, index++, row.y += item_height) {
        char *hidden = strchr(line, '\t');
        if (hidden) *hidden = '\0';
        SCR_DrawListRow(frame, &row, line, index == selectedIndex);
        line = strtok_r(NULL, "\n", &save);
    }
}
