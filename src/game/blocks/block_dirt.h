#pragma once

#ifndef PSXMC_BLOCK_DIRT_H
#define PSXMC_BLOCK_DIRT_H

#include <interface99.h>

#include "block.h"

DEFN_BLOCK_STATELESS(DirtBlock, DIRT);

DEFN_BLOCK_CONSTRUCTOR(dirt);

// (0.16277136 / ((0.6 * 0.91) * (0.6 * 0.91) * (0.6 * 0.91))) * ONE = 4096
// ONE * 0.5 = 2048
#define dirtBlockCreateAttributes() declareBlockAttributes( \
    .hardness = 2048, \
    .tool_type = TOOL_TYPE_SHOVEL, \
    .tool_material = ITEM_MATERIAL_WOOD, \
    .can_harvest = toolTypeBitset(1,1,1,1,1,1), \
    .face_attributes = DIRT_FACE_ATTRIBUTES, \
    .name = "dirt" \
)
#define dirtBlockFaceAttributes() P99_PROTECT({ defaultFaceAttributes(2) })

void dirtBlockInit(VSelf);
void DirtBlock_init(VSelf);

ALLOC_CALL(itemDestroy, 1) IItem* dirtBlockDestroy(VSelf, bool drop_item, const VECTOR block_world_pos);
ALLOC_CALL(itemDestroy, 1) IItem* DirtBlock_destroy(VSelf, bool drop_item, const VECTOR block_world_pos);

ALLOC_CALL(itemDestroy, 1) IItem* dirtBlockProvideItem(VSelf);
ALLOC_CALL(itemDestroy, 1) IItem* DirtBlock_provideItem(VSelf);

impl(IBlock, DirtBlock);

#endif // PSXMC_BLOCK_DIRT_H
