#ifndef RENDER_CHUNKS_HPP
#define RENDER_CHUNKS_HPP

#include <render/base3d.hpp>
#include <gertex/displaylist.hpp>
#include <render/buffer.hpp>
#include <registry/vertex_types.hpp>

class Section;

enum class RenderPass
{
    SOLID,
    TRANSPARENT
};

namespace ChunkRenderer
{
    void render_section(Section &section, bool transparent, VBO &section_vbo);
    uint16_t render_section_fluids(gertex::DisplayList<ShortLitIndexed> *list, Section &section, bool transparent, uint16_t max_vertex_count);
    uint16_t render_section_blocks(gertex::DisplayList<ShortLitIndexed> *list, Section &section, bool transparent, uint16_t max_vertex_count);
    uint16_t render_section_colored(gertex::DisplayList<ShortLitColored> *list, Section &section, bool transparent, uint16_t max_vertex_count);
};

#endif