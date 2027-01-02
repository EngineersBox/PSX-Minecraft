#include "minecraft.h"

#include <inline_c.h>
#include <psxgpu.h>
#include <psxgte.h>
#include <psxcd.h>
#include "../core/std/stdlib.h"
/*#include <sys/ioctl.h>*/
/*#include <sys/fcntl.h>*/
/*#include <psxsio.h>*/

#include "blocks/block.h"
#include "entity/player.h"
#include "gui/inventory.h"
#include "gui/slot.h"
#include "items/blocks/item_block.h"
#include "items/item_id.h"
#include "items/items.h"
#include "menu/menu.h"
#include "overlay/debug.h"
#include "world/level/overworld_flatland.h"
#include "world/level/overworld_perlin.h"
#include "world/level/block_test.h"
#include "weather/weather.h"
// #include "../core/console.h"
#include "../debug/debug_defines.h"
#include "../logging/logging.h"
#include "../math/vector.h"
#include "../ui/axis.h"
#include "../render/duration_tree.h"
#include "../render/font.h"
#include "../render/debug.h"
#include "../resources/assets.h"
#include "../structure/primitive/primitive.h"
#include "../util/interface99_extensions.h"
#include "../util/preprocessor.h"
#include "../ui/ui.h"

/*int helpHandler(const Console* console, char* tokens[CONSOLE_MAX_TOKENS]) {*/
/*    DEBUG_LOG("[CONSOLE] Invoked help handler: %s\n", tokens[0]);*/
/*    return 0;*/
/*}*/
/**/
/*Console* console;*/
/*int console_commands_size = 1;*/
/*ConsoleCommand console_commands[1] = {*/
/*    [0]=(ConsoleCommand) {*/
/*        .name = "help",*/
/*        .handler = helpHandler*/
/*    }*/
/*};*/

static void renderLoadingScreen(RenderContext* ctx) {
    // Draw logo
    POLY_FT4* poly_ft4 = (POLY_FT4*) allocatePrimitive(ctx, sizeof(POLY_FT4));
    setXYWH(
        poly_ft4,
        CENTRE_X - (128 >> 1),
        CENTRE_Y - (128 >> 1),
        128,
        128
    );
    setRGB0(poly_ft4, 0x80, 0x80, 0x80);
    setUVWH(poly_ft4, 0, 0, 128, 128);
    Texture mojang_logo = {0};
    assetLoadTextureDirect(
        ASSET_BUNDLE__START,
        ASSET_TEXTURE__START__MOJANG,
        &mojang_logo
    );
    poly_ft4->tpage = mojang_logo.tpage;
    poly_ft4->clut = mojang_logo.clut;
    polyFT4Render(poly_ft4, 1, ctx);
    FILL* fill = (FILL*) allocatePrimitive(ctx, sizeof(FILL));
    setXY0(fill, 0, 0);
    setWH(fill, SCREEN_XRES, SCREEN_YRES);
    setRGB0(fill, 0xFF, 0xFF, 0xFF);
    fillRender(fill, 1, ctx);
    swapBuffers(ctx);
    swapBuffers(ctx);
}

void minecraftInit(VSelf, void* ctx) ALIAS("Minecraft_init");
void Minecraft_init(VSelf, UNUSED void* ctx) {
    VSELF(Minecraft);
    self->transforms = (Transforms) {
        .translation_rotation = vec3_i16(0),
        .translation_position = vec3_i32(0),
        .geometry_mtx = mat4_i16_i32(0),
        .lighting_mtx = lighting_direction
    };
    self->camera = cameraCreate(&self->transforms);
    self->ctx = (RenderContext) {
        .active = 0,
        .db = {},
        .primitive = NULL,
        .camera = &self->camera,
    };
    initRenderContext(&self->ctx);
    // Input initialisation needs to be before block init
    // since some blocks need to register handlers
    /*AddSIO(0x1c200);*/
    CdInit();
    renderLoadingScreen(&self->ctx);
    inputInit(&input);
    // Unpack LZP archive and load assets
    assetsLoad();
    fontLoad();
    // Load font and open a text stream
    FntLoad(960, 256);
    FntOpen(0, 8, 320, 216, 0, 160);
    // Debugging
    durationTreesInit();
    // Initialise game elements
    blocksInitialiseBuiltin();
    // itemsInitialiseBuiltin();
    // Show main menu
    // menuOpen(MENUID_MAIN);
    // DEBUG_LOG("Finished init\n");
    // return;

    /* ==== TESTING: [START] Load directly into world ====*/

    // Initialise world
    world = worldNew();
    DYN_PTR(
        &world->chunk_provider,
        OverworldPerlinChunkProvider,
        IChunkProvider,
        malloc(sizeof(OverworldPerlinChunkProvider))
    );
    worldInit(world, &self->ctx);
    // Initialise player
    player = playerNew();
    playerInit(player, world, &self->camera);
    // const VECTOR player_positon = vec3_i32(
    //     -(ONE_BLOCK * 1),
    //     (CHUNK_BLOCK_SIZE + (BLOCK_SIZE << 1)) << FIXED_POINT_SHIFT,
    //     ONE_BLOCK * 2
    // );
    // iPhysicsObjectSetPosition(&player->entity.physics_object, &player_positon);
    const VECTOR player_positon = vec3_const_mul(
        vec3_as(VECTOR, world->spawn_position),
        ONE_BLOCK
    );
    iPhysicsObjectSetPosition(&player->entity.physics_object, &player_positon);
#if isDebugFlagEnabled(PLAYER_NOCLIP)
    player->entity.physics_object.flags.no_clip = true;
#else
    player->entity.physics_object.flags.no_clip = false;
#endif
    // Initialise camera with new player position
    playerUpdateCamera(player);
    cameraUpdate(&self->camera);

    Inventory* inventory = VCAST(Inventory*, player->inventory);
    /*Slot* slot = inventoryFindFreeSlot(inventory, 0);*/
    /*IItem* item = itemCreate();*/
    /*GrassItemBlock* grass_item_block = grassItemBlockCreate();*/
    /*DYN_PTR(item,GrassItemBlock, IItem, grass_item_block);*/
    /*VCALL(*item, init);*/
    /*grass_item_block->item_block.item.stack_size = 26;*/
    /*inventorySlotSetItem(slot, item);*/
    /*VCALL_SUPER(*item, Renderable, applyInventoryRenderAttributes);*/

    /*slot = &inventory->slots[slotGroupIndexOffset(INVENTORY_MAIN) + 2];*/
    /*item = itemCreate();*/
    /*grass_item_block = grassItemBlockCreate();*/
    /*DYN_PTR(item, GrassItemBlock, IItem, grass_item_block);*/
    /*VCALL(*item, init);*/
    /*grass_item_block->item_block.item.stack_size = 13;*/
    /*inventorySlotSetItem(slot, item);*/
    /*VCALL_SUPER(*item, Renderable, applyInventoryRenderAttributes);*/

    Slot* slot = inventoryFindFreeSlot(inventory, 0);
    IItem* item = itemGetConstructor(ITEMID_CRAFTING_TABLE)(0);
    ItemBlock* item_block = VCAST_PTR(ItemBlock*, item);
    item_block->item.stack_size = 26;
    inventorySlotSetItem(slot, item);
    VCALL_SUPER(*item, Renderable, applyInventoryRenderAttributes);

    slot = inventoryFindFreeSlot(inventory, 1);
    item = itemGetConstructor(ITEMID_COBBLESTONE)(0);
    item_block = VCAST_PTR(ItemBlock*, item);
    item_block->item.stack_size = 10;
    inventorySlotSetItem(slot, item);
    VCALL_SUPER(*item, Renderable, applyInventoryRenderAttributes);

    slot = inventoryFindFreeSlot(inventory, 2);
    item = itemGetConstructor(ITEMID_CHEST)(0);
    item_block = VCAST_PTR(ItemBlock*, item);
    item_block->item.stack_size = 4;
    inventorySlotSetItem(slot, item);
    VCALL_SUPER(*item, Renderable, applyInventoryRenderAttributes);

    slot = inventoryFindFreeSlot(inventory, 3);
    item = itemGetConstructor(ITEMID_PLANK)(0);
    item_block = VCAST_PTR(ItemBlock*, item);
    item_block->item.stack_size = 32;
    inventorySlotSetItem(slot, item);
    VCALL_SUPER(*item, Renderable, applyInventoryRenderAttributes);
    
    slot = inventoryFindFreeSlot(inventory, 4);
    item = itemGetConstructor(ITEMID_FURNACE)(0);
    item_block = VCAST_PTR(ItemBlock*, item);
    item_block->item.stack_size = 4;
    inventorySlotSetItem(slot, item);
    VCALL_SUPER(*item, Renderable, applyInventoryRenderAttributes);

    slot = inventoryFindFreeSlot(inventory, 5);
    item = itemGetConstructor(ITEMID_WOODEN_STAIRS)(0);
    item_block = VCAST_PTR(ItemBlock*, item);
    item_block->item.stack_size = 32;
    inventorySlotSetItem(slot, item);
    VCALL_SUPER(*item, Renderable, applyInventoryRenderAttributes);

    /* ==== TESTING: [END] Load directly into world ====*/

    DEBUG_LOG("Finished init\n");
}

void minecraftCleanup(VSelf) ALIAS("Minecraft_cleanup");
void Minecraft_cleanup(UNUSED VSelf) {
    durationTreesDestroy();
    worldDestroy(world);
    free(world);
    playerDestroy(player);
    free(player);
    assetsFree();
}

/*void handleConsole() {*/
/*    if (console == NULL) {*/
/*        console = (Console*) malloc(sizeof(Console));*/
/*    }*/
/*    while (true) {*/
/*        putchar('>');*/
/*        putchar(' ');*/
/*        memset(console->command_buffer, '\0', CONSOLE_BUFFER_SIZE);*/
/*        gets(console->command_buffer);*/
/*        if (strncmp(console->command_buffer, "exit", 4) == 0) {*/
/*            break;*/
/*        }*/
/*        consoleExecv(console);*/
/*    }*/
/*    free(console);*/
/*    console = NULL;*/
/*}*/

void minecraftInput(VSelf, const Stats* stats) ALIAS("Minecraft_input");
void Minecraft_input(VSelf, UNUSED const Stats* stats) {
    VSELF(Minecraft);
    /*if (ioctl(0, FIOCSCAN, 0) && getchar() == '`') {*/
    /*    handleConsole();*/
    /*}*/
    self->camera.mode = CAMERA_MODE_FIRST_PERSON;
    // NOTE: If a menu is open, this will handle the input handlers for it
    inputUpdate(&input);
    // DEBUG_LOG("Input update finished\n");
}

void minecraftUpdate(VSelf, const Stats* stats) ALIAS("Minecraft_update");
void Minecraft_update(VSelf, UNUSED const Stats* stats) {
    VSELF(Minecraft);
    if (menuIsOpen()) {
        return;
    }
    worldUpdate(
        world,
        player,
        &player->breaking,
        &self->ctx
    );
    playerUpdate(player, world);
    cameraUpdate(&self->camera);
}

DEFN_DURATION_COMPONENT(render);

void minecraftRender(VSelf, const Stats* stats) ALIAS("Minecraft_render");
void Minecraft_render(VSelf, const Stats* stats) {
    VSELF(Minecraft);
#if isDebugFlagEnabled(OVERLAY_DURATION_TREE)
    durationTreeMakeCurrent(&render_duration_tree);
    if (!render_duration.init) {
        render_duration = durationTreeAddComponent("render");
    } else {
        // TODO: Render duration tree here
    }
#endif
    durationComponentStart(&render_duration);
    if (menuIsOpen()) {
        menuRender(&self->ctx, &self->transforms);
        renderClearConstraints(&self->ctx);
        goto minecraft_render_finalise;
    }
    // Update breaking state textures
    breakingStateUpdateRenderTarget(&player->breaking, &self->ctx);
    // Draw the world
    worldRender(
        world,
        player,
        &self->ctx,
        &self->transforms
    );
    if (world->weather.raining || world->weather.storming) {
        weatherRender(
            world,
            player,
            &self->ctx,
            &self->transforms
        );
    }
    // Clear window constraints
    renderClearConstraints(&self->ctx);
    /*crosshairDraw(&self->ctx);*/
    axisDraw(
        &self->ctx,
        &self->transforms
    );
    renderClearConstraints(&self->ctx);
    // Render UI
    playerRender(player, &self->ctx, &self->transforms);
    // Block UI overlays
    if (block_render_ui_context.function != NULL) {
        block_render_ui_context.function(
            &self->ctx,
            &self->transforms
        );
    }
    renderClearConstraints(&self->ctx);
    debugOverlayDraw(stats, &self->camera, world);
#if isDebugEnabled()
    debugDrawPacketBufferUsageGraph(
        &self->ctx,
        0,
        SCREEN_YRES - HOTBAR_HEIGHT - 20
    );
#endif
    FntPrint(0, PSXMC_VERSION_STRING "\n");
minecraft_render_finalise:;
    // Flush font to screen
    FntFlush(0);
    // Swap buffers and draw the primitives
    swapBuffers(&self->ctx);
    durationComponentEnd();
}
