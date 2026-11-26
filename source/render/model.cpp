#include "model.hpp"

#include <render/base3d.hpp>
#include <render/render.hpp>
#include <block/blocks.hpp>
#include <registry/vertex_types.hpp>

void ModelBox::prepare()
{
    FloatLitIndexed faces[24];
    Vec3f start = pivot - (Vec3f(inflate, inflate, inflate));
    Vec3f end = pivot + size + (Vec3f(inflate, inflate, inflate));

    constexpr float uv_scale_x = 1 / 64.0f;
    constexpr float uv_scale_y = 1 / 32.0f;

    // Define quads and uvs for each face of the cube

    // Negative X
    faces[0] = FloatLitIndexed{.x = start.x, .y = start.y, .z = start.z, .u = size.z, .v = size.z};
    faces[1] = FloatLitIndexed{.x = start.x, .y = start.y, .z = end.z, .u = 0, .v = size.z};
    faces[2] = FloatLitIndexed{.x = start.x, .y = end.y, .z = end.z, .u = 0, .v = size.y + size.z};
    faces[3] = FloatLitIndexed{.x = start.x, .y = end.y, .z = start.z, .u = size.z, .v = size.y + size.z};

    // Positive X
    faces[4] = FloatLitIndexed{.x = end.x, .y = start.y, .z = start.z, .u = size.z + size.x, .v = size.z};
    faces[5] = FloatLitIndexed{.x = end.x, .y = end.y, .z = start.z, .u = size.z + size.x, .v = size.y + size.z};
    faces[6] = FloatLitIndexed{.x = end.x, .y = end.y, .z = end.z, .u = size.z + size.x + size.z, .v = size.y + size.z};
    faces[7] = FloatLitIndexed{.x = end.x, .y = start.y, .z = end.z, .u = size.z + size.x + size.z, .v = size.z};

    // Positive Y
    faces[8] = FloatLitIndexed{.x = start.x, .y = end.y, .z = end.z, .u = size.z + size.x, .v = size.z};
    faces[9] = FloatLitIndexed{.x = end.x, .y = end.y, .z = end.z, .u = size.z + size.x + size.x, .v = size.z};
    faces[10] = FloatLitIndexed{.x = end.x, .y = end.y, .z = start.z, .u = size.z + size.x + size.x, .v = 0};
    faces[11] = FloatLitIndexed{.x = start.x, .y = end.y, .z = start.z, .u = size.z + size.x, .v = 0};

    // Negative Y
    faces[12] = FloatLitIndexed{.x = end.x, .y = start.y, .z = start.z, .u = size.z + size.x, .v = 0};
    faces[13] = FloatLitIndexed{.x = end.x, .y = start.y, .z = end.z, .u = size.z + size.x, .v = size.z};
    faces[14] = FloatLitIndexed{.x = start.x, .y = start.y, .z = end.z, .u = size.z, .v = size.z};
    faces[15] = FloatLitIndexed{.x = start.x, .y = start.y, .z = start.z, .u = size.z, .v = 0};

    // Negative Z
    faces[16] = FloatLitIndexed{.x = start.x, .y = start.y, .z = start.z, .u = size.z + size.x, .v = size.z};
    faces[17] = FloatLitIndexed{.x = start.x, .y = end.y, .z = start.z, .u = size.z + size.x, .v = size.z + size.y};
    faces[18] = FloatLitIndexed{.x = end.x, .y = end.y, .z = start.z, .u = size.z, .v = size.z + size.y};
    faces[19] = FloatLitIndexed{.x = end.x, .y = start.y, .z = start.z, .u = size.z, .v = size.z};

    // Positive Z
    faces[20] = FloatLitIndexed{.x = start.x, .y = start.y, .z = end.z, .u = size.z + size.x + size.z, .v = size.z};
    faces[21] = FloatLitIndexed{.x = end.x, .y = start.y, .z = end.z, .u = size.z + size.x + size.z + size.x, .v = size.z};
    faces[22] = FloatLitIndexed{.x = end.x, .y = end.y, .z = end.z, .u = size.z + size.x + size.z + size.x, .v = size.z + size.y};
    faces[23] = FloatLitIndexed{.x = start.x, .y = end.y, .z = end.z, .u = size.z + size.x + size.z, .v = size.z + size.y};

    gertex::DisplayList<FloatLitIndexed> displist;
    displist.begin(GX_QUADS, 24);

    for (int i = 0; i < 24; i++)
    {
        faces[i].u = (faces[i].u + uv_off_x) * uv_scale_x;
        faces[i].v = (faces[i].v + uv_off_y) * uv_scale_y;
        faces[i].x = faces[i].x * 0.0625f;
        faces[i].y = faces[i].y * 0.0625f;
        faces[i].z = faces[i].z * 0.0625f;
        faces[i].l = 255;
        faces[i].i = FACE_PY;
        displist.put(faces[i]);
    }
    display_list = displist.build();
    display_list_size = displist.aligned_size();

    DCFlushRange(display_list, display_list_size);
}
void ModelBox::render()
{
    if (display_list && display_list_size)
    {
        gertex::push_matrix();
        gertex::scale(-1, -1, -1);
        gertex::translate(pos.x / 16, pos.y / 16, pos.z / 16);
        if (rot.z != 0.0f)
            gertex::rotate(rot.z * M_DTOR, 0, 0, 1);
        if (rot.y != 0.0f)
            gertex::rotate(rot.y * M_DTOR, 0, 1, 0);
        if (rot.x != 0.0f)
            gertex::rotate(rot.x * M_DTOR, 1, 0, 0);
        GX_CallDispList(display_list, display_list_size);
        gertex::pop_matrix();
    }
}

void Model::prepare()
{
    if (ready)
        return;
    for (auto &box : boxes)
    {
        box->prepare();
    }
    ready = true;
}

void Model::raw_render()
{
    prepare();

    gertex::GXState state = gertex::get_state();

    // Use floats for vertex positions
    gertex::set_pos_precision(GX_F32, 0);

    for (auto &box : boxes)
    {
        box->render();
    }

    gertex::set_state(state);
}

void Model::render(float partialTicks, bool transparency)
{
    /*
     * The Y offset (1.5 + 1 / 128) is a shared offset for all entity models.
     * As to why this specific offset is used, it appears to be a historical
     * value chosen to align models correctly in the world. It likely accounts
     * for the typical eye height of entities and ensures that models are
     * rendered at the correct vertical position.
     *
     * Another thing to note is the inversion of the model. Its likely caused
     * from a bug where the matrix was inverted at some point and thus models
     * had to be inverted to compensate. This inversion has been preserved for
     * compatibility reasons. By adding camera position multiplied by 2 and
     * subtracting the model's position, we effectively convert the position.
     * In short, we go from -CameraPosition to CameraPosition - ModelPosition
     */
    Camera &camera = get_camera();

    Vec3f render_pos = pos;
    render_pos.y += 1.5078125F;

    Transform transform;
    transform.set_rotation(rot);
    // transform.set_position((Vec3f(camera.transform.get_position()) * 2) - render_pos);
    transform.set_position(render_pos);

    gertex::use_matrix(camera.apply_transform(transform));
    if (texture)
        use_texture(*texture);
    raw_render();
}

void Model::render_handitem(ModelBox *box, item::ItemStack &item, Vec3f offset, Vec3f offset_rot, Vec3f scale, bool transparency)
{
    if (item.empty())
    {
        return;
    }
    if (!box)
        return;

    auto is_flat = [](const item::ItemStack &item)
    {
        if (item.as_item().is_block())
        {
            RenderType render_type = properties(item.id).m_render_type;

            if (!properties(item.id).m_fluid && (properties(item.id).m_nonflat || render_type == RenderType::full || render_type == RenderType::full_special || render_type == RenderType::slab))
            {
                return false;
            }
        }
        return true;
    };
    gertex::GXState state = gertex::get_state();

    // Use fixed point format for vertex positions
    gertex::set_pos_precision(GX_S16, BASE3D_POS_FRAC_BITS);

    // Setup matrices for rendering the item
    Camera &camera = get_camera();

    Transform transform;
    transform.set_rotation(rot);
    transform.set_position({(float)pos.x, (float)pos.y + 1.5078125F, (float)pos.z});
    transform.set_scale({-1.0f, -1.0f, -1.0f});

    Mtx modelview;
    guMtxConcat(camera.view, transform.get_matrix(), modelview);
    gertex::use_matrix(modelview, false);

    gertex::translate(-(box->pos.x) / 16, (box->pos.y) / 16, -(box->pos.z) / 16);
    gertex::rotate((box->rot.z + offset_rot.z) * M_DTOR, 0, 0, 1);
    gertex::rotate((box->rot.y + offset_rot.y) * M_DTOR + M_PI, 0, 1, 0);
    gertex::rotate((box->rot.x + offset_rot.x) * M_DTOR, 1, 0, 0);
    gertex::translate(-1.0f / 16, 7.0f / 16, 1.0f / 16);
    if (!is_flat(item))
    {
        scale = scale * 0.375f;
        gertex::translate(0, 3.0f / 16, 3.0f / 16);
        gertex::rotate(-20 * M_DTOR, 1, 0, 0);
        gertex::rotate(-45 * M_DTOR, 0, 1, 0);
        gertex::scale(-scale.x, -scale.y, -scale.z);
    }
    else if (item.as_item().tool != item::ToolType::none || item.id == 392) // Fishing rod and tools
    {
        gertex::translate(0, 2.0f / 16, 5.0f / 16);
        gertex::scale(-scale.x, -scale.y, -scale.z);
        gertex::rotate(90 * M_DTOR, 0, 1, 0);
        gertex::rotate(45 * M_DTOR, 0, 0, 1);
    }
    else
    {
        scale = scale * 0.375f;
        gertex::translate(0, 3.0f / 16, 3.0f / 16);
        gertex::scale(-scale.x, -scale.y, -scale.z);
        gertex::rotate(90 * M_DTOR, 1, 0, 0);
        gertex::rotate(180 * M_DTOR, 0, 0, 1);
    }

    int texture_index;

    // Check if the selected item is a block
    if (item.as_item().is_block())
    {
        BlockState selected_block = BlockState{uint8_t(item.id & 0xFF), 0x7F, uint8_t(item.meta & 0xFF)};
        selected_block.light = 0xFF;

        if (!is_flat(item))
        {
            // Use the terrain texture
            use_texture(terrain_texture);

            // Render as a block
            if (transparency == properties(item.id).m_transparent)
                render_single_block(selected_block);

            gertex::set_state(state);
            return;
        }

        // Setup flat item properties

        // Get the texture index of the selected block
        texture_index = get_default_texture_index(BlockID(item.id));

        // Use the terrain texture
        use_texture(terrain_texture);
    }
    else
    {
        // Setup item properties

        // Get the texture index of the selected item
        texture_index = item.get_texture_index();

        // Use the item texture
        use_texture(items_texture);
    }

    // Render as an item without culling
    GX_SetCullMode(GX_CULL_NONE);
    if (transparency)
        render_single_item(texture_index, transparency);
    GX_SetCullMode(GX_CULL_BACK);

    gertex::set_state(state);
}
