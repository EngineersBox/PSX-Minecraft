#include "item_block_wooden_stairs.h"

#include <interface99_extensions.h>
#include "../../../core/std/stdlib.h"

#include "../item_id.h"
#include "../../../logging/logging.h"
#include "../../../math/vector.h"
#include "../../../util/preprocessor.h"
#include "../../../util/memory.h"

WoodenStairsItemBlock* woodenStairsItemBlockCreate() {
    WoodenStairsItemBlock* itemblock = malloc(sizeof(WoodenStairsItemBlock));
    zeroed(itemblock);
    return itemblock;
}

DEFN_ITEM_CONSTRUCTOR(woodenStairs) {
    IItem* item = itemCreate();
    WoodenStairsItemBlock* wooden_stairs_item_block = woodenStairsItemBlockCreate();
    wooden_stairs_item_block->item_block.item.metadata_id = metadata_id;
    DYN_PTR(item, WoodenStairsItemBlock, IItem, wooden_stairs_item_block);
    VCALL(*item, init);
    return item;
}

void woodenStairsItemBlockDestroy(VSelf) ALIAS("WoodenStairsItemBlock_destroy");
void WoodenStairsItemBlock_destroy(VSelf) {
    VSELF(WoodenStairsItemBlock);
    free(self);
}

void woodenStairsItemBlockInit(VSelf) ALIAS("WoodenStairsItemBlock_init");
void WoodenStairsItemBlock_init(VSelf) {
    VSELF(WoodenStairsItemBlock);
    self->item_block = (ItemBlock) {
        .item = declareItem(ITEMID_WOODEN_STAIRS),
        .face_attributes = { defaultFaceAttributes(4) },

    };
}
