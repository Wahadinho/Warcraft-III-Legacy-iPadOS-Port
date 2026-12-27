/* save_commands.h - the commands of the Game Menu's Save Game and Load Game pages and of a quick save or load
 * (g_save_commands.c), for the command table in player/g_commands.c. */
#ifndef save_commands_h
#define save_commands_h

#include "../g_local.h"

void CMD_MenuSaveGame(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuLoadGame(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuSaveNamed(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuLoadNamed(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuDeleteNamed(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuSaveAsk(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuDeleteAsk(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuAskYes(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuSaveQuick(edict_t *clent, uint32_t argc, cstring_t argv[]);
void CMD_MenuLoadQuick(edict_t *clent, uint32_t argc, cstring_t argv[]);

#endif
