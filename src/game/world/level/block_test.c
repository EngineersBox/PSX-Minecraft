#include "block_test.h"

#include "../../../core/std/stdlib.h"

#include "../chunk/chunk_structure.h"
#include "../../blocks/blocks.h"
#include "../../../util/interface99_extensions.h"
#include "../../../util/preprocessor.h"

// ==== GENERATOR ====

FWD_DECL void chunkInit(Chunk *chunk);
FWD_DECL void chunkDestroy(const Chunk* chunk);

void blockTestChunkGeneratorInit(VSelf) ALIAS("BlockTestChunkGenerator_init");
void BlockTestChunkGenerator_init(UNUSED VSelf) {
    // Do nothing
}

void blockTestChunkGeneratorDestroy(VSelf) ALIAS("BlockTestChunkGenerator_destroy");
void BlockTestChunkGenerator_destroy(UNUSED VSelf) {
    // Do nothing
}

void blockTestGeneneratorGenerate(VSelf, Chunk* chunk, ChunkHeightmap* heightmap) ALIAS("BlockTestChunkGenerator_generate");
void BlockTestChunkGenerator_generate(UNUSED VSelf, Chunk* chunk, ChunkHeightmap* heightmap) {
    u16 solid_block_count = 0;
    for (i32 x = 0; x < CHUNK_SIZE; x++) {
        for (i32 z = 0; z < CHUNK_SIZE; z++) {
            for (i32 y = 0; y < CHUNK_SIZE; y++) {
                if (x >= 2 && x < 4 && z == 3 && y == 3) {
                    chunk->blocks[chunkBlockIndex(x, y, z)] = woodenStairsBlockCreate(NULL,0 );
                    solid_block_count++;
                    const u32 index = chunkHeightmapIndex(x, z);
                    const u32 top = (*heightmap)[index];
                    const u32 world_y = (chunk->position.vy * CHUNK_SIZE) + y;
                    (*heightmap)[index] = max(top, world_y);
                } else {
                    chunk->blocks[chunkBlockIndex(x, y, z)] = airBlockCreate(NULL, 0);
                }
            }
        }
    }
    chunk->solid_block_count = solid_block_count;
}

// ==== PROVIDER ====

void blockTestChunkProviderInit(VSelf) ALIAS("BlockTestChunkProvider_init");
void BlockTestChunkProvider_init(VSelf) {
    VSELF(BlockTestChunkProvider);
    DYN_PTR(
        &self->generator,
        BlockTestChunkGenerator,
        IChunkGenerator,
        malloc(sizeof(BlockTestChunkGenerator))
    );
    VCALL(self->generator, init);
}

void blockTestChunkProviderDestroy(VSelf);
void BlockTestChunkProvider_destroy(VSelf) {
    VSELF(BlockTestChunkProvider);
    VCALL(self->generator, destroy);
    free(self->generator.self);
}

Chunk* blockTestProvideChunk(VSelf, const VECTOR position, ChunkHeightmap* heightmap) ALIAS("BlockTestChunkProvider_provide");
Chunk* BlockTestChunkProvider_provide(VSelf, const VECTOR position, ChunkHeightmap* heightmap) {
    VSELF(BlockTestChunkProvider);
    Chunk* chunk = chunkNew();
    chunk->position = position;
    chunkInit(chunk);
    VCALL(self->generator, generate, chunk, heightmap);
    return chunk;
}

bool blockTestSaveChunk(VSelf, Chunk* chunk) ALIAS("BlockTestChunkProvider_save");
bool BlockTestChunkProvider_save(UNUSED VSelf, Chunk* chunk) {
    chunkDestroy(chunk);
    return true;
}
