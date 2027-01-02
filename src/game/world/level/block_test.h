#pragma once

#ifndef _GAME_WORLD_LEVEL__BLOCK_TEST_H_
#define _GAME_WORLD_LEVEL__BLOCK_TEST_H_

#include <interface99.h>

#include "../generation/chunk_generator.h"
#include "../generation/chunk_provider.h"

DEFN_CHUNK_GENERATOR(BlockTestChunkGenerator);

void blockTestChunkGeneratorInit(VSelf);
void BlockTestChunkGenerator_init(VSelf);

void blockTestChunkGeneratorDestroy(VSelf);
void BlockTestChunkGenerator_destroy(VSelf);

void blockTestGeneneratorGenerate(VSelf, Chunk* chunk, ChunkHeightmap* heightmap);
void BlockTestChunkGenerator_generate(VSelf, Chunk* chunk, ChunkHeightmap* heightmap);

impl(IChunkGenerator, BlockTestChunkGenerator);

DEFN_CHUNK_PROVIDER(BlockTestChunkProvider);

void blockTestChunkProviderInit(VSelf);
void BlockTestChunkProvider_init(VSelf);

void blockTestChunkProviderDestroy(VSelf);
void BlockTestChunkProvider_destroy(VSelf);

Chunk* blockTestProvideChunk(VSelf, const VECTOR position, ChunkHeightmap* heightmap);
Chunk* BlockTestChunkProvider_provide(VSelf, const VECTOR position, ChunkHeightmap* heightmap);

bool blockTestSaveChunk(VSelf, Chunk* chunk);
bool BlockTestChunkProvider_save(VSelf, Chunk* chunk);

impl(IChunkProvider, BlockTestChunkProvider);

#endif // _GAME_WORLD_LEVEL__BLOCK_TEST_H_
