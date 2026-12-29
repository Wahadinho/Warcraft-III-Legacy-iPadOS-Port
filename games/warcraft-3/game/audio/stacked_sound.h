#ifndef AUDIO_STACKED_SOUND_H
#define AUDIO_STACKED_SOUND_H

#include <stdio.h>
#include "g_local.h"
#include "jass/jass.h"

/* Stacked ambient sound regions (RegisterStackedSound / UnregisterStackedSound) and TerrainArt\Weather.slk
 * AmbientSound loops (audio/stacked_sound.c, #3460). */

void G_ResetStackedAmbientSounds(void);
void G_RegisterStackedSound(gsound_t *sound, bool by_position, float width, float height);
void G_UnregisterStackedSound(gsound_t const *sound, bool by_position, float width, float height);
void G_RunStackedAmbientSounds(void);
bool G_IsStackedAmbientCarrier(edict_t const *ent);
void G_CustomizeStackedAmbient(gameClient_t const *viewer, edict_t const *ent, entityState_t *state);
bool G_WriteStackedSounds(FILE *f);
bool G_ReadStackedSounds(FILE *f);

#ifdef BZ_TESTS
void G_SetWeatherSoundSLK(cstring_t slk_text);
#endif

#endif
