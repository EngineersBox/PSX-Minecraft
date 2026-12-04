#include "block_stair_mesher.h"

#include "meshing.h"
#include "block_solid_mesher.h"
#include "../../../blocks/blocks.h"
#include "../../../../logging/logging.h"

static TextureAttributes attributes[FACE_DIRECTION_COUNT] = {0};

INLINE static void meshTop(Chunk* chunk,
                           const PlaneMeshingDataKey* data,
                           const Texture* texture_override,
                           const TextureAttributes* texture_attributes_override,
                           const u32 x,
                           const u32 y,
                           const u8 rotation_index) { // 0: LEFT, 1: RIGHT, 2: BACK, 3: FRONT
    TextureAttributes* attribute = &attributes[data->face];
    *attribute = texture_attributes_override != NULL
        ? texture_attributes_override[data->face]
        : blockGetFaceAttributes(data->block->id, data->block->metadata_id)[data->face];
    const bool flip_sides = (rotation_index & 0b01) == 0;
    fixedi32 upper_x, lower_x;
    fixedi32 upper_y, lower_y;
    fixedi32 upper_w, lower_w;
    fixedi32 upper_h, lower_h;
    TextureAttributes upper_attributes, lower_attributes;
    if (rotation_index > 1) {
        // Split vertically
        upper_x = x * BLOCK_SIZE + (flip_sides * (BLOCK_SIZE >> 1));
        lower_x = x * BLOCK_SIZE + (!flip_sides * (BLOCK_SIZE >> 1));
        upper_y = lower_y = y * BLOCK_SIZE;
        upper_w = lower_w = BLOCK_SIZE >> 1;
        upper_h = lower_h = BLOCK_SIZE;
        upper_attributes = (TextureAttributes) {
            .u = attribute->u + flip_sides * (BLOCK_TEXTURE_SIZE >> 1),
            .v = attribute->v,
            .w = BLOCK_TEXTURE_SIZE >> 1,
            .h = BLOCK_TEXTURE_SIZE,
            .tint = attribute->tint
        };
        lower_attributes = (TextureAttributes) {
            .u = attribute->u + !flip_sides * (BLOCK_TEXTURE_SIZE >> 1),
            .v = attribute->v,
            .w = BLOCK_TEXTURE_SIZE >> 1,
            .h = BLOCK_TEXTURE_SIZE,
            .tint = attribute->tint
        };
    } else {
        // Split horizontally
        upper_x = lower_x = x * BLOCK_SIZE;
        upper_y = y * BLOCK_SIZE + (flip_sides * (BLOCK_SIZE >> 1));
        lower_y = y * BLOCK_SIZE + (!flip_sides * (BLOCK_SIZE >> 1));
        upper_w = lower_w = BLOCK_SIZE;
        upper_h = lower_h = BLOCK_SIZE >> 1;
        upper_attributes = (TextureAttributes) {
            .u = attribute->u,
            .v = attribute->v + flip_sides * (BLOCK_TEXTURE_SIZE >> 1),
            .w = BLOCK_TEXTURE_SIZE,
            .h = BLOCK_TEXTURE_SIZE >> 1,
            .tint = attribute->tint
        };
        lower_attributes = (TextureAttributes) {
            .u = attribute->u,
            .v = attribute->v + !flip_sides * (BLOCK_TEXTURE_SIZE >> 1),
            .w = BLOCK_TEXTURE_SIZE,
            .h = BLOCK_TEXTURE_SIZE >> 1,
            .tint = attribute->tint
        };
    }
    // NOTE: Top (back half upper):
    //       +---+
    //       |   |
    //       +---+
    *attribute = upper_attributes;
    MeshPrimitive* primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        attributes 
    );
    createVertices(
        chunk,
        primitive,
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
        primitive,
        data->block,
        data->face
    );
    // NOTE: Top (front half lower):
    //       +---+
    //       |   |
    //       +---+
    *attribute = lower_attributes;
    primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        attributes
    );
    createVertices(
        chunk,
        primitive,
        data->face,
        data->axis,
        BLOCK_SIZE >> 1,
        lower_x,
        lower_y,
        lower_w,
        lower_h
    );
    createNormal(
        &chunk->mesh,
        primitive,
        data->block,
        data->face
    );
}

INLINE static void meshLeft(Chunk* chunk,
                            const PlaneMeshingDataKey* data,
                            const Texture* texture_override,
                            const TextureAttributes* texture_attributes_override,
                            const u32 x,
                            const u32 y) {
    // NOTE: Upper:
    //       +-+
    //       | |
    //       +-+

    MeshPrimitive* primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        texture_attributes_override
    );
    createVertices(
        chunk,
        primitive,
        data->face,
        data->axis,
        0,
        x * BLOCK_SIZE,
        y * BLOCK_SIZE,
        BLOCK_SIZE >> 1,
        BLOCK_SIZE >> 1
    );
    createNormal(
        &chunk->mesh,
        primitive,
        data->block,
        data->face
    );
    // NOTE: Lower:
    //       +---+
    //       |   |
    //       +---+
    TextureAttributes* attribute = &attributes[data->face];
    *attribute = texture_attributes_override != NULL
        ? texture_attributes_override[data->face]
        : blockGetFaceAttributes(data->block->id, data->block->metadata_id)[data->face];
    *attribute = (TextureAttributes) {
        .u = attribute->u,
        .v = attribute->v + (BLOCK_TEXTURE_SIZE >> 1),
        .w = BLOCK_TEXTURE_SIZE,
        .h = BLOCK_TEXTURE_SIZE >> 1,
        .tint = attribute->tint
    };
    primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        attributes
    );
    createVertices(
        chunk,
        primitive,
        data->face,
        data->axis,
        0,
        x * BLOCK_SIZE,
        (y * BLOCK_SIZE) + (BLOCK_SIZE >> 1),
        BLOCK_SIZE,
        BLOCK_SIZE >> 1
    );
    createNormal(
        &chunk->mesh,
        primitive,
        data->block,
        data->face
    );
}

INLINE static void meshRight(Chunk* chunk,
                             const PlaneMeshingDataKey* data,
                             const Texture* texture_override,
                             const TextureAttributes* texture_attributes_override,
                             const u32 x,
                             const u32 y) {
    // NOTE: Upper:
    //         +-+
    //         | |
    //         +-+
    TextureAttributes* attribute = &attributes[data->face];
    *attribute = texture_attributes_override != NULL
        ? texture_attributes_override[data->face]
        : blockGetFaceAttributes(data->block->id, data->block->metadata_id)[data->face];
    *attribute = (TextureAttributes) {
        .u = attribute->u + (BLOCK_TEXTURE_SIZE >> 1),
        .v = attribute->v,
        .w = BLOCK_TEXTURE_SIZE >> 1,
        .h = BLOCK_TEXTURE_SIZE,
        .tint = attribute->tint
    };
    MeshPrimitive* primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        attributes 
    );
    createVertices(
        chunk,
        primitive,
        data->face,
        data->axis,
        0,
        (x * BLOCK_SIZE) + (BLOCK_SIZE >> 1),
        y * BLOCK_SIZE,
        BLOCK_SIZE >> 1,
        BLOCK_SIZE >> 1
    );
    createNormal(
        &chunk->mesh,
        primitive,
        data->block,
        data->face
    );
    // NOTE: Lower:
    //       +---+
    //       |   |
    //       +---+
    attribute = &attributes[data->face];
    *attribute = texture_attributes_override != NULL
        ? texture_attributes_override[data->face]
        : blockGetFaceAttributes(data->block->id, data->block->metadata_id)[data->face];
    *attribute = (TextureAttributes) {
        .u = attribute->u,
        .v = attribute->v + (BLOCK_TEXTURE_SIZE >> 1),
        .w = BLOCK_TEXTURE_SIZE,
        .h = BLOCK_TEXTURE_SIZE >> 1,
        .tint = attribute->tint
    };
    primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        attributes
    );
    createVertices(
        chunk,
        primitive,
        data->face,
        data->axis,
        0,
        x * BLOCK_SIZE,
        (y * BLOCK_SIZE) + (BLOCK_SIZE >> 1),
        BLOCK_SIZE,
        BLOCK_SIZE >> 1
    );
    createNormal(
        &chunk->mesh,
        primitive,
        data->block,
        data->face
    );
}

INLINE static void meshFront(Chunk* chunk,
                             const PlaneMeshingDataKey* data,
                             const Texture* texture_override,
                             const TextureAttributes* texture_attributes_override,
                             const u32 x,
                             const u32 y) {
    // NOTE: Upper face (back half upper):
    //       +---+
    //       |   |
    //       +---+
    MeshPrimitive* primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        texture_attributes_override
    );
    createVertices(
        chunk,
        primitive,
        data->face,
        data->axis,
        BLOCK_SIZE >> 1,
        x * BLOCK_SIZE,
        y * BLOCK_SIZE,
        BLOCK_SIZE,
        BLOCK_SIZE >> 1
    );
    createNormal(
        &chunk->mesh,
        primitive,
        data->block,
        data->face
    );
    // NOTE: Lower face (front half lower):
    //       +---+
    //       |   |
    //       +---+
    TextureAttributes* attribute = &attributes[data->face];
    *attribute = texture_attributes_override != NULL
        ? texture_attributes_override[data->face]
        : blockGetFaceAttributes(data->block->id, data->block->metadata_id)[data->face];
    *attribute = (TextureAttributes) {
        .u = attribute->u,
        .v = attribute->v + (BLOCK_TEXTURE_SIZE >> 1),
        .w = BLOCK_TEXTURE_SIZE,
        .h = BLOCK_TEXTURE_SIZE >> 1,
        .tint = attribute->tint
    };
    primitive = createPrimitive(
        &chunk->mesh,
        data,
        1,
        1,
        texture_override,
        attributes
    );
    createVertices(
        chunk,
        primitive,
        data->face,
        data->axis,
        0,
        y * BLOCK_SIZE,
        (x * BLOCK_SIZE) + (BLOCK_SIZE >> 1),
        BLOCK_SIZE,
        BLOCK_SIZE >> 1
    );
    createNormal(
        &chunk->mesh,
        primitive,
        data->block,
        data->face
    );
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
			return;
        case FACE_DIR_UP:
            meshTop(chunk, data, texture_override, texture_attributes_override, x, y, rotation_index);
			return;
        default:
            // Everything else is based on relative orientation
            break;
    }
    const u8 relative_face = FACE_DIR_LEFT + ((data->face - FACE_DIR_LEFT + rotation_index) % 4);
    switch (relative_face) {
        case FACE_DIR_LEFT:
            meshLeft(chunk, data, texture_override, texture_attributes_override, x, y);
			break;
        case FACE_DIR_RIGHT:
            meshRight(chunk, data, texture_override, texture_attributes_override, x, y);
			break;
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
        case FACE_DIR_FRONT:
            meshFront(chunk, data, texture_override, texture_attributes_override, x, y);
			break;
        default:
            errorAbort("[block_stair_mesher.c] Invalid orientation: %d\n", relative_face);
    }
}
