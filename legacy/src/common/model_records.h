/* model_records.h: the engine's object, model and mesh records, cut down to the fields read here.
 *
 * Shared by the DLLs that draw something of their own on a model as the engine draws it. Each
 * offset is quoted with an instruction that reads it. The records are only ever read through
 * memory_try_read: the engine allocates and frees them.
 */
#ifndef COMMON_MODEL_RECORDS_H
#define COMMON_MODEL_RECORDS_H

#include <stddef.h>
#include <stdint.h>

/* --- bapObj, the object bapobj_drawAll (0x00411028) walks ------------------------------------
 *   +0x9C  its rdThing, pushed to bapthing_dispatch at 0x004116EA */
#define BAP_OBJ_THING 0x9Cu

/* --- rdThing, as far as +0x15C --------------------------------------------------------------- */
typedef struct rd_thing {
    int32_t  type;             /* +0x000  1 is a model: bapthing_dispatch's table at 0x00417993
                                *         sends 1 to rdThing_Draw */
    uint32_t model;            /* +0x004  rdModel3, read at 0x0040FE88 */
    uint8_t  gap0[0x18];
    uint32_t node_matrices;    /* +0x020  one mat34 per node, by node->num (0x004100C1) */
    uint32_t node_rotations;   /* +0x024 */
    uint32_t node_hidden;      /* +0x028  int32 per node, by node->num (0x00410106) */
    uint32_t mesh_hidden;      /* +0x02C  int32 per mesh, by node->meshIdx (0x004100B5) */
    uint32_t colours[0x40];    /* +0x030  lit colours per mesh, by mesh->index (0x0040F633) */
    uint8_t  gap1[0x20];
    float    alpha;            /* +0x150  0 to 1, read at 0x0040FF15 */
    float    largest_scale;    /* +0x154 */
    float    dissolve;         /* +0x158  not 0 explodes the mesh face by face (0x0040F456) */
} rd_thing_t;
_Static_assert(offsetof(rd_thing_t, model) == 0x04, "rdThing model");
_Static_assert(offsetof(rd_thing_t, node_matrices) == 0x20, "rdThing node matrices");
_Static_assert(offsetof(rd_thing_t, node_hidden) == 0x28, "rdThing hidden nodes");
_Static_assert(offsetof(rd_thing_t, mesh_hidden) == 0x2C, "rdThing hidden meshes");
_Static_assert(offsetof(rd_thing_t, colours) == 0x30, "rdThing colour arrays");
_Static_assert(offsetof(rd_thing_t, alpha) == 0x150, "rdThing alpha");
_Static_assert(offsetof(rd_thing_t, dissolve) == 0x158, "rdThing dissolve");
_Static_assert(sizeof(rd_thing_t) == 0x15C, "rdThing as far as the dissolve");

#define RD_THING_MODEL       1
#define RD_COLOUR_SLOTS      0x40u

/* --- rdModel3, as far as the node array ------------------------------------------------------ */
typedef struct rd_geoset {
    uint32_t count;            /* meshes */
    uint32_t meshes;           /* rdMesh[count], 0x70 each (the geoset +4 at 0x004100DC) */
} rd_geoset_t;

typedef struct rd_model {
    char            name[0x24];      /* +0x00  the 3DO name; "jawa" is compared here by the
                                      *        model scale cheat in rdThing_Draw */
    rd_geoset_t geosets[4];      /* +0x24  at model + 0x24 + index * 8 (0x0041001F) */
    uint32_t        geoset_count;    /* +0x44 */
    uint32_t        materials;       /* +0x48 */
    uint32_t        gap0;
    uint32_t        default_geoset;  /* +0x50  taken when the thing's own choice is -1
                                      *        (0x00410016) */
    uint32_t        node_count;      /* +0x54  0x00483F82 */
    uint32_t        nodes;           /* +0x58  node records, 0xB4 each (0x00483F85) */
} rd_model_t;
_Static_assert(offsetof(rd_model_t, geosets) == 0x24, "rdModel3 geosets");
_Static_assert(offsetof(rd_model_t, default_geoset) == 0x50, "rdModel3 default geoset");
_Static_assert(offsetof(rd_model_t, node_count) == 0x54, "rdModel3 node count");
_Static_assert(offsetof(rd_model_t, nodes) == 0x58, "rdModel3 nodes");
_Static_assert(sizeof(rd_model_t) == 0x5C, "rdModel3 as far as the nodes");

/* --- rdHierarchyNode, 0xB4 bytes (the stride at 0x0048466E) ---------------------------------- */
typedef struct rd_node {
    char     name[0x40];       /* +0x00  compared by bytes against the table at 0x004AA448 */
    uint32_t flags;            /* +0x40 */
    uint32_t num;              /* +0x44  the node's matrix and hidden slot (0x004100BE) */
    uint32_t type;             /* +0x48 */
    int32_t  mesh;             /* +0x4C  -1 for none (0x004100A7) */
    uint32_t parent;           /* +0x50  a node record, 0 at the root (0x004852F6) */
    uint32_t child_count;      /* +0x54 */
    uint32_t child;            /* +0x58 */
    uint32_t sibling;          /* +0x5C */
    float    pivot[3];         /* +0x60 */
    float    bind_position[3]; /* +0x6C */
    float    bind_euler[3];    /* +0x78 */
    float    bind[12];         /* +0x84  the rest pose, copied whole into the node's matrix when
                                *         no animation drives it (0x00484652) */
} rd_node_t;
_Static_assert(offsetof(rd_node_t, num) == 0x44, "node num");
_Static_assert(offsetof(rd_node_t, mesh) == 0x4C, "node mesh");
_Static_assert(offsetof(rd_node_t, parent) == 0x50, "node parent");
_Static_assert(offsetof(rd_node_t, bind) == 0x84, "node rest matrix");
_Static_assert(sizeof(rd_node_t) == 0xB4, "a node is 0xB4 bytes");

/* --- rdMesh, 0x70 bytes (the stride at 0x004100CC to 0x004100DF) ----------------------------- */
typedef struct rd_mesh {
    char     name[0x20];
    uint32_t colour_slot;      /* +0x20  its colour array in the thing (0x0040F630) */
    uint32_t geometry_mode;    /* +0x24  0 is not drawn (0x0040F210) */
    int32_t  light_mode;       /* +0x28 */
    uint32_t gap0;
    uint32_t positions;        /* +0x30  float[3] per vertex (0x0040F35C) */
    uint8_t  gap1[0x14];
    uint32_t vertex_count;     /* +0x48  0x0040F359 */
    uint8_t  gap2[0x24];
} rd_mesh_t;
_Static_assert(offsetof(rd_mesh_t, colour_slot) == 0x20, "mesh colour slot");
_Static_assert(offsetof(rd_mesh_t, geometry_mode) == 0x24, "mesh geometry mode");
_Static_assert(offsetof(rd_mesh_t, positions) == 0x30, "mesh positions");
_Static_assert(offsetof(rd_mesh_t, vertex_count) == 0x48, "mesh vertex count");
_Static_assert(sizeof(rd_mesh_t) == 0x70, "a mesh is 0x70 bytes");

/* A node matrix, the engine's mat34. */
#define RD_MATRIX_SIZE 0x30u

#endif /* COMMON_MODEL_RECORDS_H */
