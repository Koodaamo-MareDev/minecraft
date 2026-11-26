#ifndef _RENDER_HPP_
#define _RENDER_HPP_

#include <math/vec3i.hpp>
#include <math/vec3f.hpp>
#include <cstdint>
#include <ogc/gx.h>
#include <ogc/tpl.h>
#include <ogcsys.h>

#include <world/chunk.hpp>
#include <registry/textures.hpp>
#include <registry/vertex_types.hpp>
#include <render/base3d.hpp>
#include <render/texanim.hpp>
#include <world/entity/particle.hpp>
#include <gertex/gertex.hpp>
#include <gertex/displaylist.hpp>
#include <util/lock.hpp>
#include <render/transform.hpp>
#include <render/camera.hpp>

extern mutex_t render_mutex;

extern uint8_t light_map[1024];

struct Plane
{
    Vec3f direction;
    vfloat_t distance;
};

struct Frustum
{
    Plane planes[6]; // Six planes of the frustum
};

class World;

extern World *render_world;

void set_render_world(World *world);

Camera &get_camera();

void update_textures();

void use_texture(GXTexObj &texture);

void get_face_colored(Vec3i pos, uint8_t face, uint32_t texture_index, BlockState *block, uint8_t min_y, uint8_t max_y, ShortLitColored *out_vertices, uint8_t *out_lighting, uint8_t *out_ao);

void get_face(Vec3i pos, uint8_t face, uint32_t texture_index, BlockState *block, uint8_t min_y, uint8_t max_y, ShortLitIndexed *out_vertices, uint8_t *out_lighting, uint8_t *out_ao);

int render_face(gertex::DisplayList<ShortLitIndexed> *list, Vec3i pos, uint8_t face, uint32_t texture_index, BlockState *block = nullptr, uint8_t min_y = 0, uint8_t max_y = 16);

int render_back_face(gertex::DisplayList<ShortLitIndexed> *list, Vec3i pos, uint8_t face, uint32_t texture_index, BlockState *block = nullptr, uint8_t min_y = 0, uint8_t max_y = 16);

void render_single_block_at(BlockState &selected_block, const Vec3i &pos, uint8_t frac_bits);

void render_single_block(BlockState &selected_block);

void render_block_as_item(BlockState &selected_block);

void render_single_item(uint32_t texture_index, bool transparency, uint8_t light = 0xFF);

void render_item_pixel(uint32_t texture_index, uint8_t x, uint8_t y, bool x_next, bool y_next, uint8_t light);

Vec3f angles_to_vector(float x, float y);

Vec3f vector_to_angles(const Vec3f &vec);

bool is_cube_visible(const Frustum &frustum, const Vec3f &center, float size);

gertex::GXProjMatrix create_offset_perspective(const gertex::GXView &view, float x_pixel, float y_pixel);

void build_frustum(const Camera &cam, Frustum &frustum);

void draw_sky();

GXColor get_sky_color(bool cave_darkness = true);

GXColor get_fog_color();

GXColor get_lightmap_color(uint8_t light);

void draw_particles(Camera &camera, Particle *particles, int count);

void draw_frustum(const Camera &cam);

void draw_stars();

float get_sky_multiplier();

float get_star_brightness();

uint8_t *get_face_colors();
#endif