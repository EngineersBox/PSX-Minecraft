#include "plane_meshing_data.h"

#include "../../../../structure/hashmap.h"
#include "../../../../util/bits.h"

#define COMPARE_METADATA_BIT 0
#define COMPARE_ORIENTATION_BIT 1
#define ALWAYS_DIFFERENT_BIT 2

// Bit 0: compare metadata
// Bit 1: compare orientation
// Bit 2: skip comparisons, always different
// Bit 3-7: unused
const u8 BLOCK_TYPE_COMPARISON_PROPERTIES[BLOCK_TYPE_COUNT] = {
    [BLOCK_TYPE_EMPTY]=0b000,
    [BLOCK_TYPE_SOLID]=0b011,
    // Orientation indicates direction facing, metadata is unused
    [BLOCK_TYPE_STAIR]=0b010,
    // Metadata indicates top, bottom or full block slab,
    // orientation is unused
    [BLOCK_TYPE_SLAB]=0b001,
    // Metadata determines joining to neighbouring blocks,
    // orientation is unused
    [BLOCK_TYPE_FENCE]=0b010,
    // Cannot merge diagonal faces
    [BLOCK_TYPE_CROSS]=0b100,
    // Metadata determines growth stage
    [BLOCK_TYPE_HASH]=0b001,
    // Flat sub-block, always different and stateful
    [BLOCK_TYPE_PLATE]=0b100,
    // Metadata determines top or bottom section, and
    // orientation determines placement and open/closed
    [BLOCK_TYPE_DOOR]=0b011,
    // Metadata determines open or closed and orientation
    // determines placement
    [BLOCK_TYPE_TRAP_DOOR]=0b011,
    // ALawys different sub-block
    [BLOCK_TYPE_ROD]=0b100,
    // Metadata determines level and orientation determines
    // flow direction
    [BLOCK_TYPE_LIQUID]=0b011,
};

int plane_meshing_data_compare(const void* a, const void* b, UNUSED void* ignored) {
    const PlaneMeshingData* pa = a;
    const PlaneMeshingData* pb = b;
    // NOTE: Extracing fields into variables is necessary
    //       to avoid sizeof_alignof_typeof_bitfield
    const FaceDirection face_a = pa->key.face;
    const FaceDirection face_b = pb->key.face;
    const int axis = cmp(face_a, face_b);
    if (axis != 0) {
        // Different faces being meshed
        return axis;
    }
    if (pa->key.block->id != pb->key.block->id) {
        // Never meshed together
        return 1;
    }
    const u8 bitmap = BLOCK_TYPE_COMPARISON_PROPERTIES[pa->key.block->id];
    if (bitmapGetBit(bitmap, ALWAYS_DIFFERENT_BIT)) {
        return 1;
    }
    if (bitmapGetBit(bitmap, COMPARE_METADATA_BIT)) {
        const int metadata_id = cmp(pa->key.block->metadata_id, pb->key.block->metadata_id);
        if (metadata_id != 0) {
            return metadata_id;
        }
    }
    if (bitmapGetBit(bitmap, COMPARE_ORIENTATION_BIT)) {
        const FaceDirection orientation_a = pa->key.block->orientation;
        const FaceDirection orientation_b = pb->key.block->orientation;
        const int orientation = cmp(orientation_a, orientation_b);
        if (orientation != 0) {
            return orientation;
        }
    }
    const u16 light_level = cmp(pa->key.light_level, pb->key.light_level);
    if (light_level != 0) {
        return light_level;
    }
    // Final decider is the axis we are meshing across
    const FaceDirection axis_a = pa->key.axis;
    const FaceDirection axis_b = pb->key.axis;
    return cmp(axis_a, axis_b);
};

u64 plane_meshing_data_hash(const void* item, u64 seed0, u64 seed1) {
    const PlaneMeshingData* data = item;
    return hashmap_xxhash3(&data->key, sizeof(PlaneMeshingDataKey), seed0, seed1);
}
