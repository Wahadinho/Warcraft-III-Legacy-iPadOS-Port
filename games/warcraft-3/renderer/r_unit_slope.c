/*
 * r_unit_slope.c -- ground-unit slope lean from Units\UnitUI.slk (maxPitch, maxRoll, elevPts, elevRad) and map object
 * overrides (war3campaign.w3u, war3map.w3u) (#3462).
 */
#include "r_unit_slope.h"
#include "renderer/r_local.h"
#include "common/stb_slk.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define W3_SLOPE_DEFAULT_RADIUS 50.0f // world units; UnitUI.slk's modal elevRad when a row omits or zeroes it
#define W3_SLOPE_MIN_SCALE      0.25f // floor for sample radius scaling on tiny units
#define W3_SLOPE_MAX_SCALE      4.0f  // cap for sample radius scaling on giant units
#define W3_SLOPE_DEG2RAD        ((float)M_PI / 180.0f)

static slkField_t const w3_unit_slope_schema[] = {
    { "",         offsetof(w3UnitSlopeRow_t, id),            STB_SLK_FOURCC },
    { "elevPts",  offsetof(w3UnitSlopeRow_t, elev_pts),      STB_SLK_INT    },
    { "elevRad",  offsetof(w3UnitSlopeRow_t, elev_rad),      STB_SLK_FLOAT  },
    { "maxPitch", offsetof(w3UnitSlopeRow_t, max_pitch_deg), STB_SLK_FLOAT  },
    { "maxRoll",  offsetof(w3UnitSlopeRow_t, max_roll_deg),  STB_SLK_FLOAT  },
    { NULL }
};

static w3UnitSlopeRow_t *w3_slope_rows;
static uint32_t w3_slope_count;
static slkIndex_t w3_slope_idx;

static w3UnitSlopeRow_t *w3_slope_overrides;
static uint32_t w3_slope_override_count;
static uint32_t w3_slope_override_cap;

#ifdef BZ_TESTS
static w3UnitSlopeRow_t const *w3_slope_test_rows;
static uint32_t w3_slope_test_count;
#endif

static w3UnitSlopeRow_t const *slope_find_base(uint32_t class_id) {
#ifdef BZ_TESTS
    if (w3_slope_test_rows) {
        FOR_LOOP(i, w3_slope_test_count)
            if (w3_slope_test_rows[i].id == class_id) return w3_slope_test_rows + i;
    }
#endif
    return (w3UnitSlopeRow_t const *)FS_SLKLookup(&w3_slope_idx, class_id);
}

static w3UnitSlopeRow_t *slope_find_override(uint32_t class_id) {
    FOR_LOOP(i, w3_slope_override_count)
        if (w3_slope_overrides[i].id == class_id) return w3_slope_overrides + i;
    return NULL;
}

static w3UnitSlopeRow_t *slope_upsert_override(uint32_t class_id, uint32_t base_id) {
    w3UnitSlopeRow_t *existing = slope_find_override(class_id);
    if (existing) return existing;
    if (w3_slope_override_count == w3_slope_override_cap) {
        uint32_t const next = w3_slope_override_cap ? w3_slope_override_cap * 2 : 32;
        w3UnitSlopeRow_t *grown = realloc(w3_slope_overrides, next * sizeof(*grown));
        if (!grown) return NULL;
        w3_slope_overrides = grown;
        w3_slope_override_cap = next;
    }
    w3UnitSlopeRow_t *row = w3_slope_overrides + w3_slope_override_count++;
    w3UnitSlopeRow_t const *base = base_id ? R_W3FindUnitSlope(base_id) : slope_find_base(class_id);
    if (base) *row = *base;
    else memset(row, 0, sizeof(*row));
    row->id = class_id;
    return row;
}

static bool w3u_read_u32(uint8_t const *buf, size_t size, size_t *pos, uint32_t *out) {
    if (*pos + 4 > size) return false;
    memcpy(out, buf + *pos, 4);
    *pos += 4;
    return true;
}

static bool w3u_read_f32(uint8_t const *buf, size_t size, size_t *pos, float *out) {
    if (*pos + 4 > size) return false;
    memcpy(out, buf + *pos, 4);
    *pos += 4;
    return true;
}

static bool w3u_skip_str(uint8_t const *buf, size_t size, size_t *pos) {
    while (*pos < size) {
        if (!buf[(*pos)++]) return true;
    }
    return false;
}

/* Parses one war3campaign.w3u / war3map.w3u buffer, applying only the four slope fields (umxp, umxr, uept, uerd)
 * while inheriting base rows for custom units. */
static void slope_apply_w3u_buffer(uint8_t const *buf, size_t size) {
    size_t pos = 0;
    uint32_t version = 0;
    if (!buf || !w3u_read_u32(buf, size, &pos, &version) || (version != 1 && version != 2)) return;
    FOR_LOOP(table, 2) {
        uint32_t obj_count = 0;
        if (!w3u_read_u32(buf, size, &pos, &obj_count)) return;
        FOR_LOOP(o, obj_count) {
            uint32_t orig_id = 0, new_id = 0, mod_count = 0;
            if (!w3u_read_u32(buf, size, &pos, &orig_id) ||
                !w3u_read_u32(buf, size, &pos, &new_id) ||
                !w3u_read_u32(buf, size, &pos, &mod_count)) return;
            uint32_t const target_id = table == 1 && new_id ? new_id : orig_id;
            w3UnitSlopeRow_t *row = table == 1 && new_id ? slope_upsert_override(target_id, orig_id) : NULL;
            FOR_LOOP(m, mod_count) {
                uint32_t field_id = 0, var_type = 0, end_id = 0;
                int32_t ival = 0;
                float fval = 0.0f;
                if (!w3u_read_u32(buf, size, &pos, &field_id) ||
                    !w3u_read_u32(buf, size, &pos, &var_type)) return;
                if (var_type == 0) {
                    uint32_t raw = 0;
                    if (!w3u_read_u32(buf, size, &pos, &raw)) return;
                    ival = (int32_t)raw;
                } else if (var_type == 1 || var_type == 2) {
                    if (!w3u_read_f32(buf, size, &pos, &fval)) return;
                } else if (var_type == 3) {
                    if (!w3u_skip_str(buf, size, &pos)) return;
                } else {
                    return;
                }
                if (!w3u_read_u32(buf, size, &pos, &end_id)) return;
                if (field_id == MAKEFOURCC('u','m','x','p') || field_id == MAKEFOURCC('u','m','x','r') ||
                    field_id == MAKEFOURCC('u','e','p','t') || field_id == MAKEFOURCC('u','e','r','d')) {
                    if (!row) row = slope_upsert_override(target_id, table == 1 ? orig_id : 0);
                    if (!row) continue;
                    if (field_id == MAKEFOURCC('u','m','x','p') && (var_type == 1 || var_type == 2))
                        row->max_pitch_deg = fval;
                    else if (field_id == MAKEFOURCC('u','m','x','r') && (var_type == 1 || var_type == 2))
                        row->max_roll_deg = fval;
                    else if (field_id == MAKEFOURCC('u','e','p','t') && var_type == 0)
                        row->elev_pts = ival;
                    else if (field_id == MAKEFOURCC('u','e','r','d') && (var_type == 1 || var_type == 2))
                        row->elev_rad = fval;
                }
            }
        }
    }
}

static void slope_free_overrides(void) {
    free(w3_slope_overrides);
    w3_slope_overrides = NULL;
    w3_slope_override_count = 0;
    w3_slope_override_cap = 0;
}

void R_W3LoadUnitSlopeData(void) {
    FS_SLKFreeIndex(&w3_slope_idx);
    FS_SLKFreeRows(w3_unit_slope_schema, w3_slope_rows, w3_slope_count, sizeof(w3UnitSlopeRow_t));
    w3_slope_rows = NULL;
    w3_slope_count = 0;
    if (!ri.LoadSlk) return;
    w3_slope_count = ri.LoadSlk("Units\\UnitUI.slk", w3_unit_slope_schema,
                                (void **)&w3_slope_rows, sizeof(w3UnitSlopeRow_t));
    FS_SLKBuildIndex(&w3_slope_idx, w3_slope_rows, w3_slope_count, sizeof(w3UnitSlopeRow_t));
}

void R_W3ReloadUnitSlopeMapOverrides(void) {
    static cstring_t const files[2] = { "war3campaign.w3u", "war3map.w3u" };
    slope_free_overrides();
    if (!ri.FS_ReadFile || !ri.FS_FreeFile) return;
    FOR_LOOP(i, 2) {
        void *buf = NULL;
        int const size = ri.FS_ReadFile(files[i], &buf);
        if (size > 0 && buf) slope_apply_w3u_buffer((uint8_t const *)buf, (size_t)size);
        if (buf) ri.FS_FreeFile(buf);
    }
}

void R_W3FreeUnitSlopeData(void) {
    slope_free_overrides();
    FS_SLKFreeIndex(&w3_slope_idx);
    FS_SLKFreeRows(w3_unit_slope_schema, w3_slope_rows, w3_slope_count, sizeof(w3UnitSlopeRow_t));
    w3_slope_rows = NULL;
    w3_slope_count = 0;
}

w3UnitSlopeRow_t const *R_W3FindUnitSlope(uint32_t class_id) {
    w3UnitSlopeRow_t const *ov = class_id ? slope_find_override(class_id) : NULL;
    if (ov) return ov;
    return class_id ? slope_find_base(class_id) : NULL;
}

static float slope_clamp(float value, float limit) {
    return value > limit ? limit : (value < -limit ? -limit : value);
}

bool R_W3UnitSlopeAngles(uint32_t class_id, float x, float y, float yaw, float scale,
                         float *out_pitch, float *out_roll) {
    w3UnitSlopeRow_t const *row = R_W3FindUnitSlope(class_id);
    if (!row || (row->max_pitch_deg <= 0.0f && row->max_roll_deg <= 0.0f) ||
        !isfinite(x) || !isfinite(y) || !isfinite(yaw))
        return false;

    float const clamped_scale = scale > 0.0f ? MAX(W3_SLOPE_MIN_SCALE, MIN(W3_SLOPE_MAX_SCALE, scale)) : 1.0f;
    float const r = (row->elev_rad > 1.0f ? row->elev_rad : W3_SLOPE_DEFAULT_RADIUS) * clamped_scale;
    float const fx = cosf(yaw), fy = sinf(yaw);
    float const lx = -fy, ly = fx;
    float pitch = 0.0f, roll = 0.0f;

    if (row->elev_pts == 3) {
        /* Three-point tripod (e.g. Siege Engine hmtt): nose at +fwd*r, rear wheels at -0.5*fwd*r +/- 0.866*left*r. */
        float const half_r = 0.5f * r, side_r = 0.8660254f * r;
        float const zf = R_GetHeightAtPoint(x + fx * r, y + fy * r);
        float const zrl = R_GetHeightAtPoint(x - fx * half_r + lx * side_r, y - fy * half_r + ly * side_r);
        float const zrr = R_GetHeightAtPoint(x - fx * half_r - lx * side_r, y - fy * half_r - ly * side_r);
        pitch = atan2f(zf - 0.5f * (zrl + zrr), 1.5f * r);
        roll = atan2f(zrl - zrr, 2.0f * side_r);
    } else if (row->elev_pts == 4) {
        /* Four-corner wheel footprint (e.g. Demolisher ocat) on the radius-r circle. */
        float const d = 0.70710678f * r;
        float const zfl = R_GetHeightAtPoint(x + (fx + lx) * d, y + (fy + ly) * d);
        float const zfr = R_GetHeightAtPoint(x + (fx - lx) * d, y + (fy - ly) * d);
        float const zbl = R_GetHeightAtPoint(x + (-fx + lx) * d, y + (-fy + ly) * d);
        float const zbr = R_GetHeightAtPoint(x + (-fx - lx) * d, y + (-fy - ly) * d);
        pitch = atan2f(0.5f * (zfl + zfr) - 0.5f * (zbl + zbr), 2.0f * d);
        roll = atan2f(0.5f * (zfl + zbl) - 0.5f * (zfr + zbr), 2.0f * d);
    } else {
        /* Two-point and default ('-') ground units (Knight, Kodo Beast, Footman, Crypt Fiend): axial samples at +/-r. */
        float const zf = R_GetHeightAtPoint(x + fx * r, y + fy * r);
        float const zb = R_GetHeightAtPoint(x - fx * r, y - fy * r);
        float const zl = R_GetHeightAtPoint(x + lx * r, y + ly * r);
        float const zr = R_GetHeightAtPoint(x - lx * r, y - ly * r);
        pitch = atan2f(zf - zb, 2.0f * r);
        roll = atan2f(zl - zr, 2.0f * r);
    }

    float const max_pitch = row->max_pitch_deg > 0.0f ? row->max_pitch_deg * W3_SLOPE_DEG2RAD : 0.0f;
    float const max_roll = row->max_roll_deg > 0.0f ? row->max_roll_deg * W3_SLOPE_DEG2RAD : 0.0f;
    *out_pitch = slope_clamp(pitch, max_pitch);
    *out_roll = slope_clamp(roll, max_roll);
    return *out_pitch != 0.0f || *out_roll != 0.0f;
}

#ifdef BZ_TESTS
void R_W3UnitSlopeSetTestRows(w3UnitSlopeRow_t const *rows, uint32_t count) {
    w3_slope_test_rows = rows;
    w3_slope_test_count = count;
}

void R_W3UnitSlopeApplyW3UBuffer(uint8_t const *buf, size_t size) {
    slope_apply_w3u_buffer(buf, size);
}

void R_W3UnitSlopeClearOverrides(void) {
    slope_free_overrides();
}
#endif
