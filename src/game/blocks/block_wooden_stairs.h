#pragma once

#ifndef _PSXMC__GAME_BLOCKS__BLOCK_WOODEN_STAIRS_H_
#define _PSXMC__GAME_BLOCKS__BLOCK_WOODEN_STAIRS_H_

#include <interface99.h>

#include "block.h"
DEFN_BLOCK_STATEFUL(WoodenStairsBlock, WOODEN_STAIRS);

DEFN_BLOCK_CONSTRUCTOR(woodenStairs);

#define woodenStairsBlockCreateAttributes() declareBlockAttributes( \
    .type = BLOCK_TYPE_STAIR, \
    .tool_type = TOOL_TYPE_AXE, \
    .tool_material = ITEM_MATERIAL_WOOD, \
    .can_harvest = toolTypeBitset(0,0,1,0,0,0), \
    .propagates_sunlight = true, \
    .propagates_blocklight = true, \
    .face_attributes = WOODEN_STAIRS_FACE_ATTRIBUTES, \
    .name = "wooden_stairs", \
)

#define woodenStairsBlockFaceAttributes() P99_PROTECT({\
    defaultFaceAttributes(4) \
})

void woodenStairsBlockInit(VSelf);
void WoodenStairsBlock_init(VSelf);

ALLOC_CALL(itemDestroy, 1) IItem* woodenStairsBlockDestroy(VSelf, bool drop_item, const VECTOR block_world_pos);
ALLOC_CALL(itemDestroy, 1) IItem* WoodenStairsBlock_destroy(VSelf, bool drop_item, const VECTOR block_world_pos);

ALLOC_CALL(itemDestroy, 1) IItem* woodenStairsBlockProvideItem(VSelf);
ALLOC_CALL(itemDestroy, 1) IItem* WoodenStairsBlock_provideItem(VSelf);

impl(IBlock, WoodenStairsBlock);

#endif // _PSXMC__GAME_BLOCKS__BLOCK_WOODEN_STAIRS_H_
