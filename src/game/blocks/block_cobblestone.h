#pragma once

#ifndef _PSXMC__GAME_BLOCKS__BLOCK_COBBLESTONE_H_
#define _PSXMC__GAME_BLOCKS__BLOCK_COBBLESTONE_H_

#include <interface99.h>

#include "block.h"

DEFN_BLOCK_STATELESS(CobblestoneBlock, COBBLESTONE);

DEFN_BLOCK_CONSTRUCTOR(cobblestone);

#define cobblestoneBlockCreateAttributes() declareBlockAttributes(\
    .tool_type = TOOL_TYPE_PICKAXE, \
    .tool_material = ITEM_MATERIAL_WOOD, \
    .can_harvest = toolTypeBitset(0,1,0,0,0,0), \
    .face_attributes = COBBLESTONE_FACE_ATTRIBUTES, \
    .name = "cobblestone" \
)
#define cobblestoneBlockFaceAttrbutes() P99_PROTECT({ defaultFaceAttributes(16) })

void cobblestoneBlockInit(VSelf);
void CobblestoneBlock_init(VSelf);

ALLOC_CALL(itemDestroy, 1) IItem* cobblestoneBlockDestroy(VSelf, bool drop_item, const VECTOR block_world_pos);
ALLOC_CALL(itemDestroy, 1) IItem* CobblestoneBlock_destroy(VSelf, bool drop_item, const VECTOR block_world_pos);

ALLOC_CALL(itemDestroy, 1) IItem* cobblestoneBlockProvideItem(VSelf);
ALLOC_CALL(itemDestroy, 1) IItem* CobblestoneBlock_provideItem(VSelf);

impl(IBlock, CobblestoneBlock);

#endif // _PSXMC__GAME_BLOCKS__BLOCK_COBBLESTONE_H_
