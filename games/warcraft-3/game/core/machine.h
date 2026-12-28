#ifndef CORE_MACHINE_H
#define CORE_MACHINE_H

/* The machine that acts in a client, as an index below MAX_PEERS for what each machine keeps of its own: its player's
 * options, its CustomKeys.txt, what it was last sent. It is the place of the machine's selection bit (G_ClientViewBit,
 * core/g_views.c): the player's number, or one above the players' for the second machine of a co-op player. With no
 * machine acting it is the player's own, the host's. What was kept by player was the choice of the machine that spoke
 * last, for both (#3303). */
#include "g_local.h"

static inline uint32_t G_ClientMachine(gameClient_t const *client) {
    return (uint32_t)__builtin_ctz(G_ClientViewBit(client));
}
void G_ForgetMachine(uint32_t machine); /* it left its player: what it told of the player's choices goes with it */
void G_SpreadCameraDistance(gameClient_t const *client, bool scripted); /* player/camera_prefs.c */
uint32_t G_ClientExtraViewCount(gameClient_t const *client); /* core/g_views.c */
void G_VisitEveryClientView(edict_t *player, uint32_t modal, bool open, void (*apply)(edict_t *, uint32_t, bool));
void G_RefreshQuestPause(void); /* core/g_main.c */
bool G_ClientFormationOn(gameClient_t const *client); /* g_formation.c */
void G_SetClientFormationOn(gameClient_t *client, bool on);
void G_ForgetFormation(uint32_t machine);
bool G_ClientCreepCampMarkersShown(gameClient_t const *client); /* world/g_minimap_markers.c */
void G_SetClientCreepCampMarkersShown(gameClient_t *client, bool shown);
void G_ForgetCreepCamps(uint32_t machine);

#endif
