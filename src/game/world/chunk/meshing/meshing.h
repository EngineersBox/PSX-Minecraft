#pragma once

#ifndef _GAME_WORLD_CHUNK_MESHING__MESHING_H_
#define _GAME_WORLD_CHUNK_MESHING__MESHING_H_

#include "plane_meshing_data.h"
#include "../chunk_structure.h"
#include "../chunk_mesh.h"

#define currentRenderAttribute(primitive, mesh, attribute_field, index_field, count_field) ({ \
    (primitive)->index_field = (mesh)->count_field; \
    (&cvector_begin((mesh)->attribute_field)[(mesh)->count_field]); \
})

#define nextRenderAttribute(primitive, mesh, attribute_field, index_field, count_field) ({ \
    cvector_push_back((mesh)->attribute_field, (SVECTOR){0}); \
    __typeof__((mesh)->attribute_field) __ptr = currentRenderAttribute(primitive, mesh, attribute_field, index_field, count_field); \
    (mesh)->count_field++; \
    __ptr; \
})

extern const INDEX QUAD_INDICES[FACE_DIRECTION_COUNT];

typedef void (*MeshingFn)(Chunk* chunk,
                          const PlaneMeshingDataKey* data,
                          const Texture* texture_override,
                          const TextureAttributes* texture_attributes_override,
                          const u32 x,
                          const u32 y,
                          const u32 w,
                          const u32 h);

MeshPrimitive* createPrimitive(ChunkMesh* mesh,
                               const PlaneMeshingDataKey* data,
                               const u32 width, // Set to 0 to use attribute width
                               const u32 height, // Set to 0 to use attribute width
                               const Texture* texture_override,
                               const TextureAttributes texture_attributes_override[FACE_DIRECTION_COUNT]);

SVECTOR createVertex(const i32 chunk_origin_x,
                     const i32 chunk_origin_y,
                     const i32 chunk_origin_z,
                     const FaceDirection face_dir,
                     const fixedi32 axis, // [0, BLOCK_SIZE)
                     const fixedi32 axis_offset, // [0, BLOCK_SIZE)
                     const fixedi32 x, // [0, BLOCK_SIZE)
                     const fixedi32 y /* [0, BLOCK_SIZE) */);

void createVertices(Chunk* chunk,
                    MeshPrimitive* primitive,
                    const FaceDirection face_dir,
                    const i32 axis,
                    const fixedi32 axis_offset,
                    const fixedi32 x, // [0, BLOCK_SIZE)
                    const fixedi32 y, // [0, BLOCK_SIZE)
                    const fixedi32 w, // [0, BLOCK_SIZE)
                    const fixedi32 h /* [0, BLOCK_SIZE) */);

void createNormal(ChunkMesh* mesh,
                  MeshPrimitive* primitive,
                  const Block* block,
                  const FaceDirection face_dir,
                  const bool use_last_normal);

#endif // _GAME_WORLD_CHUNK_MESHING__MESHING_H_
