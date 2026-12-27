#ifndef WC3_R_UNIT_SLOPE_H
#define WC3_R_UNIT_SLOPE_H

#include "common/shared.h"

/* Ground-unit slope lean from Units\UnitUI.slk (maxPitch, maxRoll, elevPts, elevRad) plus optional war3campaign.w3u /
 * war3map.w3u overrides (#3462). Owned by games/warcraft-3/renderer so entityState_t and wire format stay unchanged. */
typedef struct {
    uint32_t id;
    int32_t elev_pts;
    float elev_rad;
    float max_pitch_deg;
    float max_roll_deg;
} w3UnitSlopeRow_t;

void R_W3LoadUnitSlopeData(void);
void R_W3ReloadUnitSlopeMapOverrides(void);
void R_W3FreeUnitSlopeData(void);
w3UnitSlopeRow_t const *R_W3FindUnitSlope(uint32_t class_id);

/* Evaluates terrain pitch and roll (radians, matching Quaternion_fromOrientation: +pitch tilts front +X uphill,
 * +roll lifts left +Y uphill) clamped to maxPitch/maxRoll. Returns true when non-zero tilt applies. */
bool R_W3UnitSlopeAngles(uint32_t class_id, float x, float y, float yaw, float scale,
                         float *out_pitch, float *out_roll);

#ifdef BZ_TESTS
void R_W3UnitSlopeSetTestRows(w3UnitSlopeRow_t const *rows, uint32_t count);
void R_W3UnitSlopeApplyW3UBuffer(uint8_t const *buf, size_t size);
void R_W3UnitSlopeClearOverrides(void);
#endif

#endif
