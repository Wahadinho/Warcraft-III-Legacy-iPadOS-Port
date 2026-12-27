/* hud_file_list.c — a file chooser in a game-authored panel: DecoratedMapListBox.fdf's list, with its backdrop and
 * scrollbar, cloned into the panel's empty list frame, as the game menu's Save/Load panel (hud_menu.c) and the score
 * screen's Save Replay panel (hud_save_replay.c) show their files; the names such a panel accepts, and its question
 * about one of them. */
#include "hud_local.h"
#include "common/replay_chooser.h"

/* `in->list` becomes the FT_LISTBOX named in->name filling in->slot; a click on a row puts its value into in->edit.
 * The list is a FRAMEDEF of the caller's, not a pooled frame: write it and its scrollbar after the panel. 1.29.2 clones
 * the decorated list for both panels (Warcraft III.exe 0x631fb1, 0x55aa32). MapListBox.fdf's, which stood here, is the
 * main menu's: its dark riveted frame lay over the thin gold one of the game's menus (#3468). */
bool UI_MakeFileList(uiFileList_t const *in) {
    frameDef_t *root;
    if (!in->slot || !DecoratedMapListBox_Load(in->art) ||
        !(root = UI_CloneFrameTree(in->art->DecoratedMapListBox, in->slot)) || !DecoratedMapListBox_Bind(in->art, root)) {
        fprintf(stderr, "WC3 HUD: failed to instantiate DecoratedMapListBox in %s\n", in->slot ? in->slot->Name : "<none>");
        return false;
    }
    UI_SetPoint(root, FRAMEPOINT_TOPLEFT, in->slot, FRAMEPOINT_TOPLEFT, 0.0f, 0.0f);
    UI_SetPoint(root, FRAMEPOINT_BOTTOMRIGHT, in->slot, FRAMEPOINT_BOTTOMRIGHT, 0.0f, 0.0f);
    /* Retail supplies list state inside this chooser; using only the empty slot lost its backdrop and scrollbar. */
    UI_InitFrame(in->list, FT_LISTBOX);
    snprintf(in->list->Name, sizeof(in->list->Name), "%s", in->name);
    UI_SetParent(in->list, root);
    UI_SetAllPoints(in->list);
    /* The list serializes Backdrop. Copying Texture lost both the fill and the edge of MapListBoxBackdrop. */
    in->list->Backdrop = in->art->MapListBoxBackdrop->Backdrop;
    in->list->ListBox.Border = UI_LIST_INSET;
    in->list->ListBox.RowHeight = UI_LIST_ROW_HEIGHT;
    in->list->ListBox.EditTarget = in->edit;
    UI_SetParent(in->art->MapListScrollBar, in->list);
    /* The FDF supplies only TOPRIGHT; retail list setup stretches the scrollbar to the chooser height. */
    UI_SetPoint(in->art->MapListScrollBar, FRAMEPOINT_TOPRIGHT, in->list, FRAMEPOINT_TOPRIGHT, 0.0f, 0.0f);
    UI_SetPoint(in->art->MapListScrollBar, FRAMEPOINT_BOTTOMRIGHT, in->list, FRAMEPOINT_BOTTOMRIGHT, 0.0f, 0.0f);
    if (in->text) in->list->Font = in->text->Font;
    /* A row is smaller than the name in the box: 1.29.2 writes a list it makes itself at this height of MiscUI.txt. */
    in->list->Font.Size = UI_DataFontHeight("MapListBoxItem", UI_LIST_FONT_SIZE);
    in->list->Font.Index = UI_DataFont("MapListBoxItem", UI_LIST_FONT_SIZE);
    in->list->Font.LabelFlags |= UILABEL_ICONS; /* each row begins with its file's picture, <Icon,N> */
    return true;
}

/* `text` asks GlobalStrings' `key` (OVERWRITE_MESSAGE, DELETE_REPLAY_MESSAGE, ...) about `name`, its %s. */
void UI_SetFileQuestion(frameDef_t *text, cstring_t key, cstring_t name) {
    cstring_t const message = UI_GetString(key), at = strstr(message, "%s");
    if (at) UI_SetText(text, "%.*s%s%s", (int)(at - message), message, name, at + 2);
    else UI_SetText(text, "%s", message);
}

/* A name a panel may save as or delete: one file in its folder, which every platform can store, and one that fits a
 * quoted command argument. */
bool UI_FileNameSafe(cstring_t name) { return UI_ChooserName(name); }
