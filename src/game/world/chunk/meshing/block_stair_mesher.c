#include "block_stair_mesher.h"

#include "meshing.h"
#include "block_solid_mesher.h"
#include "../../../blocks/blocks.h"
#include "../../../../logging/logging.h"

INLINE static void meshTop(Chunk* chunk,
                           const PlaneMeshingDataKey* data,
                           const Texture* texture_override,
                           const TextureAttributes* texture_attributes_override,
                           const u32 x,
                           const u32 y,
                           const u8 rotation_index) { // 0: LEFT, 1: RIGHT, 2: BACK, 3: FRONT
    const TextureAttributes* attributes = texture_attributes_override != NULL
        ? &texture_attributes_override[data->face]
        : &blockGetFaceAttributes(data->block->id, data->block->metadata_id)[data->face];
    const bool flip_sides = (rotation_index & 0b01) == 0;
    fixedi32 upper_x, lower_x;
    fixedi32 upper_y, lower_y;
    fixedi32 upper_w, lower_w;
    fixedi32 upper_h, lower_h;
    TextureAttributes upper_attributes, lower_attributes;
    if (rotation_index > 1) {
        // Split vertically
        upper_x = x * ONE_BLOCK + (flip_sides * (ONE_BLOCK >> 1));
        lower_x = x * ONE_BLOCK + (!flip_sides * (ONE_BLOCK >> 1));
        upper_y = lower_y = y * ONE_BLOCK;
        upper_w = lower_w = ONE_BLOCK >> 1;
        upper_h = lower_h = ONE_BLOCK;
        upper_attributes = (TextureAttributes) {
            .u = attributes->u + flip_sides * (BLOCK_TEXTURE_SIZE >> 1),
            .v = attributes->v,
            .w = BLOCK_TEXTURE_SIZE >> 1,
            .h = BLOCK_TEXTURE_SIZE,
            .tint = vec3_rgb(0)
        };
        lower_attributes = (TextureAttributes) {
            .u = attributes->u + !flip_sides * (BLOCK_TEXTURE_SIZE >> 1),
            .v = attributes->v,
            .w = BLOCK_TEXTURE_SIZE >> 1,
            .h = BLOCK_TEXTURE_SIZE,
            .tint = vec3_rgb(0)
        };
    } else {
        // Split horizontally
        upper_x = lower_x = x * ONE_BLOCK;
        upper_y = y * ONE_BLOCK + (flip_sides * (ONE_BLOCK >> 1));
        lower_y = y * ONE_BLOCK + (!flip_sides * (ONE_BLOCK >> 1));
        upper_w = lower_w = ONE_BLOCK;
        upper_h = lower_h = ONE_BLOCK >> 1;
        upper_attributes = (TextureAttributes) {
            .u = attributes->u,
            .v = attributes->v + flip_sides * (BLOCK_TEXTURE_SIZE >> 1),
            .w = BLOCK_TEXTURE_SIZE,
            .h = BLOCK_TEXTURE_SIZE >> 1,
            .tint = vec3_rgb(0)
        };
        upper_attributes = (TextureAttributes) {
            .u = attributes->u,
            .v = attributes->v + !flip_sides * (BLOCK_TEXTURE_SIZE >> 1),
            .w = BLOCK_TEXTURE_SIZE,
            .h = BLOCK_TEXTURE_SIZE >> 1,
            .tint = vec3_rgb(0)
        };
    }
    // NOTE: Top (back half upper):
    //       +---+
    //       |   |
    //       +---+
    MeshPrimitive* upper_primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        &upper_attributes 
    );
    createVertices(
        chunk,
        upper_primitive,
        data->face,
        data->axis,
        0,
        upper_x,
        upper_y,
        upper_w,
        upper_h
    );
    createNormal(
        &chunk->mesh,
        upper_primitive,
        data->block,
        data->face
    );
    // NOTE: Top (front half lower):
    //       +---+
    //       |   |
    //       +---+
    MeshPrimitive* lower_primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        &lower_attributes
    );
    createVertices(
        chunk,
        lower_primitive,
        data->face,
        data->axis,
        ONE_BLOCK >> 1,
        lower_x,
        lower_y,
        lower_w,
        lower_h
    );
    createNormal(
        &chunk->mesh,
        lower_primitive,
        data->block,
        data->face
    );
}

INLINE static void meshLeft(Chunk* chunk,
                            const PlaneMeshingDataKey* data,
                            const Texture* texture_override,
                            const TextureAttributes* texture_attributes_override,
                            const u32 x,
                            const u32 y,
                            const u8 rotation_index) {
    // TODO: Upper:
    //       +-+
    //       | |
    //       +-+

    MeshPrimitive* upper_primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        texture_attributes_override
    );
    // TODO: Lower:
    //       +---+
    //       |   |
    //       +---+
}

INLINE static void meshRight(Chunk* chunk,
                             const PlaneMeshingDataKey* data,
                             const Texture* texture_override,
                             const TextureAttributes* texture_attributes_override,
                             const u32 x,
                             const u32 y,
                             const u8 rotation_index) {
    // TODO: Upper:
    //         +-+
    //         | |
    //         +-+
    // TODO: Lower:
    //       +---+
    //       |   |
    //       +---+
}

INLINE static void meshFront(Chunk* chunk,
                             const PlaneMeshingDataKey* data,
                             const Texture* texture_override,
                             const TextureAttributes* texture_attributes_override,
                             const u32 x,
                             const u32 y,
                             const u8 rotation_index) {
    // TODO: Upper face (back half upper):
    //       +---+
    //       |   |
    //       +---+
    // TODO: Lower face (front half lower):
    //       +---+
    //       |   |
    //       +---+
}

void meshBlockTypeStair(Chunk* chunk,
                        const PlaneMeshingDataKey* data,
                        const Texture* texture_override,
                        const TextureAttributes* texture_attributes_override,
                        const u32 x,
                        const u32 y,
                        UNUSED const u32 w,
                        UNUSED const u32 h) {
    const u8 rotation_index = data->block->orientation - FACE_DIR_LEFT;
    switch (data->face) {
        case FACE_DIR_DOWN:
        case FACE_DIR_BACK:
            meshBlockTypeSolid(
                chunk,
                data,
                texture_override,
                texture_attributes_override,
                x,
                y,
                1,
                1
            );
			break;
        case FACE_DIR_UP:
            meshTop(chunk, data, texture_override, texture_attributes_override, x, y, rotation_index);
			break;
        case FACE_DIR_LEFT:
            meshLeft(chunk, data, texture_override, texture_attributes_override, x, y, rotation_index);
			break;
        case FACE_DIR_RIGHT:
            meshRight(chunk, data, texture_override, texture_attributes_override, x, y, rotation_index);
			break;
        case FACE_DIR_FRONT:
            meshFront(chunk, data, texture_override, texture_attributes_override, x, y, rotation_index);
			break;
    }
    UNIMPLEMENTED();
}
