#include "block_wooden_stairs.h"

#include "block.h"
#include "block_id.h"
#include "../items/blocks/item_block_wooden_stairs.h"
#include "../../util/interface99_extensions.h"
#include "../../util/memory.h"

DEFN_BLOCK_CONSTRUCTOR_IMPL_STATEFUL(woodenStairs) {
    if (from_item != NULL) {
        Item* item = VCAST_PTR(Item*, from_item);
        item->stack_size--;
    }
    IBlock* iblock = iblockCreate();
    WoodenStairsBlock* wooden_stairs_block = malloc(sizeof(WoodenStairsBlock));
    zeroed(wooden_stairs_block);
    DYN_PTR(iblock, WoodenStairsBlock, IBlock, wooden_stairs_block);
    VCALL(*iblock, init);
    return iblock;
}

void woodenStairsBlockInit(VSelf) ALIAS("WoodenStairsBlock_init");
void WoodenStairsBlock_init(VSelf) {
    VSELF(WoodenStairsBlock);
    self->block = declareBlock(BLOCKID_WOODEN_STAIRS);
}

IItem* woodenStairsBlockDestroy(VSelf, bool drop_item, const VECTOR block_world_pos) ALIAS("WoodenStairsBlock_destroy");
IItem* WoodenStairsBlock_destroy(VSelf, bool drop_item, UNUSED const VECTOR block_world_pos) {
    VSELF(WoodenStairsBlock);
    return drop_item ? woodenStairsBlockProvideItem(self) : NULL;
}

IItem* woodenStairsBlockProvideItem(VSelf) ALIAS("WoodenStairsBlock_provideItem");
IItem* WoodenStairsBlock_provideItem(VSelf) {
    VSELF(WoodenStairsBlock);
    IItem* item = itemConstructor(woodenStairs)(0);
    WoodenStairsItemBlock* item_block = VCAST_PTR(WoodenStairsItemBlock*, item);
    itemBlockReplicateFaceAttributes(item_block->item_block, self->block);
    item_block->item_block.item.stack_size = 1;
    item_block->item_block.item.bob_direction = 1;
    return item;
}
