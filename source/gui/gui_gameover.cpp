#include "gui_gameover.hpp"

#include <gui/gui_dirtscreen.hpp>
#include <util/input/input.hpp>
#include <world/world.hpp>
#include <sounds.hpp>

GuiGameOver::GuiGameOver(World *world) : world(world)
{
    gertex::GXView view = gertex::get_state().view;

    int view_height = view.aspect_correction * view.height;
    buttons.push_back(new GuiButton((view.width - 400) / 2, view_height / 4 + 144, 400, 40, "Respawn", std::bind(&GuiGameOver::respawn, this)));
    buttons.push_back(new GuiButton((view.width - 400) / 2, view_height / 4 + 192, 400, 40, "Title menu", std::bind(&GuiGameOver::quit_to_title, this)));
}

void GuiGameOver::draw()
{
    gertex::GXView view = gertex::get_state().view;

    int view_height = view.aspect_correction * view.height;

    // Draw the background

    use_texture(icons_texture);

    int x0 = 0;
    int y0 = 0;
    int x1 = view_height;
    int y1 = view.width;

    constexpr float uv_scale = 8 * TEXTURE_PIXEL_SIZE;
    constexpr float u0 = 0 * uv_scale;
    constexpr float v0 = 2 * uv_scale;
    constexpr float u1 = 1 * uv_scale;
    constexpr float v1 = 3 * uv_scale;

    gertex::DisplayList<ShortLitColored> displist;
    displist.begin(GX_QUADS, 4);
    displist.put(ShortLitColored{.x = x0, .y = y0, .z = 0, .l = 255, .r = 0x50, .g = 0x00, .b = 0x00, .a = 0x60, .u = u0, .v = v0});
    displist.put(ShortLitColored{.x = x1, .y = y0, .z = 0, .l = 255, .r = 0x50, .g = 0x00, .b = 0x00, .a = 0x60, .u = u1, .v = v0});
    displist.put(ShortLitColored{.x = x1, .y = y1, .z = 0, .l = 255, .r = 0x80, .g = 0x30, .b = 0x30, .a = 0xA0, .u = u1, .v = v1});
    displist.put(ShortLitColored{.x = x0, .y = y1, .z = 0, .l = 255, .r = 0x80, .g = 0x30, .b = 0x30, .a = 0xA0, .u = u0, .v = v1});
    displist.execute();

    // Save current gui matrix
    gertex::push_matrix();

    // Double the scale for the game over text
    guMtxScaleApply(gertex::get_matrix().mtx, gertex::get_matrix().mtx, 2.0f, 2.0f, 1.0f);

    // Draw the text
    std::string game_over_text = "Game over!";
    Gui::draw_text_with_shadow((view.width - Gui::text_width(game_over_text) * 2) / 4, 60, game_over_text);

    // Restore gui matrix
    gertex::pop_matrix();
    gertex::load_pos_matrix();

    // Draw score text
    std::string score_text = "§eScore: 0";
    Gui::draw_text_with_shadow((view.width - Gui::text_width(score_text)) / 2, 200, score_text);

    Gui::draw_buttons();
}

void GuiGameOver::update()
{
    Gui::update_buttons();
}

void GuiGameOver::respawn()
{
    World *world = this->world;
    GuiDirtscreen *dirt_screen = new GuiDirtscreen;
    dirt_screen->set_text("Respawning...");
    Gui::pop(); // NOTE: "this" is dangling past this point.
    Gui::push(dirt_screen);

    // Send player to spawn
    world->player.teleport(world->spawn_pos);

    // Reset camera rotation
    get_camera().transform.set_rotation(Vec3f(0, 0, 0));

    // Reset player state
    world->player.dead = false;
    world->loaded = false;
    world->player.chunk = nullptr;
    world->player.health = 20;
    world->player.velocity = Vec3f(0, 0, 0);
    world->player.fall_distance = 0;
    world->player.rotation = Vec3f(0, 0, 0);
    world->player.prev_rotation = Vec3f(0, 0, 0);

    // Tick the world once to update the sound system position
    world->tick();
}

void GuiGameOver::quit_to_title()
{
    quitting = true;
}
