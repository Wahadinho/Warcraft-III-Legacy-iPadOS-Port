#ifndef CMD_WORDS_H
#define CMD_WORDS_H

/* How a line becomes the words of a command: for the console (Cmd_TokenizeString, common/cmd.c) and for the line a
 * client sends (SV_ExecuteUserCommand, server/sv_user.c). The server runs on a thread of its own, so it reads into its
 * own words rather than the console's. */

#include <ctype.h>
#include "shared.h"

/* Copies the next word of `text` and returns what follows it, NULL when no word is left. "a b" is one word, in which \"
 * and \\ stand for " and \. A // outside quotes ends the line. What does not fit into `size` bytes is the next word. */
static inline cstring_t Cmd_NextWord(cstring_t text, string_t word, size_t size) {
    size_t len = 0;

    while (isspace((unsigned char)*text)) text++;
    if (!*text || (text[0] == '/' && text[1] == '/')) return NULL;
    if (*text == '"') {
        for (text++; *text && *text != '"' && len + 1 < size; word[len++] = *text++)
            if (*text == '\\' && (text[1] == '"' || text[1] == '\\')) text++;
        if (*text == '"') text++;
    } else {
        while (*text && !isspace((unsigned char)*text) && !(text[0] == '/' && text[1] == '/') && len + 1 < size)
            word[len++] = *text++;
    }
    word[len] = '\0';
    return text;
}

#endif
