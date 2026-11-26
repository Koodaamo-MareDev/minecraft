#include "render_gui.hpp"
#include <math/vec2i.hpp>
#include "font_tile_widths.hpp"
#include "util/string_utils.hpp"
#include "ported/SystemTime.hpp"

static GXColor text_colors[16] = {
    {0x00, 0x00, 0x00, 0xFF}, // Black
    {0x00, 0x00, 0xAA, 0xFF}, // Dark Blue
    {0x00, 0xAA, 0x00, 0xFF}, // Dark Green
    {0x00, 0xAA, 0xAA, 0xFF}, // Dark Aqua
    {0xAA, 0x00, 0x00, 0xFF}, // Dark Red
    {0xAA, 0x00, 0xAA, 0xFF}, // Dark Purple
    {0xFF, 0xAA, 0x00, 0xFF}, // Gold
    {0xAA, 0xAA, 0xAA, 0xFF}, // Gray
    {0x55, 0x55, 0x55, 0xFF}, // Dark Gray
    {0x55, 0x55, 0xFF, 0xFF}, // Blue
    {0x55, 0xFF, 0x55, 0xFF}, // Green
    {0x55, 0xFF, 0xFF, 0xFF}, // Aqua
    {0xFF, 0x55, 0x55, 0xFF}, // Red
    {0xFF, 0x55, 0xFF, 0xFF}, // Light Purple
    {0xFF, 0xFF, 0x55, 0xFF}, // Yellow
    {0xFF, 0xFF, 0xFF, 0xFF}  // White
};

GXColor get_text_color(char c)
{
    if (c >= '0' && c <= '9')
        return text_colors[c - '0'];
    if (c >= 'a' && c <= 'f')
        return text_colors[c - 'a' + 10];
    if (c >= 'A' && c <= 'F')
        return text_colors[c - 'A' + 10];
    return text_colors[15]; // Default to white
}

GXColor get_text_color_at(int index)
{
    if (index < 0 || index >= 16)
        return text_colors[15]; // Default to white
    return text_colors[index];
}

int draw_textured_quad(GXTexObj &texture, int32_t x, int32_t y, int32_t w, int32_t h, vfloat_t u1, vfloat_t v1, vfloat_t u2, vfloat_t v2)
{
    gertex::GXState state = gertex::get_state();
    gertex::set_color_format(0, GX_INDEX8);
    gertex::set_color_format(1, GX_DIRECT);
    use_texture(texture);
    float scale_u = 1. / GX_GetTexObjWidth(&texture);
    float scale_v = 1. / GX_GetTexObjHeight(&texture);
    u1 *= scale_u;
    u2 *= scale_u;
    v1 *= scale_v;
    v2 *= scale_v;

    int x0 = x;
    int y0 = y;
    int x1 = w + x0;
    int y1 = h + y0;
    gertex::DisplayList<ShortLitColored> displist;
    displist.begin(GX_QUADS, 4);
    displist.put(ShortLitColored{.x = x0, .y = y0, .z = 0, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = u1, .v = v1});
    displist.put(ShortLitColored{.x = x1, .y = y0, .z = 0, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = u2, .v = v1});
    displist.put(ShortLitColored{.x = x1, .y = y1, .z = 0, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = u2, .v = v2});
    displist.put(ShortLitColored{.x = x0, .y = y1, .z = 0, .l = 255, .r = 255, .g = 255, .b = 255, .a = 255, .u = u1, .v = v2});
    displist.execute();

    gertex::set_state(state);
    return 4;
}

// NOTE: This function doesn't load the texture automatically because it's used by font rendering. Make sure to call use_texture before calling this function.
int draw_colored_sprite(GXTexObj &texture, Vec2i pos, Vec2i size, vfloat_t u1, vfloat_t v1, vfloat_t u2, vfloat_t v2, GXColor color)
{
    uint8_t r = color.r;
    uint8_t g = color.g;
    uint8_t b = color.b;
    uint8_t a = color.a;
    float scale_u = 1. / GX_GetTexObjWidth(&texture);
    float scale_v = 1. / GX_GetTexObjHeight(&texture);
    u1 *= scale_u;
    u2 *= scale_u;
    v1 *= scale_v;
    v2 *= scale_v;

    int x0 = int(((pos.x + 1) & ~1));
    int y0 = int(((pos.y + 1) & ~1));
    int x1 = int(size.x) + x0;
    int y1 = int(size.y) + y0;
    gertex::DisplayList<ShortLitColored> displist;
    displist.begin(GX_QUADS, 4);
    displist.put(ShortLitColored{.x = x0, .y = y0, .z = 0, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u1, .v = v1});
    displist.put(ShortLitColored{.x = x1, .y = y0, .z = 0, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u2, .v = v1});
    displist.put(ShortLitColored{.x = x1, .y = y1, .z = 0, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u2, .v = v2});
    displist.put(ShortLitColored{.x = x0, .y = y1, .z = 0, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u1, .v = v2});
    displist.execute();

    return 4;
}

// NOTE: This function doesn't load the texture automatically because it's used by font rendering. Make sure to call use_texture before calling this function.
int draw_colored_sprite_3d(GXTexObj &texture, Vec3f center, Vec3f size, Vec3f offset, Vec3f right, Vec3f up, vfloat_t u1, vfloat_t v1, vfloat_t u2, vfloat_t v2, GXColor color)
{
    uint8_t r = color.r;
    uint8_t g = color.g;
    uint8_t b = color.b;
    uint8_t a = color.a;
    float scale_u = 1. / GX_GetTexObjWidth(&texture);
    float scale_v = 1. / GX_GetTexObjHeight(&texture);
    u1 *= scale_u;
    u2 *= scale_u;
    v1 *= scale_v;
    v2 *= scale_v;
    size = size * 0.5;
    Vec3f right_offset = right * size.x;
    Vec3f up_offset = up * size.y;
    center = center + right * offset.x + up * offset.y;

    Vec3f p0(center - right_offset - up_offset);
    Vec3f p1(center + right_offset - up_offset);
    Vec3f p2(center + right_offset + up_offset);
    Vec3f p3(center - right_offset + up_offset);
    gertex::DisplayList<FloatLitColored> displist;
    displist.begin(GX_QUADS, 4);
    displist.put(FloatLitColored{.x = p0.x, .y = p0.y, .z = p0.z, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u1, .v = v1});
    displist.put(FloatLitColored{.x = p1.x, .y = p1.y, .z = p1.z, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u2, .v = v1});
    displist.put(FloatLitColored{.x = p2.x, .y = p2.y, .z = p2.z, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u2, .v = v2});
    displist.put(FloatLitColored{.x = p3.x, .y = p3.y, .z = p3.z, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u1, .v = v2});

    return 4;
}

vfloat_t text_width_3d(std::string text)
{
    text = str::utf8_to_cp437(text);
    vfloat_t width = 0;
    vfloat_t max_width = 0;
    for (size_t i = 0; i < text.size(); i++)
    {
        uint8_t c = static_cast<uint8_t>(text[i]);

        if (c == U'§' && i + 1 < text.size())
        {
            i++; // Skip the color code character
            continue;
        }
        if (c == '\n')
        {
            max_width = std::max(max_width, width);
            width = 0;
            continue;
        }
        if (c == ' ')
        {
            width += 3;
            continue;
        }
        width += font_tile_widths[c];
    }
    return std::max(max_width, width);
}

void draw_text_3d(Vec3f pos, std::string text, GXColor color)
{
    gertex::GXState state = gertex::get_state();

    text = str::utf8_to_cp437(text);
    Camera &camera = get_camera();

    Vec3f char_size = Vec3f(0.25);
    guVector cam_rot = camera.transform.get_rotation();
    Vec3f right_vec = -angles_to_vector(0, cam_rot.y + 90);
    Vec3f up_vec = -angles_to_vector(cam_rot.x + 90, cam_rot.y);

    gertex::set_color_format(1, GX_DIRECT);
    gertex::set_pos_precision(GX_F32, 0);

    use_texture(font_texture);

    vfloat_t half_width = text_width_3d(text) / 2.0;

    int x_offset = 0;
    int y_offset = 0;

    bool obfuscated = false;

    GXColor original_color = color;

    // Change the obfuscation seed every 10ms - this needs to be slow enough for shadows to display properly
    // but fast enough to look like it's constantly changing
    javaport::Random rng(javaport::System::currentTimeMillis() / 10);

    for (size_t i = 0; i < text.size(); i++)
    {
        uint8_t c = static_cast<uint8_t>(text[i]);
        if (c == U'§' && i + 1 < text.size())
        {
            i++; // Skip the color code character
            if (text[i] == 'k')
            {
                obfuscated = true;
            }
            else
            {
                obfuscated = false;
                color = original_color * get_text_color(text[i]);
            }
            continue;
        }
        if (c == ' ')
        {
            x_offset += 3;
            continue;
        }
        if (c == '\n')
        {
            x_offset = 0;
            y_offset += 8;
            continue;
        }
        if (obfuscated)
        {
            c = obfuscate_char(rng, c);
        }

        uint16_t cx = uint16_t(c & 15) << 3;
        uint16_t cy = uint16_t(c >> 4) << 3;

        Vec3f off = Vec3f(x_offset - half_width + 4, y_offset, 0.0) * (char_size.x * 0.125);
        // Draw the character
        draw_colored_sprite_3d(font_texture, pos, char_size, off, right_vec, up_vec, cx, cy, cx + 8, cy + 8, color);

        // Move the cursor to the next column
        x_offset += font_tile_widths[c];
    }

    gertex::set_state(state);
}

int draw_colored_quad(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    use_texture(icons_texture);

    constexpr float uv_scale = 8 * TEXTURE_PIXEL_SIZE;
    constexpr float u0 = 0 * uv_scale;
    constexpr float v0 = 2 * uv_scale;
    constexpr float u1 = 1 * uv_scale;
    constexpr float v1 = 3 * uv_scale;
    int x0 = x;
    int y0 = y;
    int x1 = w + x0;
    int y1 = h + y0;
    gertex::DisplayList<ShortLitColored> displist;
    displist.begin(GX_QUADS, 4);
    displist.put(ShortLitColored{.x = x0, .y = y0, .z = 0, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u0, .v = v0});
    displist.put(ShortLitColored{.x = x1, .y = y0, .z = 0, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u1, .v = v0});
    displist.put(ShortLitColored{.x = x1, .y = y1, .z = 0, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u1, .v = v1});
    displist.put(ShortLitColored{.x = x0, .y = y1, .z = 0, .l = 255, .r = r, .g = g, .b = b, .a = a, .u = u0, .v = v1});
    displist.execute();
    return 4;
}

int fill_screen_texture(GXTexObj &texture, gertex::GXView &view, vfloat_t u0, vfloat_t v0, vfloat_t u1, vfloat_t v1)
{
    gertex::GXState state = gertex::get_state();
    gertex::set_pos_precision(GX_S16, 0);
    
    use_texture(texture);

    int w = 64;
    int h = 64;
    int cols = std::ceil(view.width / w);
    int rows = std::ceil(view.height / h);
    constexpr uint8_t intensity = 63;

    gertex::DisplayList<ShortLitColored> displist;
    displist.begin(GX_QUADS, 4 * cols * rows);

    for (int i = 0; i < cols; i++)
    {
        for (int j = 0; j < rows; j++)
        {
            int x0 = w * i;
            int y0 = h * j;
            int x1 = w + x0;
            int y1 = h + y0;
            displist.put(ShortLitColored{.x = x0, .y = y0, .z = 0, .l = 255, .r = intensity, .g = intensity, .b = intensity, .a = 255, .u = u0, .v = v0});
            displist.put(ShortLitColored{.x = x1, .y = y0, .z = 0, .l = 255, .r = intensity, .g = intensity, .b = intensity, .a = 255, .u = u1, .v = v0});
            displist.put(ShortLitColored{.x = x1, .y = y1, .z = 0, .l = 255, .r = intensity, .g = intensity, .b = intensity, .a = 255, .u = u1, .v = v1});
            displist.put(ShortLitColored{.x = x0, .y = y1, .z = 0, .l = 255, .r = intensity, .g = intensity, .b = intensity, .a = 255, .u = u0, .v = v1});
        }
    }
    displist.execute();

    gertex::set_state(state);

    return 4 * cols * rows;
}

int draw_simple_textured_quad(GXTexObj &texture, int32_t x, int32_t y, int32_t w, int32_t h)
{
    return draw_textured_quad(texture, x, y, w, h, 0, 0, GX_GetTexObjWidth(&texture), GX_GetTexObjHeight(&texture));
}

uint8_t obfuscate_char(javaport::Random &rng, uint8_t original)
{
    uint8_t orig_width = font_tile_widths[original];

    // Find a random character with the same width
    uint8_t attempt = rng.nextInt(122) + 33;
    uint8_t total_attempts = 0;
    while (font_tile_widths[attempt] != orig_width)
    {
        attempt = (attempt + 1) & 0xFF;
        // Skip control characters and space
        if (attempt < 33)
            attempt = 33;
        // Skip unsupported characters
        if (attempt >= 155 && attempt <= 159)
            attempt = 160;
        // Wrap around to the start of the printable ASCII range
        if (attempt > 165)
            attempt = 33;
        // Prevent infinite loop
        if (++total_attempts == 255)
            break;
    }
    return attempt;
}
