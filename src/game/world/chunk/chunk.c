#include "chunk.h"

#include <inline_c.h>
#include <stdbool.h>
#include <string.h>
#include "../../../core/std/stdlib.h"
#include <psxapi.h>
#include <assert.h>

#include "../../../logging/logging.h"
#include "../../../math/math_utils.h"
#include "../../../math/vector.h"
#include "../../../render/duration_tree.h"
#include "../../../structure/cvector.h"
#include "../../../structure/cvector_utils.h"
#include "../../../structure/primitive/direction.h"
#include "../../../util/bits.h"
#include "../../../util/interface99_extensions.h"
#include "../../../util/memory.h"
#include "../../blocks/blocks.h"
#include "../../gui/inventory.h"
#include "../../items/items.h"
#include "../generation/noise.h"
#include "../position.h"
#include "chunk_defines.h"
#include "chunk_mesh.h"
#include "chunk_structure.h"
#include "heightmap.h"
#include "meshing/binary_greedy_mesher.h"

// Forward declaration
FWD_DECL IBlock* worldGetBlock(const World* world, const VECTOR* position);
IBlock* worldGetChunkBlock(const World* world, const ChunkBlockPosition* position);
FWD_DECL Chunk* worldGetChunk(const World* world, const VECTOR* position);
FWD_DECL Chunk* worldGetChunkFromChunkBlock(const World* world, const ChunkBlockPosition* position);
FWD_DECL LightLevel worldGetLightType(const World* world,
                                      const VECTOR* position,
                                      const LightType light_type);
FWD_DECL void worldSetLightValue(const World* world,
                                 const VECTOR* position,
                                 LightLevel light_value,
                                 const LightType light_type);
FWD_DECL void worldSetLightValueChunkBlock(const World* world,
                                           const ChunkBlockPosition* position,
                                           u8 light_value,
                                           const LightType light_type);
FWD_DECL LightLevel worldGetLightTypeChunkBlock(const World* world,
                                                const ChunkBlockPosition* position,
                                                const LightType light_type);
FWD_DECL void worldRemoveLightType(const World* world,
                                   const VECTOR* position,
                                   const LightType light_type);
FWD_DECL void worldRemoveLightTypeChunkBlock(const World* world,
                                             const ChunkBlockPosition* position,
                                             const LightType light_type);
FWD_DECL LightLevel worldGetInternalLightLevel(const World* world);
FWD_DECL ChunkHeightmap* worldGetChunkHeightmap(World* world, const VECTOR* position);

void chunkDestroyDroppedItem(void* elem) {
    IItem** iitem = (IItem**) elem;
    if (iitem == NULL || *iitem == NULL) {
        return;
    }
    VCALL(**iitem, destroy);
    itemDestroy(*iitem);
}

INLINE Chunk* chunkNew() {
    Chunk* chunk = malloc(sizeof(Chunk));
    assert(chunk != NULL);
    zeroed(chunk);
    return chunk;
}

void chunkInit(Chunk* chunk) {
    chunk->is_top = true;
    chunk->lightmap_updated = false;
    chunk->mesh_updated = false;
    chunk->solid_block_count = 0;
    chunk->dropped_items = NULL;
    cvector_init(chunk->dropped_items, 0, chunkDestroyDroppedItem);
    chunk->block_updates.a = hashmap_new(
        sizeof(BlockUpdate),
        1,
        0,
        0,
        blockUpdateHash,
        blockUpdateCompare,
        NULL,
        NULL
    );
    chunk->block_updates.b = hashmap_new(
        sizeof(BlockUpdate),
        1,
        0,
        0,
        blockUpdateHash,
        blockUpdateCompare,
        NULL,
        NULL
    );
    memset(
        chunk->lightmap,
        0,
        sizeof(*chunk->lightmap) * CHUNK_DATA_SIZE
    );
    chunkMeshInit(&chunk->mesh);
    chunkClearMesh(chunk);
}

void chunkDestroy(const Chunk* chunk) {
    chunkMeshDestroy(&chunk->mesh);
    cvector_free(chunk->dropped_items);
    hashmap_free(chunkGetCurrentBlockUpdatesMap(chunk));
    hashmap_free(chunkGetNextBlockUpdatesMap(chunk));
}

void chunkGenerate3DHeightMap(Chunk* chunk, const VECTOR* position) {
    for (i32 x = 0; x < CHUNK_SIZE; x++) {
        for (i32 y = 0; y < CHUNK_SIZE; y++) {
            for (i32 z = 0; z < CHUNK_SIZE; z++) {
                const int height = noise3d(
                    x + position->vx,
                    y + position->vy,
                    z + position->vz
                );
                chunk->blocks[chunkBlockIndex(x, y, z)] = height >= 0
                    ? airBlockCreate(NULL,0 )
                    : stoneBlockCreate(NULL, 0);
            }
        }
    }
}

void chunkClearMesh(Chunk* chunk) {
    chunkMeshClear(&chunk->mesh);
}

INLINE static void chunkGenerateMeshWithBreakingState(Chunk* chunk, const BreakingState* breaking_state) {
    binaryGreedyMesherBuildMesh(chunk, breaking_state);
}

void chunkGenerateMesh(Chunk* chunk) {
    chunkGenerateMeshWithBreakingState(chunk, NULL);
}

#define getSunlight(gen_ctx, x, z) (gen_ctx)->sunlight_heightmap[((x) * CHUNK_SIZE) + (z)]

void chunkGenerateLightmap(Chunk* chunk, ChunkGenerationContext* gen_ctx) {
    bool is_top = true;
    for (i32 x = 0; x < CHUNK_SIZE; x++) {
        for (i32 z = 0; z < CHUNK_SIZE; z++) {
            for (i32 y = CHUNK_SIZE - 1; y >= 0; y--) {
                const VECTOR position = vec3_i32(x, y, z);
                const IBlock* iblock = chunkGetBlockVec(chunk, &position);
                assert(iblock != NULL);
                const Block* block = VCAST_PTR(Block*, iblock);
                if (blockCanPropagateSunlight(block->id)
                    && !blockIsFaceOpaque(block, FACE_DIR_UP)) {
                    // Note we don't queue updates here, instead just set
                    // the lightmap value directly since we determine the
                    // horizontal propagation based on a sunlight columns
                    // that are next to no sunlight columns later.
                    lightMapSetValue(
                        chunk->lightmap,
                        position,
                        15,
                        LIGHT_TYPE_SKY
                    );
                    getSunlight(gen_ctx, x, z)--;
                } else {
                    // NOTE: We are at the top so long as there is at least
                    // one air block at the top of the chunk (for now). In
                    // future this will be based on whether the chunk Y range
                    // is within the heightmap for this column of chunks.
                    is_top &= y == CHUNK_SIZE - 1;
                    break;
                }
            }
        }
    }
    // NOTE: This will change, being moved into the chunk generator instead
    chunk->is_top = is_top;
}

void chunkPropagateLightmap(Chunk* chunk, ChunkGenerationContext* gen_ctx) {
    if (!chunk->is_top) {
        return;
    }
    for (i32 x = 0; x < CHUNK_SIZE; x++) {
        for (i32 z = 0; z < CHUNK_SIZE; z++) {
            // We only want to determine if the sunlight
            // columns have visible neighbours that are
            // not in sunlight, so we skip any blocks that
            // are not in the sunlight columns.
            const i32 sunlight_col_end = getSunlight(gen_ctx, x, z);
            for (i32 y = CHUNK_SIZE - 1; y >= sunlight_col_end; y--) {
                const VECTOR position = vec3_i32(x, y, z);
                // Left, right, back, front
                const IBlock* current_iblock = chunkGetBlockVec(chunk, &position);
                if (current_iblock == NULL) {
                    continue;
                }
                const Block* current_block = VCAST_PTR(Block*, current_iblock);
                for (FaceDirection face_dir = FACE_DIR_LEFT; face_dir <= FACE_DIR_FRONT; face_dir++) {
                    if (blockIsFaceOpaque(current_block, face_dir)) {
                        continue;
                    }
                    const VECTOR face_position = vec3_add(
                        vec3_i32(x, y, z),
                        FACE_DIRECTION_NORMALS_WORLD[face_dir]
                    );
                    ChunkBlockPosition cb_pos = (ChunkBlockPosition) {
                        .chunk = chunk->position,
                        .block = face_position
                    };
                    const VECTOR query_pos = chunkBlockToWorldPosition(
                        &cb_pos,
                        CHUNK_SIZE
                    );
                    cb_pos = worldToChunkBlockPosition(&query_pos, CHUNK_SIZE);
                    const Chunk* query_chunk = worldGetChunkFromChunkBlock(
                        chunk->world,
                        &cb_pos
                    );
                    if (query_chunk == NULL || getSunlight(gen_ctx, cb_pos.block.vx, cb_pos.block.vz) <= y) {
                        // Highest sunlight-propagating block in facing direction is lower
                        // than this block, so it's just sunlight. We don't need to propagate
                        // sunlight there since we already did that.
                        continue;
                    }
                    // Block in the facing direction is below the sunlight column, so
                    // can potentially propagate skylight. We check that to determine
                    // whether propagation is necessary.
                    const IBlock* iblock = chunkGetBlockVec(query_chunk, &cb_pos.block);
                    assert(iblock != NULL);
                    const Block* block = VCAST_PTR(Block*, iblock);
                    if (blockCanPropagateSunlight(block->id)
                        && !blockIsFaceOpaque(block, faceDirectionOpposing(face_dir))) {
                        // Light can propagate in this direction, so we have at
                        // least one valid direction. Add this block to the queue
                        // and skip the rest of the direction checks here.
                        chunkSetLightValue(
                            chunk,
                            &position,
                            LIGHT_LEVEL_MAX,
                            LIGHT_TYPE_SKY
                        );
                        break;
                    }
                } 
            }
        }
    }
}

#undef getSunlight

static void chunkRenderDroppedItems(const Chunk* chunk, RenderContext* ctx, Transforms* transforms) {
    DroppedIItem* dropped;
    cvector_for_each_in(dropped, chunk->dropped_items) {
        VCALL_SUPER(*dropped->iitem, Renderable, renderWorld, chunk, ctx, transforms);
    }
}

#if isDebugFlagEnabled(OVERLAY_DURATION_TREE)
#define RENDER_DURATION_NAME_MAX_LEN 30
static char chunk_render_duration_names[AXIS_CHUNKS][AXIS_CHUNKS][WORLD_CHUNKS_HEIGHT][RENDER_DURATION_NAME_MAX_LEN] = {0};
static DurationComponentIndex chunk_render_duration[AXIS_CHUNKS][AXIS_CHUNKS][WORLD_CHUNKS_HEIGHT] = {0};
#endif

#define shiftChunkPos(chunk, axis) positiveModulo((chunk->position.axis + (AXIS_CHUNKS >> 1) - 1), AXIS_CHUNKS)

void chunkRender(Chunk* chunk,
                 bool subdivide,
                 bool should_render,
                 RenderContext* ctx,
                 Transforms* transforms) {
#if isDebugFlagEnabled(OVERLAY_DURATION_TREE)
    DurationComponentIndex* duration = &chunk_render_duration[shiftChunkPos(chunk, vx)]
                                                             [shiftChunkPos(chunk, vz)]
                                                             [chunk->position.vy % WORLD_CHUNKS_HEIGHT];
    char* name = chunk_render_duration_names[shiftChunkPos(chunk, vx)]
                                            [shiftChunkPos(chunk, vz)]
                                            [chunk->position.vy % WORLD_CHUNKS_HEIGHT];
    if (!duration->init) {
        *duration = durationTreeAddComponent(name);
    }
    snprintf(
        name,
        RENDER_DURATION_NAME_MAX_LEN,
        VEC_PATTERN "\0",
        shiftChunkPos(chunk, vx),
        shiftChunkPos(chunk, vz),
        chunk->position.vy % WORLD_CHUNKS_HEIGHT
    );
    durationComponentStart(duration);
#endif
#undef shiftChunkPos
    const AABB aabb = (AABB) {
        .min = vec3_const_mul(chunk->position, CHUNK_BLOCK_SIZE),
        .max = vec3_const_mul(vec3_const_add(chunk->position, 1), CHUNK_BLOCK_SIZE)
    };
    renderCtxBindMatrix(
        ctx,
        transforms,
        &VEC3_I16_ZERO,
        &chunk->position
    );
    // Sort + render mesh
    chunkMeshRender(
        &chunk->mesh,
        worldGetInternalLightLevel(chunk->world),
        &aabb,
        subdivide,
        should_render,
        ctx,
        transforms
    );
    renderCtxUnbindMatrix();
    chunkRenderDroppedItems(chunk, ctx, transforms);
    durationComponentEnd();
}

IBlock* chunkGetBlock(const Chunk* chunk, const i32 x, const i32 y, const i32 z) {
    assert(chunkBlockIndexInBounds(x, y, z));
    return chunk->blocks[chunkBlockIndex(x, y, z)];
}

IBlock* chunkGetBlockVec(const Chunk* chunk, const VECTOR* position) {
    assert(chunkBlockIndexInBounds(position->vx, position->vy, position->vz));
    return chunk->blocks[chunkBlockIndex(
        position->vx,
        position->vy,
        position->vz
    )];
}

#define HALF_BLOCK_SIZE (BLOCK_SIZE >> 1)

#define randMax(_max) (positiveModulo(rand(), ((_max) << 1)) - (_max)) 
#define randBounded(bound) ((rand() % 2 ? 1 : -1) * (positiveModulo(rand(), (bound)) + ONE))

static void applyItemWorldState(const Chunk* chunk,
                                Item* item,
                                const VECTOR* block_position) {
    // Construct vertices relative to chunk mesh bottom left origin
    const i32 chunk_origin_x = chunk->position.vx * CHUNK_SIZE;
    const i32 chunk_origin_y = chunk->position.vy * CHUNK_SIZE;
    const i32 chunk_origin_z = chunk->position.vz * CHUNK_SIZE;
    // Mark the item as in world and create physics object +
    // entity structures
    itemSetWorldState(item, true);
    const VECTOR item_position = vec3_const_lshift(
        vec3_i32(
            (chunk_origin_x + block_position->vx) * BLOCK_SIZE + HALF_BLOCK_SIZE,
            (chunk_origin_y + block_position->vy) * BLOCK_SIZE + HALF_BLOCK_SIZE,
            (chunk_origin_z + block_position->vz) * BLOCK_SIZE + HALF_BLOCK_SIZE
        ),
        FIXED_POINT_SHIFT
    );
    iPhysicsObjectSetPosition(
        &item->world_entity->physics_object,
        &item_position
    );
    item->world_entity->physics_object.rotation.yaw = rand() % 32768;
    item->world_entity->physics_object.rotation.pitch  = rand() % 32768;
    item->world_entity->physics_object.move.forward = randBounded(FIXED_1_2);
    item->world_entity->physics_object.move.strafe = randBounded(FIXED_1_2);
}

static LightLevel inferSunlightValueFromNeighbours(const Chunk* chunk,
                                                   const VECTOR* position,
                                                   const Block* new_block) {
    ChunkBlockPosition cb_pos = (ChunkBlockPosition) {
        .chunk = chunk->position,
        .block = vec3_i32(0)
    };
    LightLevel current_max = 0;
    #pragma GCC unroll 6
    for (FaceDirection face_dir = FACE_DIR_DOWN; face_dir <= FACE_DIR_FRONT; face_dir++) {
        if (blockIsFaceOpaque(new_block, face_dir)) {
            continue;
        }
        cb_pos.block = vec3_add(
            *position,
            FACE_DIRECTION_NORMALS_WORLD[face_dir]
        );
        const VECTOR world_pos = chunkBlockToWorldPosition(&cb_pos, CHUNK_SIZE);
        const IBlock* iblock = chunkGetBlockVec(chunk, &cb_pos.block);
        if (iblock == NULL) continue;
        const Block* block = VCAST_PTR(Block*, iblock);
        if (!blockCanPropagateSunlight(block->id)
            || blockIsFaceOpaque(block, faceDirectionOpposing(face_dir))) {
            continue;
        }
        const LightLevel neighbour_light_level = worldGetLightType(
            chunk->world,
            &world_pos,
            LIGHT_TYPE_SKY
        );
        if (face_dir == FACE_DIR_UP && neighbour_light_level == LIGHT_LEVEL_MAX) {
            return LIGHT_LEVEL_MAX;
        }
        current_max = max(current_max, neighbour_light_level);
    }
    return max(0, current_max - 1);
}

static u32 findClosestBlockBelow(Chunk* chunk,
                                 const u32 x,
                                 u32 y,
                                 const u32 z) {
    VECTOR chunk_position = chunk->position;
    while (true) {
        if (y == 0) {
            if (chunk_position.vy == 0) {
                return 0;
            }
            chunk_position.vy--;
            chunk = worldGetChunk(chunk->world, &chunk_position);
            y = CHUNK_SIZE;
        }
        y--;
        const IBlock* iblock = chunk->blocks[chunkBlockIndex(x, y, z)];
        const Block* block = VCAST_PTR(Block*, iblock);
        if (block->id != BLOCKID_AIR) {
            return chunk_position.vy + y;
        }
    }
}

/**
 * @brief Modifies a voxel/block at a given position.
 *
 * @return 2 if out of bounds,
 *         1 if existing block destroyed,
 *         0 if no existing block destroyed
 */
static int modifyVoxel0(Chunk* chunk,
                        const VECTOR* position,
                        const IBlock* new_iblock,
                        const bool drop_item,
                        IItem** item_result) {
    const Block* new_block = VCAST_PTR(Block*, new_iblock);
    const i32 x = position->vx;
    const i32 y = position->vy;
    const i32 z = position->vz;
    if (chunkBlockIndexOOB(x, y, z)) {
        return 2;
    }
    const IBlock* old_iblock = chunk->blocks[chunkBlockIndex(x, y, z)];
    const Block* old_block = VCAST_PTR(Block*, old_iblock);
    const bool old_is_air = old_block->id == BLOCKID_AIR;
    if (old_block->light_level > 0 && new_block->light_level == 0) {
        chunkRemoveLightValue(
            chunk,
            position,
            LIGHT_TYPE_BLOCK
        );
    } else {
        chunkSetLightValue(
            chunk,
            position,
            new_block->light_level,
            LIGHT_TYPE_BLOCK
        );
    }
    
    if (blockCanPropagateSunlight(new_block->id)) {
        if (blockTypeHasPartialLightPropagation(blockGetType(new_block->id))) {
            chunkRemoveLightValue(
                chunk,
                position,
                LIGHT_TYPE_SKY
            );
        }
        const LightLevel new_light_level = inferSunlightValueFromNeighbours(
            chunk,
            position,
            new_block
        );
        chunkSetLightValue(
            chunk,
            position,
            new_light_level,
            LIGHT_TYPE_SKY
        );
    } else {
        chunkRemoveLightValue(
            chunk,
            position,
            LIGHT_TYPE_SKY
        );
    }
    BlockUpdate block_update = (BlockUpdate) {0};
    block_update.position.chunk = chunk->position;
    block_update.position.block = *position;
    HashMap* current_updates = chunkGetCurrentBlockUpdatesMap(chunk);
    const BlockUpdate* existing_updates = hashmap_get(
        current_updates,
        &block_update
    );
    if (existing_updates != NULL) {
        block_update = *existing_updates;
    }
    if (blockHasCustomUpdateFunction(new_iblock)) {
        bitmapSetBit(
            block_update.type_bitmap,
            BLOCK_UPDATE_TYPE_STATE
        );
    } else {
        bitmapUnsetBit(
            block_update.type_bitmap,
            BLOCK_UPDATE_TYPE_STATE
        );
    }
    hashmap_set(current_updates, &block_update);
    if (hashmap_oom(current_updates)) {
        errorAbort("[CHUNK] Failed to enqueue block update, hashmap OOM\n");
    }
    const VECTOR block_world_pos = chunkBlockToWorldPosition(
        &block_update.position,
        CHUNK_SIZE
    );
    IItem* iitem = VCALL(
        *old_iblock,
        destroy,
        drop_item,
        block_world_pos
    );
    if (iitem != NULL && iitem->self != NULL) {
        cvector_push_back(
            chunk->dropped_items,
            ((DroppedIItem) {
                .iitem = iitem,
                .lifetime = time_ms + ITEM_DROPPED_LIFETIME_MS
            })
        );
        Item* item = VCAST_PTR(Item*, iitem);
        applyItemWorldState(chunk, item, position);
        if (item_result != NULL) {
            *item_result = iitem;
        }
    } else if (item_result != NULL) {
        *item_result = NULL;
    }
    ChunkHeightmap* heightmap = worldGetChunkHeightmap(chunk->world, &chunk->position);
    const u32 index = chunkHeightmapIndex(x, z);
    const u32 top = (*heightmap)[index];
    const u32 world_y = chunk->position.vy + y;
    const bool new_is_air = new_block->id == BLOCKID_AIR;
    if (top == world_y && new_is_air) {
        // NOTE: Depending on how many chunks are loaded vertically,
        //       this could be quite expensive, meaning it might be
        //       better to have a queue for heightmap updates that
        //       we only do a certain amount of each tick in the same
        //       manner as lighting to armortise the performance
        //       impact.
        (*heightmap)[index] = findClosestBlockBelow(chunk, x, y, z);
    } else if (top < world_y && !new_is_air) {
        (*heightmap)[index] = world_y;
    }
    if (new_is_air && !old_is_air) {
        chunk->solid_block_count--;
    } else if (!new_is_air && old_is_air) {
        chunk->solid_block_count++;
    }
    return !old_is_air;
}

bool chunkModifyVoxel(Chunk* chunk,
                      const VECTOR* position,
                      IBlock* iblock,
                      const bool drop_item,
                      IItem** item_result) {
    const int result = modifyVoxel0(
        chunk,
        position,
        iblock,
        drop_item,
        item_result
    );
    if (result == 2) {
        return false;
    }
    chunk->blocks[chunkBlockIndex(
        position->vx,
        position->vy,
        position->vz
    )] = iblock;
    chunk->mesh_updated = true;
    return true;
}

IBlock* chunkModifyVoxelConstructed(Chunk* chunk,
                                    const VECTOR* position,
                                    const BlockConstructor block_constructor,
                                    IItem* from_item,
                                    const bool drop_item,
                                    IItem** item_result) {
    // Using metadata ID of 0 with a valid template item (i.e from_item)
    // implies construction using the full item context and subsequently
    // the metadata id of the item as well
    IBlock* iblock = block_constructor(from_item, 0);
    const int result = modifyVoxel0(
        chunk,
        position,
        iblock,
        drop_item,
        item_result
    );
    if (result == 2) {
        const ChunkBlockPosition cb_pos = (ChunkBlockPosition) {
            .chunk = chunk->position,
            .block = *position
        };
        const VECTOR world_pos = chunkBlockToWorldPosition(
            &cb_pos,
            CHUNK_SIZE
        );
        VCALL(
            *iblock,
            destroy,
            true,
            world_pos
        );
        return NULL;
    }
    IBlock* return_block = chunk->blocks[chunkBlockIndex(
        position->vx,
        position->vy,
        position->vz
    )] = iblock;
    chunk->mesh_updated = true;
    return return_block;
}

bool itemPickupValidator(const Item* item, void* ctx) {
    Inventory* inventory = (Inventory*) ctx;
    // 1. Does the item already exist in the inventory?
    //   a. [1:TRUE] Does the existing have space?
    //     i. [a:TRUE] Return true
    //     ii. [a:FALSE] Go to 2
    //   b. [1:FALSE] Go to 2
    // 2. Is there space in the inventory
    //   a. [2:TRUE] Return true
    //   b. [2:FALSE] Return false
    u8 from_slot = slotGroupIndexOffset(INVENTORY_MAIN);
    u8 next_free = INVENTORY_NO_FREE_SLOT;
    while (true) {
        const Slot* slot = inventorySearchItem(
            inventory,
            item->id,
            item->metadata_id,
            from_slot,
            &next_free
        );
        if (slot == NULL) {
            if (next_free == INVENTORY_NO_FREE_SLOT) {
                return false;
            }
            slot = &inventory->slots[next_free];
            if (inventorySlotGetItem(slot) == NULL) {
                break;
            }
        }
        const Item* slot_item = VCAST(Item*, *inventorySlotGetItem(slot));
        const int stack_left = itemGetMaxStackSize(slot_item->id) - slot_item->stack_size;
        if (stack_left != 0) {
            break;
        }
        from_slot = slot->index + 1;
        next_free = INVENTORY_NO_FREE_SLOT;
    }
    return true;
}

void updateItemChunkOwnership(const Chunk* chunk,
                              DroppedIItem* dropped,
                              const u32 index) {
    // NOTE: This could be callback invoked from the PhysicsObject
    //       when there is movement as opposed to an explicit check
    //       here every time we update an item. The tradeoff there
    //       is that we need to maintain context in memory for every
    //       item that exists to pass to a callback registered when
    //       creating the item. That adds unnecessary memory overhead
    //       and extra complexity (headers + linkage wise) to the
    //       item definition that just isn't worth it. So this exists
    //       to do the update check every time, checking the velocity
    //       to determine if the item has moved on each update cycle
    //       (as a precondition for checking the chunk ownership) which
    //       is substantially cheaper.
    const Item* item = VCAST_PTR(Item*, dropped->iitem);
    if (!vec3_equal(item->world_entity->physics_object.velocity, VEC3_I32_ZERO)) {
        // No velocity implies no movement, so we can't have changed
        // chunks since we last checked
        return;
    }
    const VECTOR item_world_pos = vec3_const_div(
        item->world_entity->physics_object.position,
        ONE_BLOCK
    );
    const ChunkBlockPosition cb_pos = worldToChunkBlockPosition(
        &item_world_pos,
        CHUNK_SIZE
    );
    if (vec3_equal(chunk->position, cb_pos.chunk)) {
        // Still in same chunk, don't do anything
        return;
    }
    // Has moved to different chunk
    cvector_erase(chunk->dropped_items, index);
    Chunk* new_chunk = worldGetChunkFromChunkBlock(chunk->world, &cb_pos);
    cvector_push_back(new_chunk->dropped_items, *dropped);
}

void chunkUpdate(Chunk* chunk, const Player* player, BreakingState* breaking_state) {
    Inventory* inventory = VCAST(Inventory*, player->inventory);
    // We are using chunk relative coords in absolute units and not in
    // fixed point format since item positons only need to be relatively
    // accurate not exact so we can save on the extra caclulation overhead
    // of needing to use division for worldspace accuracy.
    // @see itemPickupValidator
    const VECTOR pos = vec3_i32(
        player->entity.physics_object.position.vx >> FIXED_POINT_SHIFT,
        -player->entity.physics_object.position.vy >> FIXED_POINT_SHIFT,
        player->entity.physics_object.position.vz >> FIXED_POINT_SHIFT
    );
    // NOTE: I've made the cvector size and capacity fields
    //       volatile so that any usage in a loop that mutates
    //       the cvector will not run into issues with compiler
    //       optimisations around reads in loop conditions.
    for (u32 i = 0; i < cvector_size(chunk->dropped_items);) {
        DroppedIItem* dropped = &chunk->dropped_items[i];
        if (dropped->iitem == NULL) {
            i++;
            continue;
        } else if (time_ms >= dropped->lifetime) {
            VCALL(*dropped->iitem, destroy);
            itemDestroy(dropped->iitem);
            cvector_erase(chunk->dropped_items, i);
            continue;
        }
        Item* item = VCAST(Item*, *dropped->iitem);
        if (itemUpdate(
            item,
            chunk->world,
            &pos,
            inventory,
            itemPickupValidator
        )) {
            const InventoryStoreResult result = inventoryStoreItem(inventory, dropped->iitem);
            switch (result) {
                case INVENTORY_STORE_RESULT_ADDED_SOME:
                    // Do nothing, already updated iitem that was picked up as dropped.
                    FALLTHROUGH;
                case INVENTORY_STORE_RESULT_NO_SPACE:
                    // Do nothing since we can't pick it up (don't think this will ever
                    // actually occur since we already check in itemPickupValidator for
                    // this case when determining which to items to consider.
                    break;
                case INVENTORY_STORE_RESULT_ADDED_ALL:
                    // Nuke it, added all so this item instance is not needed any more.
                    // Break is not used here since we still need to erase this array
                    // entry.
                    VCALL(*dropped->iitem, destroy);
                    itemDestroy(dropped->iitem);
                    FALLTHROUGH;
                case INVENTORY_STORE_RESULT_ADDED_NEW_SLOT:
                    // We reuse this item instance as the inventory instance now so don't
                    // free it, just remove the array entry (no element destructor set
                    // on the cvector instance)
                    cvector_erase(chunk->dropped_items, i);
                    continue;
                    break;
            }
        }
        updateItemChunkOwnership(chunk, dropped, i);
        i++;
    }
    chunkProcessBlockUpdates(chunk, CHUNK_UPDATES_PER_TICK);
    if (breaking_state != NULL) {
        if (breaking_state->chunk_remesh_trigger) {
            // (In meshing) if the block matches the breaking state ensure it has unique mesh primitives
            // with correct tpage and texture window into the render target
            chunkGenerateMeshWithBreakingState(chunk, breaking_state);
            breaking_state->chunk_remesh_trigger = false;
            chunk->mesh_updated = true;
        }
        if (breaking_state->reset_trigger) {
            breakingStateReset(*breaking_state);
            breaking_state = NULL;
            chunk->mesh_updated = true;
        }
    }
    if (chunk->mesh_updated || chunk->lightmap_updated) {
        chunkClearMesh(chunk);
        chunkGenerateMeshWithBreakingState(chunk, breaking_state);
        chunk->mesh_updated = false;
        chunk->lightmap_updated = false;
    }
}

LightLevel chunkGetLightValue(const Chunk* chunk,
                              const VECTOR* position) {
    assert(chunkBlockIndexInBounds(position->vx, position->vy, position->vz));
    return lightMapGetValue(chunk->lightmap, *position);
}

LightLevel chunkGetLightType(const Chunk* chunk,
                             const VECTOR* position,
                             const LightType light_type) {
    assert(chunkBlockIndexInBounds(position->vx, position->vy, position->vz));
    return lightMapGetType(chunk->lightmap, *position, light_type);
}

void chunkSetLightValue(Chunk* chunk,
                        const VECTOR* position,
                        const LightLevel light_value,
                        const LightType light_type) {
    assert(chunkBlockIndexInBounds(position->vx, position->vy, position->vz));
    lightMapSetValue(
        chunk->lightmap,
        *position,
        light_value,
        light_type
    );
    BlockUpdate block_update = (BlockUpdate) {
        .position = (ChunkBlockPosition) {
            .block = *position,
            .chunk = chunk->position
        },
        .type_bitmap = 0,
        ._pad = 0,
        .old_block_light_value = 0,
        .old_skylight_value = 0
    };
    HashMap* current_updates = chunkGetCurrentBlockUpdatesMap(chunk);
    const BlockUpdate* current_block_update = hashmap_get(current_updates, &block_update);
    if (current_block_update != NULL) {
        block_update.type_bitmap = current_block_update->type_bitmap;
        block_update.old_block_light_value = current_block_update->old_block_light_value;
        block_update.old_skylight_value = current_block_update->old_skylight_value;
    }
    // Switch explicitly here instead of just using a ternary to get the
    // queue pointer since we may increase the size of the queue which
    // will mean the pointer is updated and thus we need to set the
    // value on the struct, also because additional light types (not likely)
    // should have compile-time failures for places they should be used.
    switch (light_type) {
        // NOTE: We don't set the old_*_light_value since it only
        //       applies during light removal, not adding.
        case LIGHT_TYPE_BLOCK:
            bitmapSetBit(block_update.type_bitmap, BLOCK_UPDATE_TYPE_ADD_BLOCKLIGHT);
            break;
        case LIGHT_TYPE_SKY:
            bitmapSetBit(block_update.type_bitmap, BLOCK_UPDATE_TYPE_ADD_SKYLIGHT);
            break;
    }
    hashmap_set(current_updates, &block_update);
    if (hashmap_oom(current_updates)) {
        errorAbort("[CHUNK] Failed to enqueue light update, hashmap OOM\n");
    }
}

void chunkRemoveLightValue(Chunk* chunk,
                           const VECTOR* position,
                           const LightType light_type) {
    assert(chunkBlockIndexInBounds(position->vx, position->vy, position->vz));
    const LightLevel light_value = lightMapGetType(
        chunk->lightmap,
        *position,
        light_type
    );
    BlockUpdate block_update = (BlockUpdate) {
        .position = (ChunkBlockPosition) {
            .block = *position,
            .chunk = chunk->position
        },
        .type_bitmap = 0,
        ._pad = 0,
        .old_block_light_value = 0,
        .old_skylight_value = 0
    };
    HashMap* current_updates = chunkGetCurrentBlockUpdatesMap(chunk);
    const BlockUpdate* current_block_update = hashmap_get(current_updates, &block_update);
    if (current_block_update != NULL) {
        block_update.type_bitmap = current_block_update->type_bitmap;
        block_update.old_block_light_value = current_block_update->old_block_light_value;
        block_update.old_skylight_value = current_block_update->old_skylight_value;
    }
    switch (light_type) {
        case LIGHT_TYPE_BLOCK:
            bitmapSetBit(block_update.type_bitmap, BLOCK_UPDATE_TYPE_REMOVE_BLOCKLIGHT);
            block_update.old_block_light_value = light_value;
            break;
        case LIGHT_TYPE_SKY:
            bitmapSetBit(block_update.type_bitmap, BLOCK_UPDATE_TYPE_REMOVE_SKYLIGHT);
            block_update.old_skylight_value = light_value;
            break;
    }
    hashmap_set(current_updates, &block_update);
    if (hashmap_oom(current_updates)) {
        errorAbort("[CHUNK] Failed to enqueue light update, hashmap OOM\n");
    }
    lightMapSetValue(
        chunk->lightmap,
        *position,
        0,
        light_type
    );
}

void chunkUpdateBlockState(Chunk* chunk,
                           const BlockUpdate* update) {
    const VECTOR world_pos = chunkBlockToWorldPosition(&update->position, CHUNK_SIZE);
    const IBlock* block = worldGetBlock(chunk->world, &world_pos);
    assert(block != NULL);
    // if (block == NULL) {
    //     // Block has been removed or something.
    //     // Skip processing and don't persist state
    //     // update in chunk block_updates map.
    //     return;
    // }
    // DEBUG_LOG("Updating block\n");
    const BlockUpdateResultBitmap result = VCALL(*block, update, world_pos);
    if (bitmapGetBit(result, BLOCK_UPDATE_RESULT_REMESH_CHUNK) == 1) {
        DEBUG_LOG("Update trigger remesh\n");
        chunk->mesh_updated = true;
    }
    if (bitmapGetBit(result, BLOCK_UPDATE_RESULT_PERSIST) == 1) {
        BlockUpdate new_block_update = (BlockUpdate) {
            .position = update->position,
            .type_bitmap = 0,
            ._pad = 0,
            .old_skylight_value = 0,
            .old_block_light_value = 0
        };
        bitmapSetBit(new_block_update.type_bitmap, BLOCK_UPDATE_TYPE_STATE);
        // NOTE: This assumes that no other update processing has re-added
        //       the updated to the map. If there is another one added that
        //       does that, we should retrieve the update from the map first,
        //       updating if it exists, otherwise creating a new entry if it
        //       does not.
        HashMap* next_updates = chunkGetCurrentBlockUpdatesMap(chunk);
        hashmap_set(next_updates, &new_block_update);
        if (hashmap_oom(next_updates)) {
            errorAbort("[CHUNK] Failed to enqueue block update, hashmap OOM\n");
        }
        // DEBUG_LOG("Persisted block update\n");
    }
}

void chunkUpdateAddBlockLight(Chunk* chunk,
                              const BlockUpdate* update) {
    const VECTOR current_pos = update->position.block;
    const Chunk* current_chunk = worldGetChunkFromChunkBlock(
        chunk->world,
        &update->position
    );
    // Need to reset cursor as mandated by hashmap_iter docstring.
    // Doesn't impact this loop since removing and element doesn't
    // Change the rest of the items we need to process
    const LightLevel block_light = lightMapGetType(
        current_chunk->lightmap,
        current_pos,
        LIGHT_TYPE_BLOCK
    );
    const VECTOR world_pos = vec3_add(
        current_pos,
        vec3_const_mul(
            current_chunk->position,
            CHUNK_SIZE
        )
    );
    const IBlock* current_iblock = worldGetBlock(
        current_chunk->world,
        &world_pos
    );
    if (current_iblock == NULL) {
        return;
    }
    const Block* current_block = VCAST_PTR(Block*, current_iblock);
    for (FaceDirection face_dir = FACE_DIR_DOWN; face_dir <= FACE_DIR_FRONT; face_dir++) {
        if (block_light < LIGHT_LEVEL_MAX && blockIsFaceOpaque(current_block, face_dir)) {
            continue;
        }
        const VECTOR query_pos = vec3_add(
            world_pos,
            FACE_DIRECTION_NORMALS_WORLD[face_dir]
        );
        const IBlock* iblock = worldGetBlock(
            current_chunk->world,
            &query_pos
        );
        if (iblock == NULL) {
            continue;
        }
        const Block* block = VCAST_PTR(Block*, iblock);
        // Skip propogating light if we are facing a solid block
        // and the face in that direction is opaque
        if (!blockCanPropagateBlocklight(block->id)
            || blockIsFaceOpaque(block, faceDirectionOpposing(face_dir))) {
            continue;
        }
        const LightLevel neighbour_light_level = worldGetLightType(
            current_chunk->world,
            &query_pos,
            LIGHT_TYPE_BLOCK
        );
        if (neighbour_light_level + 2 <= block_light) {
            worldSetLightValue(
                current_chunk->world,
                &query_pos,
                block_light - 1,
                LIGHT_TYPE_BLOCK
            );
        }
    }
}

void chunkUpdateAddSkylight(Chunk* chunk, const BlockUpdate* update) {
    const VECTOR current_pos = update->position.block;
    const Chunk* current_chunk = worldGetChunkFromChunkBlock(
        chunk->world,
        &update->position
    );
    const LightLevel skylight = lightMapGetType(
        current_chunk->lightmap,
        current_pos,
        LIGHT_TYPE_SKY
    );
    const VECTOR world_pos = vec3_add(
        current_pos,
        vec3_const_mul(
            current_chunk->position,
            CHUNK_SIZE
        )
    );
    const IBlock* current_iblock = worldGetBlock(
        current_chunk->world,
        &world_pos
    );
    if (current_iblock == NULL) {
        return;
    }
    const Block* current_block = VCAST_PTR(Block*, current_iblock);
    for (FaceDirection face_dir = FACE_DIR_DOWN; face_dir <= FACE_DIR_UP; face_dir++) {
        if (blockIsFaceOpaque(current_block, face_dir)) {
            continue;
        }
        const VECTOR query_pos = vec3_add(
            world_pos,
            FACE_DIRECTION_NORMALS_WORLD[face_dir]
        );
        const IBlock* iblock = worldGetBlock(
            current_chunk->world,
            &query_pos
        );
        if (iblock == NULL) {
            continue;
        }
        const Block* block = VCAST_PTR(Block*, iblock);
        // Skip propogating light if we are facing a solid block
        // and the face in that direction is opaque
        if (!blockCanPropagateSunlight(block->id)
            || blockIsFaceOpaque(block, faceDirectionOpposing(face_dir))) {
            continue;
        }
        const LightLevel neighbour_light_level = worldGetLightType(
            current_chunk->world,
            &query_pos,
            LIGHT_TYPE_SKY
        );
        if (skylight == 15 && neighbour_light_level < 15) {
            worldSetLightValue(
                current_chunk->world,
                &query_pos,
                skylight,
                LIGHT_TYPE_SKY
            );
        } else if (skylight < 15 && neighbour_light_level + 2 <= skylight) {
            worldSetLightValue(
                current_chunk->world,
                &query_pos,
                skylight - 1,
                LIGHT_TYPE_SKY
            );
        }
    }
    for (FaceDirection face_dir = FACE_DIR_LEFT; face_dir <= FACE_DIR_FRONT; face_dir++) {
        if (blockIsFaceOpaque(current_block, face_dir)) {
            continue;
        }
        const VECTOR query_pos = vec3_add(
            world_pos,
            FACE_DIRECTION_NORMALS_WORLD[face_dir]
        );
        const IBlock* iblock = worldGetBlock(
            current_chunk->world,
            &query_pos
        );
        if (iblock == NULL) {
            continue;
        }
        const Block* block = VCAST_PTR(Block*, iblock);
        // Skip propogating light if we are facing a solid block
        // and the face in that direction is opaque
        if (!blockCanPropagateSunlight(block->id)
            || blockIsFaceOpaque(block, faceDirectionOpposing(face_dir))) {
            continue;
        }
        const LightLevel neighbour_light_level = worldGetLightType(
            current_chunk->world,
            &query_pos,
            LIGHT_TYPE_SKY
        );
        if (neighbour_light_level + 2 <= skylight) {
            worldSetLightValue(
                current_chunk->world,
                &query_pos,
                skylight - 1,
                LIGHT_TYPE_SKY
            );
        }
    }
}

void chunkUpdateRemoveBlockLight(Chunk* chunk,
                                 const BlockUpdate* update) {
    // Block light
    const VECTOR current_pos = update->position.block;
    const Chunk* current_chunk = worldGetChunkFromChunkBlock(
        chunk->world,
        &update->position
    );
    const LightLevel block_light = update->old_block_light_value;
    const VECTOR world_pos = vec3_add(
        current_pos,
        vec3_const_mul(
            current_chunk->position,
            CHUNK_SIZE
        )
    );
    const IBlock* current_iblock = worldGetBlock(
        current_chunk->world,
        &world_pos
    );
    if (current_iblock == NULL) {
        return;
    }
    const Block* current_block = VCAST_PTR(Block*, current_iblock);
    for (FaceDirection face_dir = FACE_DIR_DOWN; face_dir <= FACE_DIR_FRONT; face_dir++) {
        if (blockIsFaceOpaque(current_block, face_dir)) {
            continue;
        }
        const VECTOR query_pos = vec3_add(
            world_pos,
            FACE_DIRECTION_NORMALS_WORLD[face_dir]
        );
        const IBlock* iblock = worldGetBlock(
            current_chunk->world,
            &query_pos
        );
        if (iblock == NULL) {
            continue;
        }
        const Block* block = VCAST_PTR(Block*, iblock);
        // Skip propogating light if we are facing a solid block
        // and the face in that direction is opaque
        if (!blockCanPropagateBlocklight(block->id)
            || blockIsFaceOpaque(block, faceDirectionOpposing(face_dir))) {
            continue;
        }
        const ChunkBlockPosition block_pos = worldToChunkBlockPosition(
            &query_pos,
            CHUNK_SIZE
        );
        const LightLevel neighbour_level = worldGetLightType(
            current_chunk->world,
            &query_pos,
            LIGHT_TYPE_BLOCK
        );
        if (neighbour_level != 0 && neighbour_level < block_light) {
            worldRemoveLightTypeChunkBlock(
                current_chunk->world,
                &block_pos,
                LIGHT_TYPE_BLOCK
            );
        } else if (neighbour_level >= block_light) {
            worldSetLightValue(
                current_chunk->world,
                &query_pos,
                neighbour_level,
                LIGHT_TYPE_BLOCK
            );
        }
    }
}

void chunkUpdateRemoveSkylight(Chunk* chunk,
                               const BlockUpdate* update) {
    // Skylight
    const VECTOR current_pos = update->position.block;
    const Chunk* current_chunk = worldGetChunkFromChunkBlock(
        chunk->world,
        &update->position
    );
    const VECTOR world_pos = vec3_add(
        current_pos,
        vec3_const_mul(
            current_chunk->position,
            CHUNK_SIZE
        )
    );
    const IBlock* current_iblock = worldGetBlock(
        current_chunk->world,
        &world_pos
    );
    if (current_iblock == NULL) {
        return;
    }
    const Block* current_block = VCAST_PTR(Block*, current_iblock);
    const LightLevel old_skylight = update->old_skylight_value;
    for (FaceDirection face_dir = FACE_DIR_DOWN; face_dir <= FACE_DIR_UP; face_dir++) {
        if (face_dir == FACE_DIR_UP && old_skylight == LIGHT_LEVEL_MAX) {
            // Remove sunlight column below if the current level
            // is maxed, implying direct sunlight. Otherwise
            // perform the normal logic for removing light
            continue;
        }
        const VECTOR query_pos = vec3_add(
            world_pos,
            FACE_DIRECTION_NORMALS_WORLD[face_dir]
        );
        const IBlock* iblock = worldGetBlock(
            current_chunk->world,
            &query_pos
        );
        if (iblock == NULL) {
            continue;
        }
        const Block* block = VCAST_PTR(Block*, iblock);
        // Skip propogating light if we are facing a solid block
        // and the face in that direction is opaque
        if (!blockCanPropagateSunlight(block->id)
            || blockIsFaceOpaque(block, faceDirectionOpposing(face_dir))) {
            continue;
        }
        const LightLevel neighbour_level = worldGetLightType(
            current_chunk->world,
            &query_pos,
            LIGHT_TYPE_SKY
        );
        if ((old_skylight == LIGHT_LEVEL_MAX && neighbour_level == LIGHT_LEVEL_MAX)
            || (neighbour_level != 0 && neighbour_level < old_skylight)) {
            worldRemoveLightType(
                current_chunk->world,
                &query_pos,
                LIGHT_TYPE_SKY
            );
        } else if (old_skylight != LIGHT_LEVEL_MAX && neighbour_level >= old_skylight) {
            worldSetLightValue(
                current_chunk->world,
                &query_pos,
                neighbour_level,
                LIGHT_TYPE_SKY
            );
        }
    }
    for (FaceDirection face_dir = FACE_DIR_LEFT; face_dir <= FACE_DIR_FRONT; face_dir++) {
        if (blockIsFaceOpaque(current_block, face_dir)) {
            continue;
        }
        const VECTOR query_pos = vec3_add(
            world_pos,
            FACE_DIRECTION_NORMALS_WORLD[face_dir]
        );
        const IBlock* iblock = worldGetBlock(
            current_chunk->world,
            &query_pos
        );
        if (iblock == NULL) {
            continue;
        }
        const Block* block = VCAST_PTR(Block*, iblock);
        // Skip propogating light if we are facing a solid block
        // and the face in that direction is opaque
        if (!blockCanPropagateSunlight(block->id)
            || blockIsFaceOpaque(block, faceDirectionOpposing(face_dir))) {
            continue;
        }
        const LightLevel neighbour_level = worldGetLightType(
            current_chunk->world,
            &query_pos,
            LIGHT_TYPE_SKY
        );
        if (neighbour_level != 0 && neighbour_level < old_skylight) {
            worldRemoveLightType(
                current_chunk->world,
                &query_pos,
                LIGHT_TYPE_SKY
            );
        } else if (neighbour_level >= old_skylight) {
            worldSetLightValue(
                current_chunk->world,
                &query_pos,
                neighbour_level,
                LIGHT_TYPE_SKY
            );
        }
    }
}

void chunkProcessBlockUpdates(Chunk* chunk, const i16 update_limits) {
    bool lightmap_updated = false;
    i16 processed_updates = 0;
    size_t iter = 0;
    void* elem;
    HashMap* next_updates = chunkGetCurrentBlockUpdatesMap(chunk);
    // Swap maps at the start so that any enqueued updates from
    // the below handlers goes into the next tick
    chunkSwapCurrentNextUpdatesMap(chunk);
    while (processed_updates < update_limits 
            && hashmap_iter(next_updates, &iter, &elem)) {
        BlockUpdate update = *((BlockUpdate*) elem);
        hashmap_delete(next_updates, elem);
        BlockUpdateType block_update_type = BLOCK_UPDATE_TYPE_ADD_SKYLIGHT;
        do {
            if ((update.type_bitmap & 0b1) == 0) {
                block_update_type++;
                continue;
            }
            switch (block_update_type) {
                case BLOCK_UPDATE_TYPE_ADD_SKYLIGHT:
                    chunkUpdateAddSkylight(chunk, &update);
                    lightmap_updated = true;
                    break;
                case BLOCK_UPDATE_TYPE_REMOVE_SKYLIGHT:
                    chunkUpdateRemoveSkylight(chunk, &update);
                    lightmap_updated = true;
                    break;
                case BLOCK_UPDATE_TYPE_ADD_BLOCKLIGHT:
                    chunkUpdateAddBlockLight(chunk, &update);
                    lightmap_updated = true;
                    break;
                case BLOCK_UPDATE_TYPE_REMOVE_BLOCKLIGHT:
                    chunkUpdateRemoveBlockLight(chunk, &update);
                    lightmap_updated = true;
                    break;
                case BLOCK_UPDATE_TYPE_STATE:
                    chunkUpdateBlockState(chunk, &update);
                    break;
            }
            block_update_type++;
        } while ((update.type_bitmap >>= 1) != 0);
        // Need to reset cursor as mandated by hashmap_iter docstring.
        // Doesn't impact this loop since removing and element doesn't
        // Change the rest of the items we need to process
        iter = 0;
        processed_updates++;
    }
    chunk->lightmap_updated = lightmap_updated;
    // It's possible we didn't get all the updates in this tick. If
    // that's the case, we will handle them in future ticks.
    if (hashmap_count(next_updates) == 0) {
        // We want to reduce the allocated buffers that back the map
        // when its empty to save memory.
        hashmap_clear(next_updates, true);
    }
}

INLINE void chunkMarkForRemesh(Chunk* chunk) {
    chunk->mesh_updated = true;
}
