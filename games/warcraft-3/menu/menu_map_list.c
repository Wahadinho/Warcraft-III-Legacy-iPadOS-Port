/*
 * menu_map_list.c — what the screens with a MapListBox share about its rows: putting a row in only when it changed,
 * and moving the selection past the notes between groups of search results (map_search.c makes those); and, for the two
 * screens that load a game, the rows of 1.29.2's file list and the selected save's map in the map info pane. The control
 * itself is drawn by controls/menu_control_map_list.h and clicked through menu_render.c.
 */
#include <math.h>
#include <string.h>

#include "menu_local.h"
#include "generated/map_info_pane.h"

/* item as the list's row `index`; true when that changed what the row shows. A screen that rebuilds its list each
 * frame moves the list's generation only then: a double click needs both clicks on one generation. */
bool UI_SetMapListRow(uiMapListState_t *list, uint32_t index, uiMapListItem_t const *item) {
    if (index >= UI_MAX_MAP_LIST_ITEMS) return false;
    if (index < list->count && !memcmp(&list->items[index], item, sizeof(*item))) return false;
    memcpy(&list->items[index], item, sizeof(*item));
    return true;
}

/* The row a selection meant for `index` takes: a note is passed over in the direction the selection moves, and the
 * other way at the list's end. The selected row stays when there is no other. */
uint32_t UI_MapListStep(uiMapListState_t const *list, uint32_t index) {
    bool const up = index < list->selected;
    for (uint32_t i = index; i < list->count; i += up ? UINT32_MAX : 1)
        if (list->items[i].kind != UI_MAP_ITEM_NOTE) return i;
    for (uint32_t i = index; i < list->count; i += up ? 1 : UINT32_MAX)
        if (list->items[i].kind != UI_MAP_ITEM_NOTE) return i;
    return list->selected;
}

/* Scrolls so the selected row shows, with the note above it when the list moves up to it. */
void UI_MapListReveal(uiMapListState_t *list, uint32_t visible_rows) {
    uint32_t const note = list->selected && list->selected < list->count && list->items[list->selected - 1].kind == UI_MAP_ITEM_NOTE;
    if (list->selected - note < list->scroll) list->scroll = list->selected - note;
    if (list->selected >= list->scroll + visible_rows) list->scroll = list->selected - visible_rows + 1;
}

/* The list glides to where the wheel or the keys scrolled it, in about a tenth of a second. */
void UI_MapListGlide(uiMapListState_t *list, int msec) {
    float const target = (float)list->scroll, diff = target - list->visualScroll;
    list->visualScroll = fabsf(diff) < 0.001f ? target : list->visualScroll + diff * MIN((float)msec / 90.0f, 1.0f);
}

/* The rows of 1.29.2's file lists, the game menu's and the main menu's alike (#3468). Set after UI_BindMapList. */
void UI_SetFileListRows(frameDef_t *list) {
    uiMapListControl_t *rows = &list->MapListControl;
    rows->VisibleRows = UI_FILE_LIST_ROWS;
    rows->RowHeight = UI_LIST_ROW_HEIGHT;
    rows->InsetX = rows->InsetY = UI_LIST_INSET;
    rows->FontSize = UI_LIST_FONT_SIZE;
}

/* The container's list or pane, filling it: the copy made on an earlier visit, else a new one of the template. */
frameDef_t *UI_FillContainer(frameDef_t *container, frameDef_t const *template_root) {
    frameDef_t *root = template_root ? UI_FindChildFrame(container, template_root->Name) : NULL;
    if (!root && template_root) root = UI_CloneFrameTree(template_root, container);
    if (!root) return NULL;
    UI_SetPoint(root, FRAMEPOINT_TOPLEFT, container, FRAMEPOINT_TOPLEFT, 0.0f, 0.0f);
    UI_SetPoint(root, FRAMEPOINT_BOTTOMRIGHT, container, FRAMEPOINT_BOTTOMRIGHT, 0.0f, 0.0f);
    return root;
}

/* `map` in the info pane, as the custom game shows a map. An empty path is no map: retail's pane is blank then, without
 * the players' icon. A blank text keeps its line, so the rows below it stay where they are. */
void UI_ShowPaneMap(struct MapInfoPane_s const *pane, uiMapListItem_t const *map) {
    char players[16];
    PATHSTR preview = "";
    struct { frameDef_t *frame; cstring_t text; } const rows[] = {
        { pane->MaxPlayersValue, map->players ? players : "" },
        { pane->MapNameValue, map->name },
        { pane->SuggestedPlayersValue, map->suggestedPlayers },
        { pane->MapSizeValue, map->mapSize },
        { pane->MapTilesetValue, map->tileset },
        { pane->MapDescValue, map->description },
    };
    snprintf(players, sizeof(players), "%u", map->players);
    if (map->path[0]) UI_FindMapPreviewTexture(map->path, preview, sizeof(preview));
    UI_ShowMapPreview(pane->MinimapImage, preview);
    UI_ShowMapInfoAuth(pane, map->strongSigned);
    if (pane->MaxPlayersIcon) UI_SetHidden(pane->MaxPlayersIcon, !map->path[0]);
    FOR_LOOP(i, sizeof(rows) / sizeof(*rows)) if (rows[i].frame) UI_SetText(rows[i].frame, "%s", rows[i].text[0] ? rows[i].text : " ");
}
