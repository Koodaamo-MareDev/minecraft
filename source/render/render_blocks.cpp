#include "render_blocks.hpp"

#include <functional>
#include <world/world.hpp>
#include <world/chunk.hpp>
#include <block/blocks.hpp>
#include <registry/block_list.hpp>
#include <registry/vertex_types.hpp>
#include <render/render.hpp>
#include <gertex/displaylist.hpp>
#include <blocks/block_redstone_wire.hpp>
#include <world/chunkprovider.hpp>
#include <pnguin/png_loader.hpp>

static std::map<RenderType, std::function<int(gertex::DisplayList<ShortLitIndexed> *list, BlockState *, const Vec3i &)>> render_functions = {
    {RenderType::full, render_cube_special},
    {RenderType::full_special, render_cube_special},
    {RenderType::cross, render_cross},
    {RenderType::flat_ground, render_flat_ground},
    {RenderType::slab, render_slab},
    {RenderType::special, render_special},
    {RenderType::fluid, render_nothing}};

int render_nothing(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    return 0;
}

int render_inverted_cube_special(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    int vertexCount = 0;
    BlockBase *b = block_list[block->id];
    for (uint8_t i = 0; i < 6; i++)
    {
        if (!render_world || b->should_render_side(render_world, pos, i))
            vertexCount += render_back_face(list, pos, i, get_texture_index(render_world, pos, i, block), block);
    }
    return vertexCount;
}

int render_cube_special(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    int vertexCount = 0;
    BlockBase *b = block_list[block->id];
    for (uint8_t i = 0; i < 6; i++)
    {
        if (!render_world || b->should_render_side(render_world, pos, i))
            vertexCount += render_face(list, pos, i, get_texture_index(render_world, pos, i, block), block);
    }
    return vertexCount;
}

int render_special(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    switch (block->blockid)
    {
    case BlockID::torch:
    case BlockID::unlit_redstone_torch:
    case BlockID::redstone_torch:
    case BlockID::lever:
        return render_torch(list, block, pos);
    case BlockID::wooden_door:
    case BlockID::iron_door:
        return render_door(list, block, pos);
    case BlockID::cactus:
        return render_cactus(list, block, pos);
    default:
        return 0;
    }
}

int render_flat_ground(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    uint8_t lighting = block->light;
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    Vec3f vertex_pos(local_pos.x, local_pos.y, local_pos.z);
    uint32_t texture_index = get_face_texture_index(block, FACE_PY);

    int16_t x = (local_pos.x << BASE3D_POS_FRAC_BITS) - 16;
    int16_t y = (local_pos.y << BASE3D_POS_FRAC_BITS) - 14;
    int16_t z = (local_pos.z << BASE3D_POS_FRAC_BITS) - 16;

    int16_t x1 = ((local_pos.x + 1) << BASE3D_POS_FRAC_BITS) - 16;
    int16_t z1 = ((local_pos.z + 1) << BASE3D_POS_FRAC_BITS) - 16;

    list->put(ShortLitIndexed{.x = x1, .y = y, .z = z, .l = lighting, .i = FACE_PY, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y, .z = z1, .l = lighting, .i = FACE_PY, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x, .y = y, .z = z1, .l = lighting, .i = FACE_PY, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x, .y = y, .z = z, .l = lighting, .i = FACE_PY, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    return 4;
}

int render_snow_layer(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    Vec3f vertex_pos(local_pos.x, local_pos.y, local_pos.z);
    uint32_t texture_index = get_face_texture_index(block, FACE_PY);
    int vertexCount = 4;

    // Top
    render_face(list, pos, FACE_PY, texture_index, block, 0, 2);

    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_NX))
    {
        // Negative X
        render_face(list, pos, FACE_NX, texture_index, block, 0, 2);
        vertexCount += 4;
    }
    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_PX))
    {
        // Positive X
        render_face(list, pos, FACE_PX, texture_index, block, 0, 2);
        vertexCount += 4;
    }
    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_NZ))
    {
        // Negative Z
        render_face(list, pos, FACE_NZ, texture_index, block, 0, 2);
        vertexCount += 4;
    }
    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_PZ))
    {
        // Positive Z
        render_face(list, pos, FACE_PZ, texture_index, block, 0, 2);
        vertexCount += 4;
    }
    return vertexCount;
}

int render_torch(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    Vec3f vertex_pos(local_pos.x, local_pos.y + 0.1875, local_pos.z);
    switch (block->meta & 0x7)
    {
    case 1: // Facing east
        vertex_pos.x -= 0.125;
        return render_torch_with_angle(list, block, vertex_pos, -0.4, 0);
    case 2: // Facing west
        vertex_pos.x += 0.125;
        return render_torch_with_angle(list, block, vertex_pos, 0.4, 0);
    case 3: // Facing south
        vertex_pos.z -= 0.125;
        return render_torch_with_angle(list, block, vertex_pos, 0, -0.4);
    case 4: // Facing north
        vertex_pos.z += 0.125;
        return render_torch_with_angle(list, block, vertex_pos, 0, 0.4);
    default: // Facing up
        vertex_pos.y -= 0.1875;
        return render_torch_with_angle(list, block, vertex_pos, 0, 0);
    }
}

int render_torch_with_angle(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3f &vertex_pos, float ax, float az)
{
    uint8_t lighting = block->light;
    uint32_t texture_index = get_default_texture_index(block->blockid);

    // Negative X side
    list->put(ShortLitIndexed{.x = int16_t(-2 + vertex_pos.x * 32 + ax * 16), int16_t(vertex_pos.y * 32 - 16), int16_t(vertex_pos.z * 32 - 16 + az * 16), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(-2 + vertex_pos.x * 32), int16_t(vertex_pos.y * 32 + 16), int16_t(vertex_pos.z * 32 - 16), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(-2 + vertex_pos.x * 32), int16_t(vertex_pos.y * 32 + 16), int16_t(vertex_pos.z * 32 + 16), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(-2 + vertex_pos.x * 32 + ax * 16), int16_t(vertex_pos.y * 32 - 16), int16_t(vertex_pos.z * 32 + 16 + az * 16), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // Positive X side
    list->put(ShortLitIndexed{.x = int16_t(+2 + vertex_pos.x * 32 + ax * 16), int16_t(vertex_pos.y * 32 + -16), int16_t(vertex_pos.z * 32 + 16 + az * 16), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(+2 + vertex_pos.x * 32), int16_t(vertex_pos.y * 32 + 16), int16_t(vertex_pos.z * 32 + 16), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(+2 + vertex_pos.x * 32), int16_t(vertex_pos.y * 32 + 16), int16_t(vertex_pos.z * 32 - 16), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(+2 + vertex_pos.x * 32 + ax * 16), int16_t(vertex_pos.y * 32 + -16), int16_t(vertex_pos.z * 32 - 16 + az * 16), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // Negative Z side
    list->put(ShortLitIndexed{.x = int16_t(+16 + vertex_pos.x * 32 + ax * 16), int16_t(vertex_pos.y * 32 + -16), int16_t(vertex_pos.z * 32 - 2 + az * 16), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(+16 + vertex_pos.x * 32), int16_t(vertex_pos.y * 32 + 16), int16_t(vertex_pos.z * 32 - 2), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(-16 + vertex_pos.x * 32), int16_t(vertex_pos.y * 32 + 16), int16_t(vertex_pos.z * 32 - 2), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(-16 + vertex_pos.x * 32 + ax * 16), int16_t(vertex_pos.y * 32 + -16), int16_t(vertex_pos.z * 32 - 2 + az * 16), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // Positive Z side
    list->put(ShortLitIndexed{.x = int16_t(-16 + vertex_pos.x * 32 + ax * 16), int16_t(vertex_pos.y * 32 + -16), int16_t(vertex_pos.z * 32 + 2 + az * 16), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(-16 + vertex_pos.x * 32), int16_t(vertex_pos.y * 32 + 16), int16_t(vertex_pos.z * 32 + 2), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(+16 + vertex_pos.x * 32), int16_t(vertex_pos.y * 32 + 16), int16_t(vertex_pos.z * 32 + 2), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(+16 + vertex_pos.x * 32 + ax * 16), int16_t(vertex_pos.y * 32 + -16), int16_t(vertex_pos.z * 32 + 2 + az * 16), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // Top side
    list->put(ShortLitIndexed{.x = int16_t(+2 + vertex_pos.x * 32 + ax * 6), int16_t(vertex_pos.y * 32 + 4), int16_t(-2 + vertex_pos.z * 32 + az * 6), .l = lighting, .i = FACE_PY, .u = float(TEXTURE_X(texture_index) + 7. * TEXTURE_PIXEL_SIZE), .v = float(TEXTURE_Y(texture_index) + 8. * TEXTURE_PIXEL_SIZE)});
    list->put(ShortLitIndexed{.x = int16_t(+2 + vertex_pos.x * 32 + ax * 6), int16_t(vertex_pos.y * 32 + 4), int16_t(+2 + vertex_pos.z * 32 + az * 6), .l = lighting, .i = FACE_PY, .u = float(TEXTURE_X(texture_index) + 9. * TEXTURE_PIXEL_SIZE), .v = float(TEXTURE_Y(texture_index) + 8. * TEXTURE_PIXEL_SIZE)});
    list->put(ShortLitIndexed{.x = int16_t(-2 + vertex_pos.x * 32 + ax * 6), int16_t(vertex_pos.y * 32 + 4), int16_t(+2 + vertex_pos.z * 32 + az * 6), .l = lighting, .i = FACE_PY, .u = float(TEXTURE_X(texture_index) + 9. * TEXTURE_PIXEL_SIZE), .v = float(TEXTURE_Y(texture_index) + 6. * TEXTURE_PIXEL_SIZE)});
    list->put(ShortLitIndexed{.x = int16_t(-2 + vertex_pos.x * 32 + ax * 6), int16_t(vertex_pos.y * 32 + 4), int16_t(-2 + vertex_pos.z * 32 + az * 6), .l = lighting, .i = FACE_PY, .u = float(TEXTURE_X(texture_index) + 7. * TEXTURE_PIXEL_SIZE), .v = float(TEXTURE_Y(texture_index) + 6. * TEXTURE_PIXEL_SIZE)});

    return 20;
}

int render_door(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    uint8_t lighting = block->light;
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    Vec3f vertex_pos = Vec3f(local_pos.x, local_pos.y, local_pos.z) - Vec3f(0.5);

    uint32_t texture_index = get_default_texture_index(block->blockid);
    bool replace_texture = texture_index != properties(block->id).m_texture_index;
    bool top_half = block->meta & 8;
    bool open = block->meta & 4;
    uint8_t direction = block->meta & 3;
    if (!open)
        direction = (direction + 3) & 3;
    if (!top_half && !replace_texture)
        texture_index += 16;

    constexpr vfloat_t door_thickness = 0.1875;

    AABB door_bounds(Vec3f(0, 0, 0), Vec3f(1, 1, 1));
    if (direction == 0)
        door_bounds.max.z -= 1 - door_thickness;
    else if (direction == 1)
        door_bounds.min.x += 1 - door_thickness;
    else if (direction == 2)
        door_bounds.min.z += 1 - door_thickness;
    else if (direction == 3)
        door_bounds.max.x -= 1 - door_thickness;

    // We'll calculate the vertices and UVs based on the door's bounds

    // Bottom face (we'll not render the bottom face of the top half)
    if (!top_half)
    {
        list->put(ShortLitIndexed{.x = int16_t((vertex_pos.x + door_bounds.min.x) * 16), int16_t((vertex_pos.y + door_bounds.min.y) * 16), int16_t((vertex_pos.z + door_bounds.min.z) * 16), .l = lighting, .i = FACE_NY, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_Y(texture_index) + (door_bounds.min.z * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t((vertex_pos.x + door_bounds.min.x) * 16), int16_t((vertex_pos.y + door_bounds.min.y) * 16), int16_t((vertex_pos.z + door_bounds.max.z) * 16), .l = lighting, .i = FACE_NY, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_Y(texture_index) + (door_bounds.max.z * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t((vertex_pos.x + door_bounds.max.x) * 16), int16_t((vertex_pos.y + door_bounds.min.y) * 16), int16_t((vertex_pos.z + door_bounds.max.z) * 16), .l = lighting, .i = FACE_NY, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_Y(texture_index) + (door_bounds.max.z * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t((vertex_pos.x + door_bounds.max.x) * 16), int16_t((vertex_pos.y + door_bounds.min.y) * 16), int16_t((vertex_pos.z + door_bounds.min.z) * 16), .l = lighting, .i = FACE_NY, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_Y(texture_index) + (door_bounds.min.z * TEXTURE_BLOCK_SIZE))});
    }

    // Top face (we'll not render the top face of the bottom half)
    if (top_half)
    {
        list->put(ShortLitIndexed{.x = int16_t((vertex_pos.x + door_bounds.min.x) * 16), int16_t((vertex_pos.y + door_bounds.max.y) * 16), int16_t((vertex_pos.z + door_bounds.min.z) * 16), .l = lighting, .i = FACE_PY, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_Y(texture_index) + (door_bounds.min.z * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t((vertex_pos.x + door_bounds.min.x) * 16), int16_t((vertex_pos.y + door_bounds.max.y) * 16), int16_t((vertex_pos.z + door_bounds.max.z) * 16), .l = lighting, .i = FACE_PY, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_Y(texture_index) + (door_bounds.max.z * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t((vertex_pos.x + door_bounds.max.x) * 16), int16_t((vertex_pos.y + door_bounds.max.y) * 16), int16_t((vertex_pos.z + door_bounds.max.z) * 16), .l = lighting, .i = FACE_PY, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_Y(texture_index) + (door_bounds.max.z * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t((vertex_pos.x + door_bounds.max.x) * 16), int16_t((vertex_pos.y + door_bounds.max.y) * 16), int16_t((vertex_pos.z + door_bounds.min.z) * 16), .l = lighting, .i = FACE_PY, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_Y(texture_index) + (door_bounds.min.z * TEXTURE_BLOCK_SIZE))});
    }

    bool flip_states[4] = {false, false, false, false};

    for (int i = 0; i < 4; i++)
    {
        int mirrorFlag = (direction >> 1) + ((i & 1) ^ direction);
        mirrorFlag += open;
        if ((mirrorFlag & 1) != 0)
            flip_states[i] = true;
    }

    // Negative X side
    if (flip_states[1])
    {
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
    }
    else
    {
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index) - (door_bounds.min.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index) - (door_bounds.max.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index) - (door_bounds.max.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index) - (door_bounds.min.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
    }

    // Positive X side
    if (flip_states[3])
    {
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
    }
    else
    {
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_PX(texture_index) - (door_bounds.min.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_PX(texture_index) - (door_bounds.max.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_PX(texture_index) - (door_bounds.max.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_PX, .u = float(TEXTURE_PX(texture_index) - (door_bounds.min.z * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
    }

    // Negative Z side
    if (flip_states[2])
    {
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
    }
    else
    {
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index) - (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index) - (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index) - (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.min.z), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index) - (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
    }

    // Positive Z side
    if (flip_states[0])
    {
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_X(texture_index) + (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_X(texture_index) + (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
    }
    else
    {
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index) - (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.max.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index) - (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.max.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.max.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index) - (door_bounds.max.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
        list->put(ShortLitIndexed{.x = int16_t(vertex_pos.x + door_bounds.min.x), int16_t(vertex_pos.y + door_bounds.min.y), int16_t(vertex_pos.z + door_bounds.max.z), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index) - (door_bounds.min.x * TEXTURE_BLOCK_SIZE)), .v = float(TEXTURE_PY(texture_index) - (door_bounds.min.y * TEXTURE_BLOCK_SIZE))});
    }
    return 20;
}

int render_cactus(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{

    uint8_t lighting = block->light;
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    uint32_t texture_index = get_default_texture_index(block->blockid);
    uint32_t top_texture_index = texture_index - 1;
    uint32_t bottom_texture_index = texture_index + 1;

    int vertexCount = 16;

    int16_t x = (local_pos.x << BASE3D_POS_FRAC_BITS);
    int16_t y = (local_pos.y << BASE3D_POS_FRAC_BITS);
    int16_t z = (local_pos.z << BASE3D_POS_FRAC_BITS);

    int16_t x0 = x - 16;
    int16_t x1 = x + 16;
    int16_t z0 = z - 16;
    int16_t z1 = z + 16;

    int16_t y0 = y - 16;
    int16_t y1 = y + 16;

    // Positive X side
    list->put(ShortLitIndexed{.x = int16_t(x1 - 1), .y = y0, .z = z1, .l = lighting, .i = FACE_PX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(x1 - 1), .y = y1, .z = z1, .l = lighting, .i = FACE_PX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(x1 - 1), .y = y1, .z = z0, .l = lighting, .i = FACE_PX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(x1 - 1), .y = y0, .z = z0, .l = lighting, .i = FACE_PX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // Negative X side
    list->put(ShortLitIndexed{.x = int16_t(x0 + 1), .y = y0, .z = z0, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(x0 + 1), .y = y1, .z = z0, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(x0 + 1), .y = y1, .z = z1, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = int16_t(x0 + 1), .y = y0, .z = z1, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // Bottom face
    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_NY))
    {
        list->put(ShortLitIndexed{.x = x0, .y = y0, .z = z0, .l = lighting, .i = FACE_NY, .u = float(TEXTURE_NX(bottom_texture_index)), .v = float(TEXTURE_PY(bottom_texture_index))});
        list->put(ShortLitIndexed{.x = x0, .y = y0, .z = z1, .l = lighting, .i = FACE_NY, .u = float(TEXTURE_NX(bottom_texture_index)), .v = float(TEXTURE_NY(bottom_texture_index))});
        list->put(ShortLitIndexed{.x = x1, .y = y0, .z = z1, .l = lighting, .i = FACE_NY, .u = float(TEXTURE_PX(bottom_texture_index)), .v = float(TEXTURE_NY(bottom_texture_index))});
        list->put(ShortLitIndexed{.x = x1, .y = y0, .z = z0, .l = lighting, .i = FACE_NY, .u = float(TEXTURE_PX(bottom_texture_index)), .v = float(TEXTURE_PY(bottom_texture_index))});
        vertexCount += 4;
    }
    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_PY))
    {
        // Top face
        list->put(ShortLitIndexed{.x = x1, .y = y1, .z = z0, .l = lighting, .i = FACE_PY, .u = float(TEXTURE_NX(top_texture_index)), .v = float(TEXTURE_PY(top_texture_index))});
        list->put(ShortLitIndexed{.x = x1, .y = y1, .z = z1, .l = lighting, .i = FACE_PY, .u = float(TEXTURE_NX(top_texture_index)), .v = float(TEXTURE_NY(top_texture_index))});
        list->put(ShortLitIndexed{.x = x0, .y = y1, .z = z1, .l = lighting, .i = FACE_PY, .u = float(TEXTURE_PX(top_texture_index)), .v = float(TEXTURE_NY(top_texture_index))});
        list->put(ShortLitIndexed{.x = x0, .y = y1, .z = z0, .l = lighting, .i = FACE_PY, .u = float(TEXTURE_PX(top_texture_index)), .v = float(TEXTURE_PY(top_texture_index))});
        vertexCount += 4;
    }
    // Positive Z side
    list->put(ShortLitIndexed{.x = x0, .y = y0, .z = int16_t(z1 - 1), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y1, .z = int16_t(z1 - 1), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y1, .z = int16_t(z1 - 1), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y0, .z = int16_t(z1 - 1), .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // Negative Z side
    list->put(ShortLitIndexed{.x = x1, .y = y0, .z = int16_t(z0 + 1), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y1, .z = int16_t(z0 + 1), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y1, .z = int16_t(z0 + 1), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y0, .z = int16_t(z0 + 1), .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    return vertexCount;
}
int render_cross(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    uint8_t lighting = block->light;
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    Vec3f vertex_pos(local_pos.x, local_pos.y, local_pos.z);
    uint32_t texture_index = get_face_texture_index(block, FACE_PY);

    int16_t x0 = (local_pos.x << BASE3D_POS_FRAC_BITS) - 16;
    int16_t x1 = (local_pos.x << BASE3D_POS_FRAC_BITS) + 16;
    int16_t y0 = (local_pos.y << BASE3D_POS_FRAC_BITS) - 16;
    int16_t y1 = (local_pos.y << BASE3D_POS_FRAC_BITS) + 16;
    int16_t z0 = (local_pos.z << BASE3D_POS_FRAC_BITS) - 16;
    int16_t z1 = (local_pos.z << BASE3D_POS_FRAC_BITS) + 16;

    // NX, NZ -> PX, PZ
    list->put(ShortLitIndexed{.x = x0, .y = y0, .z = z0, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y1, .z = z0, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y1, .z = z1, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y0, .z = z1, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // PX, NZ -> NX, PZ
    list->put(ShortLitIndexed{.x = x1, .y = y0, .z = z0, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y1, .z = z0, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y1, .z = z1, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y0, .z = z1, .l = lighting, .i = FACE_NX, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // NX, PZ -> PX, NZ
    list->put(ShortLitIndexed{.x = x0, .y = y0, .z = z1, .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y1, .z = z1, .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y1, .z = z0, .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y0, .z = z0, .l = lighting, .i = FACE_PZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    // PX, PZ -> NX, NZ
    list->put(ShortLitIndexed{.x = x1, .y = y0, .z = z1, .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))});
    list->put(ShortLitIndexed{.x = x1, .y = y1, .z = z1, .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y1, .z = z0, .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))});
    list->put(ShortLitIndexed{.x = x0, .y = y0, .z = z0, .l = lighting, .i = FACE_NZ, .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))});

    return 16;
}

int render_slab(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    Vec3f vertex_pos(local_pos.x, local_pos.y, local_pos.z);

    // Check for texture overrides
    uint32_t texture_index = get_texture_index(render_world, pos, +BlockFace::PY, block);
    uint32_t top_index = texture_index;
    uint32_t side_index = top_index - 1;
    uint32_t bottom_index = top_index;
    bool render_top = true;
    bool render_bottom = true;
    bool top_half = block->meta & 8;
    int slab_type = block->meta & 7;
    switch (slab_type)
    {
    case 1: // Sandstone slab
        top_index = 176;
        side_index = 192;
        bottom_index = 208;
        break;
    case 2: // Wooden slab
        top_index = side_index = bottom_index = 4;
        break;
    case 3: // Cobblestone slab
        top_index = side_index = bottom_index = 16;
        break;
    case 4: // Brick slab
        top_index = side_index = bottom_index = 7;
        break;
    case 5: // Stone brick slab
        top_index = side_index = bottom_index = 54;
        break;
    default:
        break;
    }

    if (texture_index != properties(block->id).m_texture_index)
        bottom_index = side_index = top_index = texture_index;

    int vertexCount = 0;
    int min_y = top_half ? 8 : 0;
    int max_y = min_y + 8;
    if (top_half)
    {
        vertex_pos = vertex_pos + Vec3f(0, 0.5, 0);
        if (!block_list[block->id]->should_render_side(render_world, pos, +BlockFace::PY))
            render_top = false;
    }
    else
    {
        if (!block_list[block->id]->should_render_side(render_world, pos, +BlockFace::NY))
            render_bottom = false;
    }
    bool faces[6] = {
        block_list[block->id]->should_render_side(render_world, pos, +BlockFace::NX),
        block_list[block->id]->should_render_side(render_world, pos, +BlockFace::PX),
        render_bottom,
        render_top,
        block_list[block->id]->should_render_side(render_world, pos, +BlockFace::NZ),
        block_list[block->id]->should_render_side(render_world, pos, +BlockFace::PZ)};

    for (int i = 0; i < 6; i++)
    {
        if (faces[i])
        {
            uint32_t face_texture_index = side_index;
            if (i == +BlockFace::NY)
                face_texture_index = bottom_index;
            else if (i == +BlockFace::PY)
                face_texture_index = top_index;
            vertexCount += render_face(list, pos, i, face_texture_index, block, min_y, max_y);
        }
    }
    return vertexCount;
}

int render_leaves(gertex::DisplayList<ShortLitColored> *list, BlockState *block, const Vec3i &pos)
{
    int vertexCount = 0;
    BlockBase *block_base = block_list[block->id];

    uint8_t *fcolors = get_face_colors();
    uint8_t r = 0x61;
    uint8_t g = 0x99;
    uint8_t b = 0x61;
    if (block->meta == 2)
    {
        r = 0x80;
        g = 0xA7;
        b = 0x55;
    }
    else if (render_world && !render_world->hell)
    {
        float temperature = 0;
        float humidity = 0;
        static pnguin::PNGFile color_file(RESOURCES_DIR "textures/misc/foliagecolor.png");
        ChunkProviderOverworld *overworld_gen = dynamic_cast<ChunkProviderOverworld *>(render_world->chunk_provider);
        if (overworld_gen)
        {
            overworld_gen->terrain_gen->generate_biome_data(pos.x, pos.z, 1, 1);
            temperature = overworld_gen->terrain_gen->temperature[0];
            humidity = overworld_gen->terrain_gen->humidity[0];
        }
        // Fetch color from the raw texture data
        humidity *= temperature;
        int t_x = int((1.0f - temperature) * 255.0f);
        int h_y = int((1.0f - humidity) * 255.0f);
        const uint8_t *colors = color_file.get_data() + ((((h_y << 8) | t_x) & 0xFFFF) << 2);
        r = colors[0];
        g = colors[1];
        b = colors[2];
    }
    for (uint8_t j = 0; j < 6; j++)
    {
        if (!render_world || block_base->should_render_side(render_world, pos, j))
        {
            uint8_t ao[4] = {0, 0, 0, 0};
            uint8_t lighting[4] = {0, 0, 0, 0};
            ShortLitColored vertices[4];
            uint8_t index = 0;
            uint8_t texture_index = get_texture_index(render_world, pos, j, block);
            get_face_colored(pos, j, texture_index, block, 0, 16, vertices, lighting, ao);
            if (texture_index >= 240 && texture_index < 250)
            {
                // Force full brightness for breaking block override
                lighting[0] = lighting[1] = lighting[2] = lighting[3] = 255;
                // Reset ambient occlusion
                ao[0] = ao[1] = ao[2] = ao[3] = 0;
            }
            index = (ao[0] + ao[3] > ao[1] + ao[2]);
            for (int i = 0; i < 4; i++)
            {
                int light_ind = (j + ao[i]) << 2;
                vertices[i].r = (fcolors[light_ind] / 255.0f * r);
                vertices[i].g = (fcolors[light_ind | 1] / 255.0f * g);
                vertices[i].b = (fcolors[light_ind | 2] / 255.0f * b);
                vertices[i].a = 255;
                vertices[i].l = lighting[i];
            }
            list->put(vertices[index]);
            index = (index + 1) & 3;
            list->put(vertices[index]);
            index = (index + 1) & 3;
            list->put(vertices[index]);
            index = (index + 1) & 3;
            list->put(vertices[index]);
            vertexCount += 4;
        }
    }

    return vertexCount;
}

int render_grass(gertex::DisplayList<ShortLitColored> *list, BlockState *block, const Vec3i &pos)
{
    int vertexCount = 0;
    BlockBase *b = block_list[block->id];
    static pnguin::PNGFile color_file(RESOURCES_DIR "textures/misc/grasscolor.png");
    uint8_t *fcolors = get_face_colors();
    for (uint8_t j = 0; j < 6; j++)
    {
        if (!render_world || b->should_render_side(render_world, pos, j))
        {
            uint8_t r = 255;
            uint8_t g = 255;
            uint8_t b = 255;
            if (j == +BlockFace::PY)
            {
                float temperature = 0;
                float humidity = 0;
                if (render_world && !render_world->hell)
                {
                    ChunkProviderOverworld *overworld_gen = dynamic_cast<ChunkProviderOverworld *>(render_world->chunk_provider);
                    if (overworld_gen)
                    {
                        overworld_gen->terrain_gen->generate_biome_data(pos.x, pos.z, 1, 1);
                        temperature = overworld_gen->terrain_gen->temperature[0];
                        humidity = overworld_gen->terrain_gen->humidity[0];
                    }
                }
                // Fetch color from the raw texture data
                humidity *= temperature;
                int t_x = int((1.0f - temperature) * 255.0f);
                int h_y = int((1.0f - humidity) * 255.0f);
                const uint8_t *colors = color_file.get_data() + ((((h_y << 8) | t_x) & 0xFFFF) << 2);
                r = colors[0];
                g = colors[1];
                b = colors[2];
            }
            uint8_t ao[4] = {0, 0, 0, 0};
            uint8_t lighting[4] = {0, 0, 0, 0};
            ShortLitColored vertices[4];
            uint8_t index = 0;
            uint8_t texture_index = get_texture_index(render_world, pos, j, block);
            get_face_colored(pos, j, texture_index, block, 0, 16, vertices, lighting, ao);
            if (texture_index >= 240 && texture_index < 250)
            {
                // Force full brightness for breaking block override
                lighting[0] = lighting[1] = lighting[2] = lighting[3] = 255;
                // Reset ambient occlusion
                ao[0] = ao[1] = ao[2] = ao[3] = 0;
            }
            index = (ao[0] + ao[3] > ao[1] + ao[2]);
            for (int i = 0; i < 4; i++)
            {
                int light_ind = (j + ao[i]) << 2;
                vertices[i].r = (fcolors[light_ind] / 255.0f * r);
                vertices[i].g = (fcolors[light_ind | 1] / 255.0f * g);
                vertices[i].b = (fcolors[light_ind | 2] / 255.0f * b);
                vertices[i].a = 255;
                vertices[i].l = lighting[i];
            }
            list->put(vertices[index]);
            index = (index + 1) & 3;
            list->put(vertices[index]);
            index = (index + 1) & 3;
            list->put(vertices[index]);
            index = (index + 1) & 3;
            list->put(vertices[index]);
            vertexCount += 4;
        }
    }

    return vertexCount;
}

int render_wire(gertex::DisplayList<ShortLitColored> *list, BlockState *block, const Vec3i &pos)
{
    const Vec3i offsets[4]{
        {-1, 0, 0},
        {+1, 0, 0},
        {0, 0, -1},
        {0, 0, +1},
    };

    float power = float(int(block->meta) / 15.0f);
    uint8_t r = uint8_t(power * 170.0f) + 85;
    // r = (light_map[(int(block->light)) << 2] / 255.0f) * r;
    uint8_t lighting = block->light;
    uint8_t g = 0;
    uint8_t b = 0;
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    Vec3f vertex_pos(local_pos.x, local_pos.y, local_pos.z);
    uint32_t texture_index = block_list[block->id]->face_texture_index(0, 0);

    int16_t x = (local_pos.x << BASE3D_POS_FRAC_BITS) - 16;
    int16_t y = (local_pos.y << BASE3D_POS_FRAC_BITS) - 14;
    int16_t z = (local_pos.z << BASE3D_POS_FRAC_BITS) - 16;

    bool has_connection[4] = {
        false,
        false,
        false,
        false,
    };

    bool has_diagonal_connection[4] = {
        false,
        false,
        false,
        false,
    };
    bool has_opaque_above = block_at(render_world, pos + Vec3i{0, 1, 0})->is_opaque();

    for (uint8_t i = 0; i < 4; i++)
        has_connection[i] = BlockRedstoneWire::is_source_or_wire(render_world, pos + offsets[i]) ||
                            (!block_at(render_world, pos + offsets[i])->is_opaque() && BlockRedstoneWire::is_source_or_wire(render_world, pos + offsets[i] - Vec3i{0, 1, 0}));

    if (!has_opaque_above)
    {
        for (uint8_t i = 0; i < 4; i++)
            has_connection[i] |= (has_diagonal_connection[i] = (block_at(render_world, pos + offsets[i])->is_opaque() && BlockRedstoneWire::is_source_or_wire(render_world, pos + offsets[i] + Vec3i{0, 1, 0})));
    }

    int16_t x0 = x;
    int16_t z0 = z;
    int16_t x1 = x + 32;
    int16_t z1 = z + 32;
    float u0 = float(TEXTURE_NX(texture_index));
    float v0 = float(TEXTURE_NY(texture_index));
    float u1 = float(TEXTURE_PX(texture_index));
    float v1 = float(TEXTURE_PY(texture_index));
    const int16_t no_connection_pos_margin = 10;
    const float no_connection_uv_margin = TEXTURE_PIXEL_SIZE * 5;

    // 0 = corner/dot, 1 = X line, 2 = Z line
    uint8_t state = 0;
    if ((has_connection[0] || has_connection[1]) && !has_connection[2] && !has_connection[3])
        state = 1;
    if ((has_connection[2] || has_connection[3]) && !has_connection[0] && !has_connection[1])
        state = 2;

    int vertex_count = 0;

    if (state == 0)
    {
        // Handle corners (if any)
        if (has_connection[0] || has_connection[1] || has_connection[2] || has_connection[3])
        {
            // -X
            if (!has_connection[0])
            {
                x0 += no_connection_pos_margin;
                u0 += no_connection_uv_margin;
            }

            // +X
            if (!has_connection[1])
            {
                x1 -= no_connection_pos_margin;
                u1 -= no_connection_uv_margin;
            }

            // -Z
            if (!has_connection[2])
            {
                z0 += no_connection_pos_margin;
                v0 += no_connection_uv_margin;
            }

            // +Z
            if (!has_connection[3])
            {
                z1 -= no_connection_pos_margin;
                v1 -= no_connection_uv_margin;
            }
        }
        list->put(ShortLitColored{.x = x1, .y = y, .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v0});
        list->put(ShortLitColored{.x = x1, .y = y, .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v1});
        list->put(ShortLitColored{.x = x0, .y = y, .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v1});
        list->put(ShortLitColored{.x = x0, .y = y, .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v0});
        vertex_count += 4;
    }
    else
    {
        u0 += TEXTURE_BLOCK_SIZE;
        u1 += TEXTURE_BLOCK_SIZE;
        if (state == 1)
        {
            list->put(ShortLitColored{.x = x1, .y = y, .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v1});
            list->put(ShortLitColored{.x = x1, .y = y, .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v0});
            list->put(ShortLitColored{.x = x0, .y = y, .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v0});
            list->put(ShortLitColored{.x = x0, .y = y, .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v1});
            vertex_count += 4;
        }
        else if (state == 2)
        {
            list->put(ShortLitColored{.x = x1, .y = y, .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v1});
            list->put(ShortLitColored{.x = x1, .y = y, .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v1});
            list->put(ShortLitColored{.x = x0, .y = y, .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v0});
            list->put(ShortLitColored{.x = x0, .y = y, .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v0});
            vertex_count += 4;
        }
        u0 -= TEXTURE_BLOCK_SIZE;
        u1 -= TEXTURE_BLOCK_SIZE;
    }
    if (!has_opaque_above)
    {
        u0 += TEXTURE_BLOCK_SIZE;
        u1 += TEXTURE_BLOCK_SIZE;

        // Wall -X
        if (has_diagonal_connection[0])
        {
            list->put(ShortLitColored{.x = int16_t(x + 2), .y = int16_t(y + 32), .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v1});
            list->put(ShortLitColored{.x = int16_t(x + 2), .y = y, .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v1});
            list->put(ShortLitColored{.x = int16_t(x + 2), .y = y, .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v0});
            list->put(ShortLitColored{.x = int16_t(x + 2), .y = int16_t(y + 32), .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v0});
            vertex_count += 4;
        }
        // Wall +X
        if (has_diagonal_connection[1])
        {
            list->put(ShortLitColored{.x = int16_t(x + 30), .y = y, .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v0});
            list->put(ShortLitColored{.x = int16_t(x + 30), .y = int16_t(y + 32), .z = z0, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v0});
            list->put(ShortLitColored{.x = int16_t(x + 30), .y = int16_t(y + 32), .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v1});
            list->put(ShortLitColored{.x = int16_t(x + 30), .y = y, .z = z1, .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v1});
            vertex_count += 4;
        }
        // Wall -Z
        if (has_diagonal_connection[2])
        {
            list->put(ShortLitColored{.x = x0, .y = y, .z = int16_t(z + 2), .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v0});
            list->put(ShortLitColored{.x = x0, .y = int16_t(y + 32), .z = int16_t(z + 2), .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v0});
            list->put(ShortLitColored{.x = x1, .y = int16_t(y + 32), .z = int16_t(z + 2), .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v1});
            list->put(ShortLitColored{.x = x1, .y = y, .z = int16_t(z + 2), .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v1});
            vertex_count += 4;
        }
        // Wall +Z
        if (has_diagonal_connection[3])
        {
            list->put(ShortLitColored{.x = x0, .y = int16_t(y + 32), .z = int16_t(z + 30), .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v1});
            list->put(ShortLitColored{.x = x0, .y = y, .z = int16_t(z + 30), .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v1});
            list->put(ShortLitColored{.x = x1, .y = y, .z = int16_t(z + 30), .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u0, .v = v0});
            list->put(ShortLitColored{.x = x1, .y = int16_t(y + 32), .z = int16_t(z + 30), .l = lighting, .r = r, .g = g, .b = b, .a = 255, .u = u1, .v = v0});
            vertex_count += 4;
        }
    }
    return vertex_count;
}

int render_repeater(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos)
{
    Vec3i local_pos(pos.x & 0xF, pos.y & 0xF, pos.z & 0xF);
    Vec3f vertex_pos(local_pos.x, local_pos.y, local_pos.z);
    uint32_t texture_index = get_face_texture_index(block, FACE_PY);
    int vertexCount = 4;
    uint8_t lighting = block->light;

    uint8_t direction = block->meta & 0x03;
    uint8_t ticks = (block->meta >> 2) & 0x03;

    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_NX))
    {
        // Negative X
        render_face(list, pos, FACE_NX, texture_index, block, 0, 2);
        vertexCount += 4;
    }
    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_PX))
    {
        // Positive X
        render_face(list, pos, FACE_PX, texture_index, block, 0, 2);
        vertexCount += 4;
    }
    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_NZ))
    {
        // Negative Z
        render_face(list, pos, FACE_NZ, texture_index, block, 0, 2);
        vertexCount += 4;
    }
    if (!render_world || block_list[block->id]->should_render_side(render_world, pos, FACE_PZ))
    {
        // Positive Z
        render_face(list, pos, FACE_PZ, texture_index, block, 0, 2);
        vertexCount += 4;
    }

    float u0 = float(TEXTURE_NX(texture_index));
    float u1 = float(TEXTURE_PX(texture_index));
    float v0 = float(TEXTURE_NY(texture_index));
    float v1 = float(TEXTURE_PY(texture_index));

    const float corner_u[4] = {u1, u1, u0, u0};
    const float corner_v[4] = {v0, v1, v1, v0};
    float u[4], v[4];
    for (int i = 0; i < 4; i++)
    {
        int src = (i - direction) & 3;
        u[i] = corner_u[src];
        v[i] = corner_v[src];
    }

    int16_t x = (local_pos.x << BASE3D_POS_FRAC_BITS) - 16;
    int16_t y = (local_pos.y << BASE3D_POS_FRAC_BITS) - 16;
    int16_t z = (local_pos.z << BASE3D_POS_FRAC_BITS) - 16;

    list->put(ShortLitIndexed{.x = x + 32, .y = y + 4, .z = z + 0, .l = lighting, .i = FACE_PY, .u = u[0], .v = v[0]});
    list->put(ShortLitIndexed{.x = x + 32, .y = y + 4, .z = z + 32, .l = lighting, .i = FACE_PY, .u = u[1], .v = v[1]});
    list->put(ShortLitIndexed{.x = x + 0, .y = y + 4, .z = z + 32, .l = lighting, .i = FACE_PY, .u = u[2], .v = v[2]});
    list->put(ShortLitIndexed{.x = x + 0, .y = y + 4, .z = z + 0, .l = lighting, .i = FACE_PY, .u = u[3], .v = v[3]});

    float torch_load_off[4] = {-1 / 16., 1 / 16., 3 / 16., 5 / 16.};
    Vec3f torch_a{0, -3 / 16., 0};
    Vec3f torch_b{0, -3 / 16., 0};

    switch (direction)
    {
    case 0:
        torch_b.z = -0.3125;
        torch_a.z = torch_load_off[ticks];
        break;
    case 1:
        torch_b.x = 0.3125;
        torch_a.x = -torch_load_off[ticks];
        break;
    case 2:
        torch_b.z = 0.3125;
        torch_a.z = -torch_load_off[ticks];
        break;
    case 3:
        torch_b.x = -0.3125;
        torch_a.x = torch_load_off[ticks];
        break;
    default:
        break;
    }
    BlockState torch_state = *block;
    torch_state.id = block->blockid == BlockID::powered_repeater ? BlockID::redstone_torch : BlockID::unlit_redstone_torch;
    torch_state.meta = 0;

    vertexCount += render_torch_with_angle(list, &torch_state, vertex_pos + torch_a, 0, 0);
    vertexCount += render_torch_with_angle(list, &torch_state, vertex_pos + torch_b, 0, 0);

    return vertexCount;
}
