#include "render.hpp"
#include <render/render_blocks.hpp>
#include <gertex/displaylist.hpp>
#include <registry/block_list.hpp>

#include <ported/Random.hpp>

#include <block/blocks.hpp>
#include <world/world.hpp>
#include <registry/vertex_types.hpp>

mutex_t render_mutex = LWP_MUTEX_NULL;

const GXColor sky_color = {0x88, 0xBB, 0xFF, 0xFF};

uint8_t *get_face_colors()
{
    static uint8_t face_colors[6 * 4 * 4]; // 6 faces, 4 ambient occlusion values, 4 color components each
    static bool init = false;
    if (!init)
    {
        init = true;
        float multipliers[] = {0.8f, 0.8f, 0.5f, 1.0f, 0.6f, 0.6f};
        uint8_t *elem = face_colors;
        for (int i = 0; i < 24; i++)
        {
            uint8_t face = (multipliers[i % 6] * (1.f - (0.21f * int(i / 6)))) * 255;
            *elem++ = face;
            *elem++ = face;
            *elem++ = face;
            *elem++ = 255;
        }
        GX_SetArray(GX_VA_CLR1, face_colors, 4 * sizeof(uint8_t));
    }
    return face_colors;
}

World *render_world = nullptr;

void set_render_world(World *world)
{
    render_world = world;
}

Camera &get_camera()
{
    static Camera camera = {
        90.0,                // Field of view
        1.0,                 // Aspect ratio
        gertex::CAMERA_NEAR, // Near clipping plane
        gertex::CAMERA_FAR   // Far clipping plane
    };
    return camera;
}

void update_textures()
{
    water_still_anim.update();
    lava_still_anim.update();

    static void *texture_buf = MEM_PHYSICAL_TO_K1(GX_GetTexObjData(&terrain_texture));
    static uint32_t texture_buflen = GX_GetTexBufferSize(GX_GetTexObjWidth(&terrain_texture), GX_GetTexObjHeight(&terrain_texture), GX_GetTexObjFmt(&terrain_texture), GX_FALSE, GX_FALSE);
    DCFlushRange(texture_buf, texture_buflen);
    GX_InvalidateTexAll();
}

void use_texture(GXTexObj &texture)
{
    GX_LoadTexObj(&texture, GX_TEXMAP0);
}

void smooth_light(const Vec3i &pos, uint8_t face_index, const Vec3i &vertex_off, BlockState *block, uint8_t &lighting, uint8_t &amb_occ)
{
    if (pos.y < 0 || pos.y > 255)
        return;
    Vec3i face = pos + face_offsets[face_index];
    uint8_t total = 1;
    BlockState *face_block = render_world ? render_world->get_block_at(face) : nullptr;
    if (!face_block)
        face_block = block;
    uint8_t block_light = face_block->block_light;
    uint8_t sky_light = face_block->sky_light;

    Vec3i vertex_offA(0, 0, 0);
    Vec3i vertex_offB(0, 0, 0);

    switch (face_index)
    {
    case FACE_NX:
    case FACE_PX:
    {
        vertex_offA = Vec3i(0, vertex_off.y, 0);
        vertex_offB = Vec3i(0, 0, vertex_off.z);
        break;
    }
    case FACE_NY:
    case FACE_PY:
    {
        vertex_offA = Vec3i(vertex_off.x, 0, 0);
        vertex_offB = Vec3i(0, 0, vertex_off.z);
        break;
    }
    case FACE_NZ:
    case FACE_PZ:
    {
        vertex_offA = Vec3i(vertex_off.x, 0, 0);
        vertex_offB = Vec3i(0, vertex_off.y, 0);
        break;
    }
    break;
    default:
        break;
    }
    BlockState *blockA = render_world ? render_world->get_block_at(face + vertex_offA) : nullptr;
    BlockState *blockB = render_world ? render_world->get_block_at(face + vertex_offB) : nullptr;
    if (blockA)
    {
        if (properties(blockA->id).m_opacity == 15)
        {
            amb_occ += 6;
        }
        else
        {
            total++;
            block_light += blockA->block_light;
            sky_light += blockA->sky_light;
        }
    }
    if (blockB)
    {
        if (properties(blockB->id).m_opacity == 15)
        {
            amb_occ += 6;
        }
        else
        {
            total++;
            block_light += blockB->block_light;
            sky_light += blockB->sky_light;
        }
    }
    BlockState *blockC = render_world ? render_world->get_block_at(face + vertex_off) : nullptr;
    if (blockC)
    {
        if (properties(blockC->id).m_opacity == 15)
        {
            if (amb_occ < 12)
                amb_occ += 6;
            else
                amb_occ = 18;
        }
        else
        {
            total++;
            block_light += blockC->block_light;
            sky_light += blockC->sky_light;
        }
    }
    if (total > 1)
        lighting = (block_light / total) | ((sky_light / total) << 4);
}
const Vec3i cube_vertex_offsets[6][4] = {
    {
        // FACE_NX
        Vec3i{0, -1, -1},
        Vec3i{0, 1, -1},
        Vec3i{0, 1, 1},
        Vec3i{0, -1, 1},
    },
    {
        // FACE_PX
        Vec3i{0, -1, 1},
        Vec3i{0, 1, 1},
        Vec3i{0, 1, -1},
        Vec3i{0, -1, -1},
    },
    {
        // FACE_NY
        Vec3i{-1, 0, -1},
        Vec3i{-1, 0, 1},
        Vec3i{1, 0, 1},
        Vec3i{1, 0, -1},
    },
    {
        // FACE_PY
        Vec3i{1, 0, -1},
        Vec3i{1, 0, 1},
        Vec3i{-1, 0, 1},
        Vec3i{-1, 0, -1},
    },
    {
        // FACE_NZ
        Vec3i{1, -1, 0},
        Vec3i{1, 1, 0},
        Vec3i{-1, 1, 0},
        Vec3i{-1, -1, 0},
    },
    {
        // FACE_PZ
        Vec3i{-1, -1, 0},
        Vec3i{-1, 1, 0},
        Vec3i{1, 1, 0},
        Vec3i{1, -1, 0},
    },
};

const Vec3i cube_vertices16[6][4] = {
    {
        // FACE_NX
        Vec3i{-16, -16, -16},
        Vec3i{-16, 16, -16},
        Vec3i{-16, 16, 16},
        Vec3i{-16, -16, 16},
    },
    {
        // FACE_PX
        Vec3i{16, -16, 16},
        Vec3i{16, 16, 16},
        Vec3i{16, 16, -16},
        Vec3i{16, -16, -16},
    },
    {
        // FACE_NY
        Vec3i{-16, -16, -16},
        Vec3i{-16, -16, 16},
        Vec3i{16, -16, 16},
        Vec3i{16, -16, -16},
    },
    {
        // FACE_PY
        Vec3i{16, 16, -16},
        Vec3i{16, 16, 16},
        Vec3i{-16, 16, 16},
        Vec3i{-16, 16, -16},
    },
    {
        // FACE_NZ
        Vec3i{16, -16, -16},
        Vec3i{16, 16, -16},
        Vec3i{-16, 16, -16},
        Vec3i{-16, -16, -16},
    },
    {
        // FACE_PZ
        Vec3i{-16, -16, 16},
        Vec3i{-16, 16, 16},
        Vec3i{16, 16, 16},
        Vec3i{16, -16, 16},
    },
};

const Vec3i cube_vertices[6][4] = {
    {
        // FACE_NX
        Vec3i{-1, -1, -1},
        Vec3i{-1, 1, -1},
        Vec3i{-1, 1, 1},
        Vec3i{-1, -1, 1},
    },
    {
        // FACE_PX
        Vec3i{1, -1, 1},
        Vec3i{1, 1, 1},
        Vec3i{1, 1, -1},
        Vec3i{1, -1, -1},
    },
    {
        // FACE_NY
        Vec3i{-1, -1, -1},
        Vec3i{-1, -1, 1},
        Vec3i{1, -1, 1},
        Vec3i{1, -1, -1},
    },
    {
        // FACE_PY
        Vec3i{1, 1, -1},
        Vec3i{1, 1, 1},
        Vec3i{-1, 1, 1},
        Vec3i{-1, 1, -1},
    },
    {
        // FACE_NZ
        Vec3i{1, -1, -1},
        Vec3i{1, 1, -1},
        Vec3i{-1, 1, -1},
        Vec3i{-1, -1, -1},
    },
    {
        // FACE_PZ
        Vec3i{-1, -1, 1},
        Vec3i{-1, 1, 1},
        Vec3i{1, 1, 1},
        Vec3i{1, -1, 1},
    },
};

Vec3i vertical_add(const Vec3i &a, uint8_t b)
{
    // Multiply a vector by a vertical factor
    // This is used to scale the vertices for rendering side faces
    return Vec3i(a.x * 16, a.y - 17 + b * 2, a.z * 16);
}

inline uint8_t get_face_light_index(Vec3i pos, uint8_t face, BlockState *default_block = nullptr)
{
    Vec3i other = pos + face_offsets[face];
    BlockState *other_block = render_world ? render_world->get_block_at(other) : nullptr;
    if (!other_block)
    {
        if (default_block)
            return default_block->light;
        return 255;
    }
    return other_block->light;
}

void get_face_colored(Vec3i pos, uint8_t face, uint32_t texture_index, BlockState *block, uint8_t min_y, uint8_t max_y, ShortLitColored *out_vertices, uint8_t *out_lighting, uint8_t *out_ao)
{
    Vec3i vertex_pos((pos.x & 0xF) << BASE3D_POS_FRAC_BITS, (pos.y & 0xF) << BASE3D_POS_FRAC_BITS, (pos.z & 0xF) << BASE3D_POS_FRAC_BITS);
    uint8_t light_val = get_face_light_index(pos, face, block);
    uint8_t ao[4] = {0, 0, 0, 0};
    uint8_t ao_no_op[4] = {0, 0, 0, 0};
    uint8_t lighting[4] = {light_val, light_val, light_val, light_val};
    ShortLitColored vertices[4];
    uint8_t index = 0;
#define SMOOTH(ao_tgt)                                 \
    if (render_world && render_world->smooth_lighting) \
    smooth_light(pos, face, cube_vertex_offsets[face][index], block, lighting[index], ao_tgt[index])
    if ((face & ~1) != FACE_NY)
    {
        // Side faces
        uint8_t max_y_orig = max_y;
        min_y = (min_y & 0xF) ? min_y : 0;
        max_y = (max_y & 0xF) ? max_y : 0;
        uint8_t *ao_min_target = min_y ? ao_no_op : ao;
        uint8_t *ao_max_target = max_y ? ao_no_op : ao;
        Vec3i v_pos;

        SMOOTH(ao_min_target);
        v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
        vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index) - min_y * TEXTURE_PIXEL_SIZE)};
        index++;
        SMOOTH(ao_max_target);
        v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
        vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index) - max_y_orig * TEXTURE_PIXEL_SIZE)};
        index++;
        SMOOTH(ao_max_target);
        v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
        vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index) - max_y_orig * TEXTURE_PIXEL_SIZE)};
        index++;
        SMOOTH(ao_min_target);
        v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
        vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index) - min_y * TEXTURE_PIXEL_SIZE)};
    }
    else
    {
        // Top and bottom faces
        min_y = (min_y & 0xF) ? min_y : 0;
        max_y = (max_y & 0xF) ? max_y : 0;
        uint8_t *ao_target = ao;
        if ((min_y && face == FACE_NY) || (max_y && face == FACE_PY))
            ao_target = ao_no_op;
        Vec3i v_pos;

        if (face == FACE_NY)
        {
            SMOOTH(ao_target);
            v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))};
        }
        else
        {
            SMOOTH(ao_target);
            v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))};
        }
    }
#undef SMOOTH
    if (out_vertices)
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            out_vertices[i] = vertices[i];
        }
    }
    if (out_lighting)
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            out_lighting[i] = lighting[i];
        }
    }
    if (out_ao)
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            out_ao[i] = ao[i];
        }
    }
}

void get_face(Vec3i pos, uint8_t face, uint32_t texture_index, BlockState *block, uint8_t min_y, uint8_t max_y, ShortLitIndexed *out_vertices, uint8_t *out_lighting, uint8_t *out_ao)
{
    Vec3i vertex_pos((pos.x & 0xF) << BASE3D_POS_FRAC_BITS, (pos.y & 0xF) << BASE3D_POS_FRAC_BITS, (pos.z & 0xF) << BASE3D_POS_FRAC_BITS);
    uint8_t light_val = get_face_light_index(pos, face, block);
    uint8_t ao[4] = {0, 0, 0, 0};
    uint8_t ao_no_op[4] = {0, 0, 0, 0};
    uint8_t lighting[4] = {light_val, light_val, light_val, light_val};
    ShortLitIndexed vertices[4];
    uint8_t index = 0;
#define SMOOTH(ao_tgt)                                 \
    if (render_world && render_world->smooth_lighting) \
    smooth_light(pos, face, cube_vertex_offsets[face][index], block, lighting[index], ao_tgt[index])
    if ((face & ~1) != FACE_NY)
    {
        // Side faces
        uint8_t max_y_orig = max_y;
        min_y = (min_y & 0xF) ? min_y : 0;
        max_y = (max_y & 0xF) ? max_y : 0;
        uint8_t *ao_min_target = min_y ? ao_no_op : ao;
        uint8_t *ao_max_target = max_y ? ao_no_op : ao;
        Vec3i v_pos;

        SMOOTH(ao_min_target);
        v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
        vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index) - min_y * TEXTURE_PIXEL_SIZE)};
        index++;
        SMOOTH(ao_max_target);
        v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
        vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index) - max_y_orig * TEXTURE_PIXEL_SIZE)};
        index++;
        SMOOTH(ao_max_target);
        v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
        vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index) - max_y_orig * TEXTURE_PIXEL_SIZE)};
        index++;
        SMOOTH(ao_min_target);
        v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
        vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index) - min_y * TEXTURE_PIXEL_SIZE)};
    }
    else
    {
        // Top and bottom faces
        min_y = (min_y & 0xF) ? min_y : 0;
        max_y = (max_y & 0xF) ? max_y : 0;
        uint8_t *ao_target = ao;
        if ((min_y && face == FACE_NY) || (max_y && face == FACE_PY))
            ao_target = ao_no_op;
        Vec3i v_pos;

        if (face == FACE_NY)
        {
            SMOOTH(ao_target);
            v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (min_y ? vertical_add(cube_vertices[face][index], min_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))};
        }
        else
        {
            SMOOTH(ao_target);
            v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_PY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_NX(texture_index)), .v = float(TEXTURE_NY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_NY(texture_index))};
            index++;
            SMOOTH(ao_target);
            v_pos = vertex_pos + (max_y ? vertical_add(cube_vertices[face][index], max_y) : cube_vertices16[face][index]);
            vertices[index] = {.x = int16_t(v_pos.x), .y = int16_t(v_pos.y), .z = int16_t(v_pos.z), .u = float(TEXTURE_PX(texture_index)), .v = float(TEXTURE_PY(texture_index))};
        }
    }
#undef SMOOTH
    if (out_vertices)
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            out_vertices[i] = vertices[i];
        }
    }
    if (out_lighting)
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            out_lighting[i] = lighting[i];
        }
    }
    if (out_ao)
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            out_ao[i] = ao[i];
        }
    }
}

int render_face(gertex::DisplayList<ShortLitIndexed> *list, Vec3i pos, uint8_t face, uint32_t texture_index, BlockState *block, uint8_t min_y, uint8_t max_y)
{
    uint8_t ao[4] = {0, 0, 0, 0};
    uint8_t lighting[4] = {0, 0, 0, 0};
    ShortLitIndexed vertices[4];
    uint8_t index = 0;
    get_face(pos, face, texture_index, block, min_y, max_y, vertices, lighting, ao);
    if (texture_index >= 240 && texture_index < 250)
    {
        // Force full brightness for breaking block override
        lighting[0] = lighting[1] = lighting[2] = lighting[3] = 255;
        // Reset ambient occlusion
        ao[0] = ao[1] = ao[2] = ao[3] = 0;
        // Set the face to the top face
        face = FACE_PY;
    }
    index = (ao[0] + ao[3] > ao[1] + ao[2]);
    for (int i = 0; i < 4; i++)
    {
        vertices[i].l = lighting[i];
        vertices[i].i = face + ao[i];
    }
    list->put(vertices[index]);
    index = (index + 1) & 3;
    list->put(vertices[index]);
    index = (index + 1) & 3;
    list->put(vertices[index]);
    index = (index + 1) & 3;
    list->put(vertices[index]);
    return 4;
}

int render_back_face(gertex::DisplayList<ShortLitIndexed> *list, Vec3i pos, uint8_t face, uint32_t texture_index, BlockState *block, uint8_t min_y, uint8_t max_y)
{
    uint8_t ao[4] = {0, 0, 0, 0};
    uint8_t lighting[4] = {0, 0, 0, 0};
    ShortLitIndexed vertices[4];
    uint8_t index = 0;
    get_face(pos, face, texture_index, block, min_y, max_y, vertices, lighting, ao);
    if (texture_index >= 240 && texture_index < 250)
    {
        // Force full brightness for breaking block override
        lighting[0] = lighting[1] = lighting[2] = lighting[3] = 255;
        // Reset ambient occlusion
        ao[0] = ao[1] = ao[2] = ao[3] = 0;
        // Set the face to the top face
        face = FACE_PY;
    }
    // Reverse the order of vertices for back face rendering (3 - index)
    index = (ao[0] + ao[3] > ao[1] + ao[2]);
    for (int i = 0; i < 4; i++)
    {
        vertices[i].l = lighting[i];
        vertices[i].i = face + ao[i];
    }
    list->put(vertices[3 - index]);
    index = (index + 1) & 3;
    list->put(vertices[3 - index]);
    index = (index + 1) & 3;
    list->put(vertices[3 - index]);
    index = (index + 1) & 3;
    list->put(vertices[3 - index]);
    return 4;
}

void render_single_block_at(BlockState &selected_block, const Vec3i &pos, uint8_t frac_bits)
{
    gertex::GXState state = gertex::get_state();
    gertex::set_pos_precision(GX_S16, frac_bits);
    gertex::set_color_format(1, GX_INDEX8);

    gertex::DisplayList<ShortLitIndexed> list;
    list.begin(GX_QUADS, 128);
    block_list[selected_block.id]->render(&list, &selected_block, pos);
    list.execute();

    gertex::set_state(state);
}

void render_single_block(BlockState &selected_block)
{
    render_single_block_at(selected_block, Vec3i(0, -16, 0), BASE3D_POS_FRAC_BITS);
}

void render_block_as_item(BlockState &selected_block)
{
    render_single_block_at(selected_block, Vec3i(0, -16, 0), 0);
}

void render_single_item(uint32_t texture_index, bool transparency, uint8_t light)
{
    gertex::DisplayList<ShortLitIndexed> displist;
    displist.begin(GX_QUADS, 4);
    displist.put(ShortLitIndexed{.x = +16, .y = -16, .z = 0, .l = light, .i = FACE_PY, .u = TEXTURE_PX(texture_index), .v = TEXTURE_NY(texture_index)});
    displist.put(ShortLitIndexed{.x = +16, .y = +16, .z = 0, .l = light, .i = FACE_PY, .u = TEXTURE_PX(texture_index), .v = TEXTURE_PY(texture_index)});
    displist.put(ShortLitIndexed{.x = -16, .y = +16, .z = 0, .l = light, .i = FACE_PY, .u = TEXTURE_NX(texture_index), .v = TEXTURE_PY(texture_index)});
    displist.put(ShortLitIndexed{.x = -16, .y = -16, .z = 0, .l = light, .i = FACE_PY, .u = TEXTURE_NX(texture_index), .v = TEXTURE_NY(texture_index)});
    displist.execute();
}

void render_item_pixel(uint32_t texture_index, uint8_t x, uint8_t y, bool x_next, bool y_next, uint8_t light)
{
    gertex::DisplayList<ShortLitIndexed> displist;
    int x1 = 16 - int(x << 1);
    int y1 = int(y << 1) - 16;
    int x0 = x1 - 2;
    int y0 = y1 + 2;

    int z0 = -20;
    int z1 = -16;

    float u1 = TEXTURE_X(texture_index) + x * TEXTURE_PIXEL_SIZE;
    float v1 = TEXTURE_Y(texture_index) + y * TEXTURE_PIXEL_SIZE;
    float u0 = u1 + TEXTURE_PIXEL_SIZE;
    float v0 = v1 + TEXTURE_PIXEL_SIZE;
    // Render the selected pixel.

    displist.begin(GX_QUADS, (1 + x_next + y_next) << 2);
    displist.put(ShortLitIndexed{.x = x0, .y = y1, .z = z1, .l = light, .i = FACE_PX, .u = u0, .v = v0});
    displist.put(ShortLitIndexed{.x = x0, .y = y0, .z = z1, .l = light, .i = FACE_PX, .u = u0, .v = v1});
    displist.put(ShortLitIndexed{.x = x1, .y = y0, .z = z1, .l = light, .i = FACE_PX, .u = u1, .v = v1});
    displist.put(ShortLitIndexed{.x = x1, .y = y1, .z = z1, .l = light, .i = FACE_PX, .u = u1, .v = v0});

    if (x_next)
    {
        // Render the selected pixel.
        displist.put(ShortLitIndexed{.x = x0, .y = y1, .z = z0, .l = light, .i = FACE_PY, .u = u0, .v = v0});
        displist.put(ShortLitIndexed{.x = x0, .y = y0, .z = z0, .l = light, .i = FACE_PY, .u = u0, .v = v1});
        displist.put(ShortLitIndexed{.x = x0, .y = y0, .z = z1, .l = light, .i = FACE_PY, .u = u1, .v = v1});
        displist.put(ShortLitIndexed{.x = x0, .y = y1, .z = z1, .l = light, .i = FACE_PY, .u = u1, .v = v0});
    }
    if (y_next)
    {
        displist.put(ShortLitIndexed{.x = x0, .y = y1, .z = z0, .l = light, .i = FACE_PY, .u = u0, .v = v0});
        displist.put(ShortLitIndexed{.x = x0, .y = y1, .z = z1, .l = light, .i = FACE_PY, .u = u0, .v = v1});
        displist.put(ShortLitIndexed{.x = x1, .y = y1, .z = z1, .l = light, .i = FACE_PY, .u = u1, .v = v1});
        displist.put(ShortLitIndexed{.x = x1, .y = y1, .z = z0, .l = light, .i = FACE_PY, .u = u1, .v = v0});
    }
    displist.execute();
}

// Assuming a right-handed coordinate system and that the angles are in degrees. X = pitch, Y = yaw
Vec3f angles_to_vector(float x, float y)
{
    Vec3f result;
    float x_rad = M_DTOR * x;
    float y_rad = M_DTOR * y;
    result.x = -std::cos(x_rad) * std::sin(y_rad);
    result.y = std::sin(x_rad);
    result.z = -std::cos(x_rad) * std::cos(y_rad);
    return result;
}

// Assuming a right-handed coordinate system and that the angles are in degrees. X = pitch, Y = yaw
Vec3f vector_to_angles(const Vec3f &vec)
{
    Vec3f result;
    result.x = std::asin(-vec.y);
    result.y = std::atan2(vec.x, vec.z);

    // Convert to degrees
    result.x /= M_DTOR;
    result.y /= M_DTOR;

    return result;
}

bool is_cube_visible(const Frustum &frustum, const Vec3f &center, float size)
{
    vfloat_t r = (size * 0.5f) * M_SQRT3; // Radius of the cube's bounding sphere

    for (int i = 0; i < 6; ++i)
    {
        const Plane &plane = frustum.planes[i];
        vfloat_t dist = plane.direction.x * center.x +
                        plane.direction.y * center.y +
                        plane.direction.z * center.z +
                        plane.distance;

        if (dist > r)
            return false; // Completely outside
    }

    return true; // At least partially visible
}

gertex::GXProjMatrix create_offset_perspective(const gertex::GXView &view, float x_pixel, float y_pixel)
{
    gertex::GXProjMatrix projection;

    float aspect = view.width / (view.aspect_correction * view.height);

    float top = tanf(view.fov * M_PI / 360.0f) * view.near;
    float bottom = -top;
    float right = top * aspect;
    float left = -right;

    // pixel -> normalized device coords
    float ndcX = (2.0f * x_pixel / view.width) - 1.0f;
    float ndcY = 1.0f - (2.0f * y_pixel / view.height);

    // shift projection center
    float shiftX = -ndcX * right;
    float shiftY = -ndcY * top;

    left += shiftX;
    right += shiftX;
    top += shiftY;
    bottom += shiftY;

    guFrustum(projection.mtx, top, bottom, left, right, view.near, view.far);

    return projection;
}

void draw_particles(Camera &camera, Particle *particles, int count)
{
    gertex::GXState state = gertex::get_state();

    // Use floats for vertex positions
    gertex::set_pos_precision(GX_F32, 0);

    // Prepare transform
    Mtx pos_mtx;
    Mtx rot_mtx;
    Mtx rot_y;
    guVector rot_vec = camera.transform.get_rotation();
    guMtxRotDeg(rot_mtx, 'x', rot_vec.x);
    guMtxRotDeg(rot_y, 'y', rot_vec.y);
    guMtxConcat(rot_y, rot_mtx, rot_mtx);
    guMtxApplyTrans(rot_mtx, pos_mtx, -0.5f, -0.5f, 0);
    FloatLitIndexed vertices_ind[4];
    FloatLitColored vertices_clr[4];

    // Bake vertex properties
    for (int i = 0; i < 4; i++)
    {
        const int x = (i >> 1);
        const int y = (i ^ x) & 1;
        guVector vertex = {float(x), float(y), 0};
        guVecMultiply(pos_mtx, &vertex, &vertex);

        const float u = (x << 2) * TEXTURE_PIXEL_SIZE;
        const float v = ((!y) << 2) * TEXTURE_PIXEL_SIZE;

        vertices_ind[i] = {.x = vertex.x, .y = vertex.y, .z = vertex.z, .u = u, .v = v};

        vertices_clr[i] = {.x = vertex.x, .y = vertex.y, .z = vertex.z, .u = u, .v = v};
    }

    gertex::DisplayList<FloatLitIndexed> displist_blocks;
    gertex::DisplayList<FloatLitIndexed> displist_particles;
    gertex::DisplayList<FloatLitColored> displist_colors;
    displist_blocks.begin(GX_QUADS, count << 2);
    displist_particles.begin(GX_QUADS, count << 2);
    displist_colors.begin(GX_QUADS, count << 2);

    // Draw particles
    for (int i = 0; i < count; i++)
    {
        Particle &particle = particles[i];
        if (particle.life_time)
        {
            float scale = (particle.size / 64.f);

            switch (particle.type)
            {
            case PTYPE_BLOCK_BREAK:
                for (int j = 0; j < 4; j++)
                {
                    const FloatLitIndexed &vertex = vertices_ind[j];
                    displist_blocks.put({
                        .x = vertex.x * scale + particle.position.x,
                        .y = vertex.y * scale + particle.position.y,
                        .z = vertex.z * scale + particle.position.z,
                        .l = particle.brightness,
                        .i = FACE_PY,
                        .u = vertex.u + particle.u * TEXTURE_PIXEL_SIZE,
                        .v = vertex.v + particle.v * TEXTURE_PIXEL_SIZE,
                    });
                }
                break;

            case PTYPE_TINY_SMOKE:
                for (int j = 0; j < 4; j++)
                {
                    const int x = (i >> 1);
                    const int y = (i ^ x) & 1;

                    const FloatLitColored &vertex = vertices_clr[j];
                    displist_colors.put({
                        .x = vertex.x * scale + particle.position.x,
                        .y = vertex.y * scale + particle.position.y,
                        .z = vertex.z * scale + particle.position.z,
                        .l = particle.brightness,
                        .r = particle.r,
                        .g = particle.g,
                        .b = particle.b,
                        .a = particle.a,
                        .u = ((x << 4) + (int(particle.life_time * 16.0f / float(particle.max_life_time)) << 4)) * TEXTURE_PIXEL_SIZE,
                        .v = (y << 4) * TEXTURE_PIXEL_SIZE,
                    });
                }
                break;
            case PTYPE_GENERIC:
                for (int j = 0; j < 4; j++)
                {
                    const FloatLitIndexed &vertex = vertices_ind[j];

                    displist_particles.put({
                        .x = vertex.x * scale + particle.position.x,
                        .y = vertex.y * scale + particle.position.y,
                        .z = vertex.z * scale + particle.position.z,
                        .l = particle.brightness,
                        .i = FACE_PY,
                        .u = vertex.u * 4 + particle.u * TEXTURE_PIXEL_SIZE,
                        .v = vertex.v * 4 + particle.v * TEXTURE_PIXEL_SIZE,
                    });
                }
                break;
            default:
                break;
            }
        }
    }

    // Enable indexed colors
    gertex::set_color_format(1, GX_INDEX8);

    use_texture(terrain_texture);
    displist_blocks.execute();

    use_texture(particles_texture);
    displist_particles.execute();

    // Enable direct colors
    gertex::set_color_format(1, GX_DIRECT);
    displist_colors.execute();

    gertex::set_state(state);
}

Vec3f cross(const Vec3f &a, const Vec3f &b)
{
    return Vec3f(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x);
}

Vec3f rotate_vector(const Vec3f &v, const Vec3f &rot_deg)
{
    float rx = rot_deg.x * (M_DTOR);
    float ry = rot_deg.y * (M_DTOR);
    float rz = rot_deg.z * (M_DTOR);

    Vec3f res = v;

    // Rotate around Z
    res = Vec3f(
        res.x * cos(rz) - res.y * sin(rz),
        res.x * sin(rz) + res.y * cos(rz),
        res.z);

    // Rotate around X
    res = Vec3f(
        res.x,
        res.y * cos(rx) - res.z * sin(rx),
        res.y * sin(rx) + res.z * cos(rx));

    // Rotate around Y
    res = Vec3f(
        res.x * cos(ry) + res.z * sin(ry),
        res.y,
        -res.x * sin(ry) + res.z * cos(ry));

    return res;
}

void draw_frustum(const Camera &cam)
{
    use_texture(white_texture);
    float nearH = tan(cam.fov * 0.5f * M_DTOR) * cam.near;
    float nearW = nearH * cam.aspect;
    float farH = tan(cam.fov * 0.5f * M_DTOR) * cam.far;
    float farW = farH * cam.aspect;

    // Camera orientation vectors
    Vec3f forward = rotate_vector(Vec3f(0, 0, -1), cam.transform.get_rotation());
    Vec3f up = rotate_vector(Vec3f(0, 1, 0), cam.transform.get_rotation());
    Vec3f right = cross(forward, up).normalize();

    Vec3f camPos = cam.transform.get_position();

    Vec3f nearCenter = camPos + forward * cam.near;
    Vec3f farCenter = camPos + forward * cam.far;

    // 8 corners of the frustum
    Vec3f ntl = nearCenter + up * nearH - right * nearW;
    Vec3f ntr = nearCenter + up * nearH + right * nearW;
    Vec3f nbl = nearCenter - up * nearH - right * nearW;
    Vec3f nbr = nearCenter - up * nearH + right * nearW;

    Vec3f ftl = farCenter + up * farH - right * farW;
    Vec3f ftr = farCenter + up * farH + right * farW;
    Vec3f fbl = farCenter - up * farH - right * farW;
    Vec3f fbr = farCenter - up * farH + right * farW;

    // Draw each frustum face using GX

    // Use floats for vertex positions
    gertex::set_pos_precision(GX_F32, 0);

    auto draw_quad = [](Vec3f a, Vec3f b, Vec3f c, Vec3f d, uint8_t r, uint8_t g, uint8_t bcol)
    {
        gertex::DisplayList<FloatLitColored> displist;
        displist.begin(GX_QUADS, 4);
        displist.put(FloatLitColored{.x = d.x, .y = d.y, .z = d.z, .l = FACE_PY, .r = r, .g = g, .b = bcol, .a = 127, .u = 0, .v = 1});
        displist.put(FloatLitColored{.x = c.x, .y = c.y, .z = c.z, .l = FACE_PY, .r = r, .g = g, .b = bcol, .a = 127, .u = 1, .v = 1});
        displist.put(FloatLitColored{.x = b.x, .y = b.y, .z = b.z, .l = FACE_PY, .r = r, .g = g, .b = bcol, .a = 127, .u = 1, .v = 0});
        displist.put(FloatLitColored{.x = a.x, .y = a.y, .z = a.z, .l = FACE_PY, .r = r, .g = g, .b = bcol, .a = 127, .u = 0, .v = 0});
        displist.execute();
    };

    // Near plane - RED
    draw_quad(nbl, nbr, ntr, ntl, 255, 0, 0);
    // Far plane - GREEN
    draw_quad(fbr, fbl, ftl, ftr, 0, 255, 0);
    // Left plane - BLUE
    draw_quad(fbl, nbl, ntl, ftl, 0, 0, 255);
    // Right plane - YELLOW
    draw_quad(nbr, fbr, ftr, ntr, 255, 255, 0);
    // Top plane - CYAN
    draw_quad(ntl, ntr, ftr, ftl, 0, 255, 255);
    // Bottom plane - MAGENTA
    draw_quad(fbl, fbr, nbr, nbl, 255, 0, 255);
}

// Returns normalized normal and signed plane distance
Plane make_plane(const Vec3f &a, const Vec3f &b, const Vec3f &c)
{
    Vec3f ab = b - a;
    Vec3f ac = c - a;
    Vec3f normal = cross(ab, ac).normalize();
    float distance = -(normal.x * a.x + normal.y * a.y + normal.z * a.z);
    return {normal, distance};
}

void build_frustum(const Camera &cam, Frustum &frustum)
{
    float nearH = tan(cam.fov * 0.5f * M_DTOR) * cam.near;
    float nearW = nearH * cam.aspect;
    float farH = tan(cam.fov * 0.5f * M_DTOR) * cam.far;
    float farW = farH * cam.aspect;

    Vec3f forward = rotate_vector(Vec3f(0, 0, -1), cam.transform.get_rotation());
    Vec3f up = rotate_vector(Vec3f(0, 1, 0), cam.transform.get_rotation());
    Vec3f right = cross(forward, up).normalize();

    Vec3f camPos = cam.transform.get_position();
    Vec3f nearCenter = camPos + forward * cam.near;
    Vec3f farCenter = camPos + forward * cam.far;

    Vec3f ntl = nearCenter + up * nearH - right * nearW;
    Vec3f ntr = nearCenter + up * nearH + right * nearW;
    Vec3f nbl = nearCenter - up * nearH - right * nearW;
    Vec3f nbr = nearCenter - up * nearH + right * nearW;

    Vec3f ftl = farCenter + up * farH - right * farW;
    Vec3f ftr = farCenter + up * farH + right * farW;
    Vec3f fbl = farCenter - up * farH - right * farW;
    Vec3f fbr = farCenter - up * farH + right * farW;

    // Define planes using counter-clockwise winding to keep normals facing *inward*
    frustum.planes[0] = make_plane(nbl, nbr, ntr); // Near
    frustum.planes[1] = make_plane(fbr, fbl, ftl); // Far
    frustum.planes[2] = make_plane(fbl, nbl, ntl); // Left
    frustum.planes[3] = make_plane(nbr, fbr, ftr); // Right
    frustum.planes[4] = make_plane(ntl, ntr, ftr); // Top
    frustum.planes[5] = make_plane(fbl, fbr, nbr); // Bottom
}

void draw_stars()
{
    static bool generated = false;
    static std::vector<Vec3f> vertices;
    if (!generated)
    {
        vertices.resize(6000); // 1500 quads
        javaport::Random rng(10842);
        size_t index = 0;
        for (size_t i = 0; i < 1500; i++)
        {
            double dirX = (double)(rng.nextFloat() * 2.0F - 1.0F);
            double dirY = (double)(rng.nextFloat() * 2.0F - 1.0F);
            double dirZ = (double)(rng.nextFloat() * 2.0F - 1.0F);
            double size = (double)(0.25F + rng.nextFloat() * 0.25F);
            double sqrMagnitude = dirX * dirX + dirY * dirY + dirZ * dirZ;
            if (sqrMagnitude < 1.0 && sqrMagnitude > 0.01)
            {
                sqrMagnitude = Q_rsqrt_d(sqrMagnitude);
                dirX *= sqrMagnitude;
                dirY *= sqrMagnitude;
                dirZ *= sqrMagnitude;
                double xDist = dirX * 100.0;
                double yDist = dirY * 100.0;
                double zDist = dirZ * 100.0;
                double pitch = std::atan2(dirX, dirZ);
                double sinPitch = std::sin(pitch);
                double cosPitch = std::cos(pitch);
                double yaw = std::atan2(Q_sqrt_d(dirX * dirX + dirZ * dirZ), dirY);
                double sinYaw = std::sin(yaw);
                double cosYaw = std::cos(yaw);
                double roll = rng.nextDouble() * M_TWOPI;
                double sinRoll = std::sin(roll);
                double cosRoll = std::cos(roll);

                for (int vertIndex = 0; vertIndex < 4; ++vertIndex)
                {
                    double x = (double)((vertIndex & 2) - 1) * size;
                    double z = (double)(((vertIndex + 1) & 2) - 1) * size;
                    double rotatedX = x * cosRoll - z * sinRoll;
                    double rotatedZ = z * cosRoll + x * sinRoll;
                    double vertY = rotatedX * sinYaw;
                    double rotatedY = -rotatedX * cosYaw;
                    double vertX = rotatedY * sinPitch - rotatedZ * cosPitch;
                    double vertZ = rotatedZ * sinPitch + rotatedY * cosPitch;
                    vertices[index++] = Vec3f(xDist + vertX, yDist + vertY, zDist + vertZ);
                }
            }
        }
        // Resize the vector to the actual number of vertices generated
        vertices.resize(index);
        generated = true;
    }
    uint8_t brightness_level = (get_star_brightness() * 255);
    if (brightness_level > 0)
    {
        gertex::DisplayList<FloatLitColored> displist;
        displist.begin(GX_QUADS, vertices.size());

        for (int i = vertices.size(); i-- > 0;)
            displist.put(FloatLitColored{.x = vertices[i].x, .y = vertices[i].y, .z = vertices[i].z, .l = 255, .r = brightness_level, .g = brightness_level, .b = brightness_level, .a = brightness_level, .u = 0, .v = 0});
        displist.execute();
    }
}

float get_celestial_angle()
{
    int daytime_ticks = (render_world->time_of_day % 24000);
    float normalized_daytime = ((float)daytime_ticks + render_world->partial_ticks) / 24000.0F - 0.25F;
    if (normalized_daytime < 0.0F)
    {
        ++normalized_daytime;
    }

    if (normalized_daytime > 1.0F)
    {
        --normalized_daytime;
    }

    float tmp_daytime = normalized_daytime;
    normalized_daytime = 1.0F - (float)((std::cos((double)normalized_daytime * M_PI) + 1.0) / 2.0);
    normalized_daytime = tmp_daytime + (normalized_daytime - tmp_daytime) / 3.0F;
    return normalized_daytime;
}
float get_star_brightness()
{
    float brightness = 1.0F - (std::cos(get_celestial_angle() * M_TWOPI) * 2.0F + 0.75F);
    if (brightness < 0.0F)
    {
        brightness = 0.0F;
    }

    if (brightness > 1.0F)
    {
        brightness = 1.0F;
    }

    return brightness * brightness * 0.5F;
}
float get_sky_multiplier()
{
    float multiplier = std::cos(get_celestial_angle() * M_TWOPI) * 2.0F + 0.5F;
    if (multiplier < 0.0F)
    {
        multiplier = 0.0F;
    }

    if (multiplier > 1.0F)
    {
        multiplier = 1.0F;
    }
    return multiplier;
}
GXColor get_sky_color(bool cave_darkness)
{
    if (render_world && render_world->hell)
        return GXColor{0x20, 0, 0, 0xFF};

    Camera &camera = get_camera();
    Vec3f cam_pos = camera.transform.get_position();

    float elevation_brightness = std::pow(std::clamp((cam_pos.y) * 0.03125, 0.0, 1.0), 2.0);
    if (cam_pos.y < -500.0)
    {
        elevation_brightness = std::clamp((cam_pos.y + 500.0) / -250.0, 0.0, 1.0);
    }
    float sky_multiplier = get_sky_multiplier();
    float brightness = elevation_brightness * sky_multiplier;
    return GXColor{uint8_t(sky_color.r * brightness), uint8_t(sky_color.g * brightness), uint8_t(sky_color.b * brightness), 0xFF};
}

GXColor get_fog_color()
{
    if (render_world && render_world->hell)
        return GXColor{0x20, 0, 0, 0xFF};
    float sky_multiplier = get_sky_multiplier();
    return GXColor{uint8_t(0xC0 * sky_multiplier), uint8_t(0xD8 * sky_multiplier), uint8_t(0xFF * sky_multiplier), 0xFF};
}

float *get_sunrise_color()
{
    static float out_color[4] = {0.0F, 0.0F, 0.0F, 0.0F};

    float blendRange = 0.4F;

    // Map time of day to cosine curve over full day (0 to 1 -> 0 to 2π)
    float skyAngle = std::cos(get_celestial_angle() * M_PI * 2.0F);

    // Center the glow range at 0.0 (sunrise/sunset)
    float glowCenter = 0.0F;

    // Only compute glow when within blend range of the center
    if (skyAngle >= glowCenter - blendRange && skyAngle <= glowCenter + blendRange)
    {
        // Normalize [-blendRange, blendRange] to [0, 1]
        float fade = (skyAngle - glowCenter) / blendRange * 0.5F + 0.5F;

        // Alpha is a sin curve for smooth appearance, squared for extra fade
        float alpha = 1.0F - (1.0F - std::sin(fade * M_PI)) * 0.99F;
        alpha *= alpha;

        // RGB values are faded based on 'fade'
        float red = fade * 0.3F + 0.7F;          // Starts at 0.7, becomes more red as fade → 1
        float green = fade * fade * 0.7F + 0.2F; // Strong green component near mid-fade
        float blue = 0.2F;                       // Blue stays constant

        // Store and return as RGBA
        out_color[0] = red;
        out_color[1] = green;
        out_color[2] = blue;
        out_color[3] = alpha;
        return out_color;
    }
    else
    {
        // Not within sunrise/sunset range — no color
        return nullptr;
    }
}

GXColor get_lightmap_color(uint8_t light)
{
    return *(GXColor *)&light_map[uint32_t(light) << 2];
}

void draw_sunrise()
{
    float *sunrise_color = get_sunrise_color();
    if (!sunrise_color)
        return;

    // Convert the color to 8-bit values
    uint8_t r = uint8_t(sunrise_color[0] * 255);
    uint8_t g = uint8_t(sunrise_color[1] * 255);
    uint8_t b = uint8_t(sunrise_color[2] * 255);
    uint8_t a = uint8_t(sunrise_color[3] * 255);

    // Store the current state
    gertex::GXState state = gertex::get_state();

    gertex::set_blending(gertex::GXBlendMode::normal);

    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);

    use_texture(white_texture);

    float celestial_angle = get_celestial_angle();

    Camera &camera = get_camera();

    Transform transform;
    transform.set_position(camera.transform.get_position());
    transform.set_rotation({90.0f, celestial_angle > 0.5f ? 180.0f : 0.0f, 0.0f});

    gertex::use_matrix(camera.apply_transform(transform));

    /*
    transform_view(mtx, get_camera().position);
    */
    uint8_t quality = 16;
    float centerX = 0.0f;
    float centerY = 100.0f;
    float centerZ = 0.0f;

    gertex::DisplayList<FloatLitColored> displist;
    displist.begin(GX_TRIANGLEFAN, quality + 2);

    // Draw the center vertex
    displist.put(FloatLitColored{.x = centerX, .y = centerY, .z = centerZ, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = 0, .v = 0});

    // Draw the outer vertices
    for (int i = 0; i <= quality; ++i)
    {
        float v = (float)i * (float)M_PI * -2.0f / (float)quality;
        float sv = std::sin(v);
        float cv = std::cos(v);
        displist.put(FloatLitColored{.x = sv * 120.0f, .y = cv * 120.0f, .z = -cv * 40.0f * sunrise_color[3], .l = 255, .r = r, .g = g, .b = b, .a = 0, .u = 0, .v = 0});
    }
    displist.execute();

    gertex::set_state(state);
}

void draw_sky()
{
    if (!render_world)
        return;

    gertex::set_pos_precision(GX_F32, 0);
    gertex::set_color_format(0, GX_INDEX8);
    gertex::set_color_format(1, GX_DIRECT);

    // Disable fog
    gertex::use_fog(false);

    // Use additive blending
    gertex::set_blending(gertex::GXBlendMode::additive);
    GX_SetAlphaUpdate(GX_FALSE);
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);

    // Use solid color texture
    use_texture(white_texture);

    // Draw sunrise
    draw_sunrise();

    Camera &camera = get_camera();

    float sky_alpha = get_sky_multiplier();
    if (sky_alpha > 0.0f)
    {
        // Use default blend mode
        gertex::set_blending(gertex::GXBlendMode::normal);
        gertex::set_alpha_cutoff(0);

        Transform transform;
        transform.set_position(camera.transform.get_position());

        gertex::use_matrix(camera.apply_transform(transform));

        float sky_dist = FOG_DISTANCE * 2;
        GXColor sky_color = get_sky_color();

        // Approach 2: Draw XZ cylinder (without caps) with radius = sky_dist, with 16 faces

        gertex::DisplayList<FloatLitColored> displist;
        displist.begin(GX_TRIANGLES, 48);
        for (int i = 0; i < 16;)
        {
            float v1 = (float)i++ * (float)M_PI * 2.0f / 16.0f;
            float v2 = (float)i * (float)M_PI * 2.0f / 16.0f;
            float x1 = std::sin(v1) * sky_dist;
            float z1 = std::cos(v1) * sky_dist;
            float x2 = std::sin(v2) * sky_dist;
            float z2 = std::cos(v2) * sky_dist;
            displist.put(FloatLitColored{.x = x1, .y = 0, .z = z1, .l = 255, .r = sky_color.r, .g = sky_color.g, .b = sky_color.b, .a = 0, .u = 0, .v = 1});
            displist.put(FloatLitColored{.x = x2, .y = 0, .z = z2, .l = 255, .r = sky_color.r, .g = sky_color.g, .b = sky_color.b, .a = 0, .u = 1, .v = 1});
            displist.put(FloatLitColored{.x = 0, .y = 32, .z = 0, .l = 255, .r = sky_color.r, .g = sky_color.g, .b = sky_color.b, .a = uint8_t(sky_alpha * 255), .u = 1, .v = 0});
        }
        displist.execute();

        // Restore previous blend params
        gertex::set_blending(gertex::GXBlendMode::additive);
        GX_SetAlphaUpdate(GX_FALSE);
        GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        gertex::use_fog(false);
    }

    // Prepare rendering the celestial bodies

    Transform star_transform;
    star_transform.set_position(camera.transform.get_position());
    star_transform.set_rotation({get_celestial_angle() * 360.0f, 0.0f, 0.0f});

    gertex::use_matrix(camera.apply_transform(star_transform));

    draw_stars();
    float size = 30.0f;
    float dist = 98.0f;

    // Draw sun
    {
        use_texture(sun_texture);

        gertex::DisplayList<FloatLitColored> displist;
        displist.begin(GX_QUADS, 4);
        displist.put(FloatLitColored{.x = -size, .y = +dist, .z = +size, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = 0, .v = 1});
        displist.put(FloatLitColored{.x = +size, .y = +dist, .z = +size, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = 1, .v = 1});
        displist.put(FloatLitColored{.x = +size, .y = +dist, .z = -size, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = 1, .v = 0});
        displist.put(FloatLitColored{.x = -size, .y = +dist, .z = -size, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = 0, .v = 0});
        displist.execute();
    }

    // Draw moon
    {
        use_texture(moon_texture);

        gertex::DisplayList<FloatLitColored> displist;
        displist.begin(GX_QUADS, 4);
        displist.put(FloatLitColored{.x = -size, .y = -dist, .z = -size, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = 0, .v = 0});
        displist.put(FloatLitColored{.x = +size, .y = -dist, .z = -size, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = 1, .v = 0});
        displist.put(FloatLitColored{.x = +size, .y = -dist, .z = +size, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = 1, .v = 1});
        displist.put(FloatLitColored{.x = -size, .y = -dist, .z = +size, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = 0, .v = 1});
        displist.execute();
    }
    // Enable fog
    gertex::use_fog(true);

    // Use default blend mode
    gertex::set_blending(gertex::GXBlendMode::normal);
    GX_SetAlphaUpdate(GX_TRUE);
    gertex::set_alpha_cutoff(0);
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);

    // Clouds texture is massive.
    size = 2048.0f;

    // The clouds are placed at y=108
    dist = 108.0f;

    Transform clouds_transform;
    clouds_transform.set_position({0, 0, 0});

    gertex::use_matrix(camera.apply_transform(clouds_transform));

    // Clouds are moving at a speed of 0.05 blocks per tick.
    float uv_offset = (render_world->ticks % 40960 + render_world->partial_ticks) * 0.05f / 2048.0f;

    // Clouds are a bit yellowish white. They are also affected by the time
    float sky_multiplier = get_sky_multiplier();
    uint8_t sky_r = (sky_multiplier * 229.5f + 25.5f);
    uint8_t sky_g = (sky_multiplier * 229.5f + 25.5f);
    uint8_t sky_b = (sky_multiplier * 216.75f + 38.25f);

    // Draw clouds
    {
        use_texture(clouds_texture);
        gertex::DisplayList<FloatLitColored> displist;
        displist.begin(GX_QUADS, 4);
        displist.put(FloatLitColored{.x = -size, .y = dist, .z = +size, .l = 255, .r = sky_r, .g = sky_g, .b = sky_b, .a = 255, .u = 0, .v = 2 + uv_offset});
        displist.put(FloatLitColored{.x = +size, .y = dist, .z = +size, .l = 255, .r = sky_r, .g = sky_g, .b = sky_b, .a = 255, .u = 2, .v = 2 + uv_offset});
        displist.put(FloatLitColored{.x = +size, .y = dist, .z = -size, .l = 255, .r = sky_r, .g = sky_g, .b = sky_b, .a = 255, .u = 2, .v = 0 + uv_offset});
        displist.put(FloatLitColored{.x = -size, .y = dist, .z = -size, .l = 255, .r = sky_r, .g = sky_g, .b = sky_b, .a = 255, .u = 0, .v = 0 + uv_offset});
        displist.execute();
    }
}
