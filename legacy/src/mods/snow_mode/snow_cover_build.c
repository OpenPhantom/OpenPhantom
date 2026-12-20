/* snow_cover_build.c: see snow_cover_build.h. The engine records it reads are described where
 * they are read, in snow_cover_read.c. */
#include "snow_cover_build.h"

#include "snow_cover_read.h"
#include "snow_indoor.h"

#include "common/memory.h"

#include <windows.h>

#include <stdlib.h>
#include <string.h>

/* How often a stage looks at the clock: a cell read is two guarded copies, a floor test a few
 * dozen comparisons. */
#define CELLS_PER_LOOK     64u
#define FLOORS_PER_LOOK    256u

enum { STAGE_IDLE, STAGE_READING, STAGE_LINKING, STAGE_FLOORS, STAGE_DONE, STAGE_FAILED };

static struct {
    snow_world_key_t   key;
    const uint8_t     *indoor;
    int                stage;
    uint32_t           cells;
    uint32_t           pos;
    uint32_t          *cell_ptr;
    uint32_t          *face_start;
    uint32_t          *ref_start;
    snow_cover_face_t *faces;
    uint32_t           face_count;
    uint32_t           face_cap;
    uint32_t          *refs;
    uint32_t           ref_count;
    uint32_t           ref_cap;
    float             *verts;
    snow_roof_t       *roofs;
    int32_t           *roof_of;
    uint32_t          *cell_start;
    uint32_t          *cell_roofs;
    float             *cell_top;
    uint32_t          *by_addr_keys;
    uint32_t          *by_addr_values;
    snow_ptr_map_t     by_addr;
    uint32_t          *covered_keys;
    uint32_t          *covered_values;
    snow_ptr_map_t     covered;
    snow_roof_index_t  index;
    snow_build_stats_t stats;
} build;

static double now_ms(void)
{
    LARGE_INTEGER count;
    LARGE_INTEGER rate;

    QueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&rate);
    return (double)count.QuadPart * 1000.0 / (double)rate.QuadPart;
}

static bool grow(void **array, uint32_t *cap, uint32_t need, size_t size)
{
    uint32_t wanted = (*cap == 0u) ? 1024u : *cap;
    void    *bigger;

    if (need <= *cap) {
        return true;
    }
    while (wanted < need) {
        wanted *= 2u;
    }
    bigger = realloc(*array, (size_t)wanted * size);
    if (bigger == NULL) {
        return false;
    }
    *array = bigger;
    *cap   = wanted;
    return true;
}

static bool push_face(const uint8_t *record, uint32_t addr)
{
    if (!grow((void **)&build.faces, &build.face_cap, build.face_count + 1u,
              sizeof *build.faces)) {
        return false;
    }
    snow_cover_take_face(record, addr, &build.faces[build.face_count++]);
    return true;
}

static bool push_ref(uint32_t addr)
{
    if (!grow((void **)&build.refs, &build.ref_cap, build.ref_count + 1u, sizeof *build.refs)) {
        return false;
    }
    build.refs[build.ref_count++] = addr;
    return true;
}

void snow_cover_build_free(void)
{
    free(build.cell_ptr);
    free(build.face_start);
    free(build.ref_start);
    free(build.faces);
    free(build.refs);
    free(build.verts);
    free(build.roofs);
    free(build.roof_of);
    free(build.cell_start);
    free(build.cell_roofs);
    free(build.cell_top);
    free(build.by_addr_keys);
    free(build.by_addr_values);
    free(build.covered_keys);
    free(build.covered_values);
    memset(&build, 0, sizeof build);
}

/* The cell pointer array, one guarded copy. */
void snow_cover_build_start(const snow_world_key_t *key, const uint8_t *indoor)
{
    snow_cover_build_free();
    build.key        = *key;
    build.indoor     = indoor;
    build.cells      = key->width * key->height;
    build.cell_ptr   = (uint32_t *)malloc(build.cells * sizeof(uint32_t));
    build.face_start = (uint32_t *)malloc((build.cells + 1u) * sizeof(uint32_t));
    build.ref_start  = (uint32_t *)malloc((build.cells + 1u) * sizeof(uint32_t));
    build.stage      = (build.cell_ptr != NULL && build.face_start != NULL &&
                        build.ref_start != NULL &&
                        memory_try_read(key->grid, build.cell_ptr,
                                        build.cells * sizeof(uint32_t)))
                       ? STAGE_READING : STAGE_FAILED;
}

static int read_stage(double deadline)
{
    while (build.pos < build.cells) {
        if ((build.pos % CELLS_PER_LOOK) == 0u && now_ms() > deadline) {
            return STAGE_READING;
        }
        build.face_start[build.pos] = build.face_count;
        build.ref_start[build.pos]  = build.ref_count;
        if (!snow_cover_read_cell(build.cell_ptr[build.pos], push_face, push_ref,
                                  &build.stats.slots)) {
            return STAGE_FAILED;
        }
        ++build.pos;
    }
    build.face_start[build.cells] = build.face_count;
    build.ref_start[build.cells]  = build.ref_count;
    return STAGE_LINKING;
}

/* Every face by its engine address, and every list entry turned into the number of its face.
 * A listed face no cell holds as its own is read on its own. */
static bool link_faces(void)
{
    uint32_t capacity = snow_ptr_map_capacity(build.face_count + build.ref_count);
    uint32_t i;

    build.by_addr_keys   = (uint32_t *)calloc(capacity, sizeof(uint32_t));
    build.by_addr_values = (uint32_t *)malloc((size_t)capacity * sizeof(uint32_t));
    if (capacity == 0u ||
        !snow_ptr_map_init(&build.by_addr, build.by_addr_keys, build.by_addr_values,
                           capacity)) {
        return false;
    }
    for (i = 0; i < build.face_count; ++i) {
        (void)snow_ptr_map_put(&build.by_addr, build.faces[i].addr, i);
    }
    for (i = 0; i < build.ref_count; ++i) {
        uint32_t face;
        uint8_t  record[SNOW_SLOT_SIZE];

        if (!snow_ptr_map_get(&build.by_addr, build.refs[i], &face)) {
            if (!memory_try_read(build.refs[i], record, sizeof record) ||
                !push_face(record, build.refs[i])) {
                return false;
            }
            face = build.face_count - 1u;
            (void)snow_ptr_map_put(&build.by_addr, build.refs[i], face);
        }
        build.refs[i] = face;
    }
    return true;
}

/* The vertex table, one copy of as much of it as the faces name. */
static bool read_vertices(void)
{
    uint32_t most = 0;
    uint32_t i;
    uint8_t *table;
    bool     read;

    for (i = 0; i < build.face_count; ++i) {
        uint32_t k;

        for (k = 0; k < build.faces[i].corners && k < 4u; ++k) {
            most = (build.faces[i].index[k] > most) ? build.faces[i].index[k] : most;
        }
    }
    table       = (uint8_t *)malloc((size_t)(most + 1u) * SNOW_VERTEX_STRIDE);
    build.verts = (float *)malloc((size_t)(most + 1u) * 3u * sizeof(float));
    read        = table != NULL && build.verts != NULL &&
                  memory_try_read(build.key.vertices, table, (most + 1u) * SNOW_VERTEX_STRIDE);
    for (i = 0; read && i <= most; ++i) {
        memcpy(&build.verts[i * 3u], table + i * SNOW_VERTEX_STRIDE, 3u * sizeof(float));
    }
    free(table);
    return read;
}

static bool corners_of(const snow_cover_face_t *face, float corner[4][3])
{
    uint32_t k;

    if (face->corners < 3u || face->corners > 4u) {
        return false;
    }
    for (k = 0; k < face->corners; ++k) {
        memcpy(corner[k], &build.verts[face->index[k] * 3u], 3u * sizeof(float));
    }
    return true;
}

/* A cell's run of roofs: its own faces' and its lists'. */
static uint32_t fill_cell(uint32_t c, uint32_t total)
{
    uint32_t i;

    build.cell_start[c] = total;
    build.cell_top[c]   = -3.0e38f;
    for (i = build.face_start[c]; i < build.face_start[c + 1u]; ++i) {
        if (build.roof_of[i] >= 0) {
            build.cell_roofs[total++] = (uint32_t)build.roof_of[i];
        }
    }
    for (i = build.ref_start[c]; i < build.ref_start[c + 1u]; ++i) {
        if (build.roof_of[build.refs[i]] >= 0) {
            build.cell_roofs[total++] = (uint32_t)build.roof_of[build.refs[i]];
        }
    }
    for (i = build.cell_start[c]; i < total; ++i) {
        float top = build.roofs[build.cell_roofs[i]].top;

        build.cell_top[c] = (top > build.cell_top[c]) ? top : build.cell_top[c];
    }
    return total;
}

static bool make_roofs(void)
{
    uint32_t c;
    uint32_t i;
    uint32_t total = 0;

    build.roofs      = (snow_roof_t *)malloc((size_t)build.face_count * sizeof(snow_roof_t));
    build.roof_of    = (int32_t *)malloc((size_t)build.face_count * sizeof(int32_t));
    build.cell_start = (uint32_t *)malloc((build.cells + 1u) * sizeof(uint32_t));
    build.cell_top   = (float *)malloc(build.cells * sizeof(float));
    build.cell_roofs = (uint32_t *)malloc(((size_t)build.face_start[build.cells] +
                                           build.ref_count + 1u) * sizeof(uint32_t));
    if (build.roofs == NULL || build.roof_of == NULL || build.cell_start == NULL ||
        build.cell_top == NULL || build.cell_roofs == NULL) {
        return false;
    }
    for (i = 0; i < build.face_count; ++i) {
        float corner[4][3];

        build.roof_of[i] = -1;
        if (snow_cover_roof_candidate(&build.faces[i]) && corners_of(&build.faces[i], corner) &&
            snow_roof_make((const float (*)[3])corner, build.faces[i].corners,
                           build.faces[i].normal, &build.roofs[build.stats.roofs])) {
            build.roof_of[i] = (int32_t)build.stats.roofs++;
        }
    }
    for (c = 0; c < build.cells; ++c) {
        total = fill_cell(c, total);
    }
    build.cell_start[build.cells] = total;
    build.index.width      = build.key.width;
    build.index.height     = build.key.height;
    build.index.cell_start = build.cell_start;
    build.index.cell_roofs = build.cell_roofs;
    build.index.cell_top   = build.cell_top;
    build.index.roofs      = build.roofs;
    return true;
}

static int link_stage(void)
{
    uint32_t capacity;

    if (!link_faces() || !read_vertices() || !make_roofs()) {
        return STAGE_FAILED;
    }
    capacity             = snow_ptr_map_capacity(build.face_count);
    build.covered_keys   = (uint32_t *)calloc(capacity, sizeof(uint32_t));
    build.covered_values = (uint32_t *)malloc((size_t)capacity * sizeof(uint32_t));
    if (capacity == 0u ||
        !snow_ptr_map_init(&build.covered, build.covered_keys, build.covered_values,
                           capacity)) {
        return STAGE_FAILED;
    }
    build.stats.faces = build.face_count;
    build.pos = 0u;
    return STAGE_FLOORS;
}

static void middle_of(const float corner[4][3], uint32_t corners, float middle[3])
{
    uint32_t k;

    middle[0] = 0.0f;
    middle[1] = 0.0f;
    middle[2] = 0.0f;
    for (k = 0; k < corners; ++k) {
        middle[0] += corner[k][0] / (float)corners;
        middle[1] += corner[k][1] / (float)corners;
        middle[2] += corner[k][2] / (float)corners;
    }
}

/* A floor that stays where it is is covered when a roof lies over its middle or its middle's
 * cell is painted. */
static int floor_stage(double deadline)
{
    while (build.pos < build.face_count) {
        const snow_cover_face_t *face = &build.faces[build.pos];
        float                    corner[4][3];
        float                    middle[3];

        if ((build.pos % FLOORS_PER_LOOK) == 0u && now_ms() > deadline) {
            return STAGE_FLOORS;
        }
        ++build.pos;
        if (!snow_cover_floor_candidate(face) || !corners_of(face, corner)) {
            continue;
        }
        ++build.stats.floors;
        middle_of((const float (*)[3])corner, face->corners, middle);
        if (snow_roof_above(&build.index, middle[0], middle[1], middle[2], SNOW_ROOF_CLEARANCE,
                            SNOW_ROOF_REACH)) {
            build.stats.covered += snow_ptr_map_put(&build.covered, face->addr, 1u) ? 1u : 0u;
        } else if (snow_indoor_at(build.indoor, build.key.width, build.key.height, middle[0],
                                  middle[1]) &&
                   snow_ptr_map_put(&build.covered, face->addr, 1u)) {
            ++build.stats.covered;
            ++build.stats.painted;
        }
    }
    return STAGE_DONE;
}

snow_build_result_t snow_cover_build_step(double budget_ms)
{
    double started = now_ms();
    double deadline = started + budget_ms;

    if (build.stage == STAGE_READING) {
        build.stage = read_stage(deadline);
    }
    if (build.stage == STAGE_LINKING) {
        build.stage = link_stage();
    }
    if (build.stage == STAGE_FLOORS) {
        build.stage = floor_stage(deadline);
    }
    ++build.stats.frames;
    build.stats.milliseconds += now_ms() - started;
    return (build.stage == STAGE_DONE)     ? SNOW_BUILD_DONE
           : (build.stage == STAGE_FAILED) ? SNOW_BUILD_FAILED
                                           : SNOW_BUILD_WORKING;
}

const snow_roof_index_t *snow_cover_build_index(void)
{
    return (build.stage == STAGE_DONE) ? &build.index : NULL;
}

const snow_build_stats_t *snow_cover_build_stats(void)
{
    return &build.stats;
}

bool snow_cover_build_covered(uint32_t face)
{
    return build.stage == STAGE_DONE && snow_ptr_map_get(&build.covered, face, NULL);
}
