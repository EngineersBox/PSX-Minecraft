#pragma once

#ifndef _PSXMC__GAME_ITEMS__ITEMS_H_
#define _PSXMC__GAME_ITEMS__ITEMS_H_

#include "item.h"
#include "item_id.h"
// These includes allow for only including items.h
// and getting access to all items instantly
#include "blocks/item_block_stone.h"
#include "blocks/item_block_grass.h"
#include "blocks/item_block_dirt.h"
#include "blocks/item_block_cobblestone.h"
#include "blocks/item_block_plank.h"
#include "blocks/item_block_crafting_table.h"
#include "blocks/item_block_furnace.h"
#include "blocks/item_block_chest.h"
#include "../../debug/debug_defines.h"

#define DEBUG_ITEM_ID_CHECK 1

extern ItemConstructor item_constructors[ITEM_COUNT];
extern ItemAttributes item_attributes[ITEM_COUNT];

#define itemIdEqualsExplicit(_id0, _metadata_id0, _id1, _metadata_id1) ((_id0) == (_id1) && (_metadata_id0) == (_metadata_id1))
#define itemIdEquals(item, _id, _metadata_id) itemIdEqualsExplicit((item)->id, (item)->metadata_id, _id, _metadata_id)
#define itemEquals(i0, i1) ((i0)->joined_id == (i1)->joined_id) 
#if defined(DEBUG_ITEM_ID_CHECK) && DEBUG_ITEM_ID_CHECK == 1
#include "../../logging/logging.h"
#define itemGetAttribute(id, attr) ({ \
    __typeof__(id) _id = (id); \
    if (_id >= ITEM_COUNT) { \
        errorAbort("[ERROR] Invalid item id: %d\n", id); \
    } \
    item_attributes[_id].attr; \
})
#else
#define itemGetAttribute(id, attr) (item_attributes[(id)].attr)
#endif
#define itemGetName(id) itemGetAttribute(id, name)
#define itemGetType(id) itemGetAttribute(id, type)
#define itemGetMaxStackSize(id) itemGetAttribute(id, max_stack_size)
#define itemGetToolType(id) itemGetAttribute(id, tool_type)
#define itemGetArmourType(id) itemGetAttribute(id, armour_type)
#define itemGetMaterial(id) itemGetAttribute(id, material)
#define itemGetMaxDurability(id) itemGetAttribute(id, max_durability)
#define itemHasDurability(id) (itemGetMaxDurability(id) > 0)
#define itemGetBurnTicks(id) itemGetAttribute(id, burn_ticks)

#if isDebugEnabled()
#define itemGetConstructor(id) ({\
    const ItemConstructor __cons = item_constructors[(id)]; \
    if (__cons == NULL) { \
        errorAbort("[ERROR] Missing item constructor for id %d\n", id);\
    } \
    __cons; \
})
#else
#define itemGetConstructor(id) item_constructors[(id)]
#endif


// void itemsInitialiseBuiltin();

#endif // _PSXMC__GAME_ITEMS__ITEMS_H_
