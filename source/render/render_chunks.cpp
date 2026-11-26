#include "render_chunks.hpp"

#include "render_blocks.hpp"
#include "render_fluids.hpp"
#include "render.hpp"

#include <stdexcept>
#include <util/lock.hpp>
#include <world/chunk.hpp>
#include <world/world.hpp>
#include <gertex/displaylist.hpp>
#include <registry/block_list.hpp>

extern bool render_fast_leaves;

namespace ChunkRenderer
{
    void render_section(Section &section, bool transparent, VBO &section_vbo)
    {
        {
            gertex::DisplayList<ShortLitColored> colored_list;
            render_section_colored(&colored_list, section, transparent, 64000U);
            if (!colored_list.empty())
            {
                size_t colored_displist_size = colored_list.aligned_size();
                uint8_t *colored_displist_buf = colored_list.build();
                DCFlushRange(colored_displist_buf, colored_displist_size);
                Lock lock(render_mutex);
                if (transparent)
                {
                    section.colored_transparent.uncached.buffer = colored_displist_buf;
                    section.colored_transparent.uncached.length = colored_displist_size;
                }
                else
                {
                    section.colored.uncached.buffer = colored_displist_buf;
                    section.colored.uncached.length = colored_displist_size;
                }
            }
        }

        gertex::DisplayList<ShortLitIndexed> list;

        // Render the block mesh
        render_section_blocks(&list, section, transparent, 64000U);

        // Render the fluid mesh
        render_section_fluids(&list, section, transparent, 64000U);

        if (list.empty())
        {
            // Clean it up later.
            Lock lock(render_mutex);
            section_vbo.detach();
            return;
        }

        size_t displist_size = list.aligned_size();
        uint8_t *displist_buf = list.build();

        // Invalidate any caches
        DCFlushRange(displist_buf, displist_size);

        // Apply the buffer to the VBO
        Lock lock(render_mutex);
        section_vbo.buffer = displist_buf;
        section_vbo.length = displist_size;
    }

    uint16_t render_section_blocks(gertex::DisplayList<ShortLitIndexed> *list, Section &section, bool transparent, uint16_t max_vertex_count)
    {
        list->begin(GX_QUADS, max_vertex_count);

        uint16_t vertex_count = 0;

        // Build the mesh from the blockstates
        Vec3i section_offset = Vec3i(section.x, section.y, section.z);
        BlockState *block = &section.chunk->blockstates[section.y << 8];
        for (int _y = 0; _y < 16; _y++)
        {
            for (int _z = 0; _z < 16; _z++)
            {
                for (int _x = 0; _x < 16; _x++, block++)
                {
                    Vec3i blockpos = Vec3i(_x, _y, _z) + section_offset;
                    BlockProperties &props = properties(block->id);
                    if (transparent == props.m_transparent && !block_list[block->id]->colored())
                        vertex_count += block_list[block->id]->render(list, block, blockpos);
                }
            }
        }
        return vertex_count;
    }

    uint16_t render_section_colored(gertex::DisplayList<ShortLitColored> *list, Section &section, bool transparent, uint16_t max_vertex_count)
    {
        list->begin(GX_QUADS, max_vertex_count);

        uint16_t vertex_count = 0;

        // Build the mesh from the blockstates
        Vec3i section_offset = Vec3i(section.x, section.y, section.z);
        BlockState *block = &section.chunk->blockstates[section.y << 8];
        for (int _y = 0; _y < 16; _y++)
        {
            for (int _z = 0; _z < 16; _z++)
            {
                for (int _x = 0; _x < 16; _x++, block++)
                {
                    Vec3i blockpos = Vec3i(_x, _y, _z) + section_offset;
                    if (block_list[block->id]->colored() && transparent == properties(block->id).m_transparent)
                        vertex_count += block_list[block->id]->render_colored(list, block, blockpos);
                }
            }
        }
        return vertex_count;
    }

    uint16_t render_section_fluids(gertex::DisplayList<ShortLitIndexed> *list, Section &section, bool transparent, uint16_t max_vertex_count)
    {
        list->begin(GX_TRIANGLES, max_vertex_count);

        uint16_t vertex_count = 0;

        // Build the mesh from the blockstates
        Vec3i chunk_offset = Vec3i(section.x, section.y, section.z);
        BlockState *block = &section.chunk->blockstates[section.y << 8];
        for (int _y = 0; _y < 16; _y++)
        {
            for (int _z = 0; _z < 16; _z++)
            {
                for (int _x = 0; _x < 16; _x++, block++)
                {
                    Vec3i blockpos = Vec3i(_x, _y, _z) + chunk_offset;
                    if (properties(block->id).m_fluid && transparent == properties(block->id).m_transparent)
                        vertex_count += render_fluid(list, block, blockpos, section.chunk->world);
                }
            }
        }
        return vertex_count;
    }

} // namespace ChunkRenderer
