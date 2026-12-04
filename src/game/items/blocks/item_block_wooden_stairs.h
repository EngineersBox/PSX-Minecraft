#pragma once

#ifndef _PSXMC__GAME_ITEMS__ITEM_BLOCK_WOODEN_STAIRS_H_
#define _PSXMC__GAME_ITEMS__ITEM_BLOCK_WOODEN_STAIRS_H_

#include <stddef.h>
#include <interface99.h>

#include "item_block.h"

DEFN_ITEM_BLOCK(WoodenStairsItemBlock);

#define woodenStairsItemBlockAttributes() ((ItemAttributes) { \
    .max_stack_size = 64, \
    .max_durability = 0, \
    .type = ITEM_TYPE_BLOCK, \
    .tool_type = TOOL_TYPE_NONE, \
    .armour_type = ARMOUR_TYPE_NONE, \
    .material = ITEM_MATERIAL_NONE, \
    .name = "wooden_stairs" \
})

void WoodenStairsItemBlock_renderWorld(VSelf, const Chunk* chunk, RenderContext* ctx, Transforms* transforms) ASM_ALIAS("itemBlockRenderWorldV");
void WoodenStairsItemBlock_renderInventory(VSelf, RenderContext* ctx, Transforms* transforms) ASM_ALIAS("itemBlockRenderInventoryV");
void WoodenStairsItemBlock_renderHand(VSelf, RenderContext* ctx, Transforms* transforms) ASM_ALIAS("itemBlockRenderHandV");

void WoodenStairsItemBlock_applyWorldRenderAttributes(VSelf) ASM_ALIAS("itemBlockApplyWorldRenderAttributes");
void WoodenStairsItemBlock_applyInventoryRenderAttributes(VSelf) ASM_ALIAS("itemBlockApplyInventoryRenderAttributes");
void WoodenStairsItemBlock_applyHandRenderAttributes(VSelf) ASM_ALIAS("itemBlockApplyHandRenderAttributes");

impl(Renderable, WoodenStairsItemBlock);

void woodenStairsItemBlockInit(VSelf);
void WoodenStairsItemBlock_init(VSelf);

void woodenStairsItemBlockDestroy(VSelf);
void WoodenStairsItemBlock_destroy(VSelf);impl(IItem, WoodenStairsItemBlock);

ALLOC_CALL(WoodenStairsItemBlock_destroy, 1) WoodenStairsItemBlock* woodenStairsItemBlockCreate();
DEFN_ITEM_CONSTRUCTOR(woodenStairs);

#endif // _PSXMC__GAME_ITEMS__ITEM_BLOCK_WOODEN_STAIRS_H_