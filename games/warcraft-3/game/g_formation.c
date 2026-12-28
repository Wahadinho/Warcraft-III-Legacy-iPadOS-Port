/*
 * g_formation.c -- formation movement: each player's preference and the one order Alt flips it for.
 *
 * In 1.29.2 a group move walks at its slowest member's speed while the player's formation preference is on, the
 * default; the minimap's Formation button and Alt-F turn it off, and each unit then walks at its own speed. Alt held
 * on an order flips the preference for that order, when the player's Formation toggle option is on; the client then
 * ends the order in "formation" (docs/games/warcraft-3/formation-movement.md). Both are input state, never saved.
 */
#include "g_local.h"
#include "core/machine.h"

static uint32_t formation_off;             /* machines (G_ClientViewBit) with formation off; each map starts with all on */
static gameClient_t const *formation_flip; /* the client whose command in dispatch ended in "formation" */

/* The Formation button rides the console layer and shows this state, so a change drops the affected consoles' cache
 * (gold -1) and the next resource-bar pass sends the button with its new art, as the Creep Display button does. */
void G_SetFormationOn(int32_t player, bool on) {
    uint32_t const mask = player < 0 ? ~0u : G_PlayerSelectionMask((uint32_t)player);
    if (on) formation_off &= ~mask;
    else formation_off |= mask;
    FOR_LOOP(i, game.max_clients) if (player < 0 || game.clients[i].ps.number == (uint32_t)player)
        game.clients[i].resourcebar.gold = -1;
}

void G_SetClientFormationOn(gameClient_t *client, bool on) {
    if (!client) return;
    uint32_t const bit = G_ClientViewBit(client);
    if (on) formation_off &= ~bit;
    else formation_off |= bit;
    client->resourcebar.gold = -1;
}

bool G_ClientFormationOn(gameClient_t const *client) { return client && !(formation_off & G_ClientViewBit(client)); }

void G_ForgetFormation(uint32_t machine) {
    if (machine < 32) formation_off &= ~(1u << machine);
}

bool G_FormationOn(uint32_t player) { return player < MAX_PLAYERS && !(formation_off & (1u << player)); }

/* Set around one command's dispatch (G_ClientCommand); returns the flip it replaces, so a nested command keeps it. */
gameClient_t const *G_SetFormationFlip(gameClient_t const *client) {
    gameClient_t const *outer = formation_flip;
    formation_flip = client;
    return outer;
}

/* Whether the order in dispatch moves the player's group in formation: the preference, flipped by Alt. */
bool G_OrderKeepsFormation(gameClient_t const *client) {
    return client && G_ClientFormationOn(client) != (formation_flip == client);
}
