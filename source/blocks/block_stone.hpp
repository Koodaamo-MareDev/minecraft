#pragma once

#include <block/block_base.hpp>

class BlockStone : public BlockBase
{
public:
    BlockStone(uint16_t id, uint8_t texture_index, Materials material) : BlockBase(id, texture_index, Materials::ROCK) {}
    virtual uint16_t drop_id(uint16_t meta, javaport::Random &random) override;
};