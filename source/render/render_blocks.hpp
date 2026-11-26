#ifndef RENDER_BLOCKS_HPP
#define RENDER_BLOCKS_HPP

#include <cstdint>
#include <math/vec3i.hpp>
#include <gertex/displaylist.hpp>
#include <registry/vertex_types.hpp>

class BlockState;

int render_nothing(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_cube_special(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_inverted_cube_special(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_special(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_flat_ground(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_snow_layer(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_torch(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_torch_with_angle(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3f &vertex_pos, float ax, float az);
int render_cactus(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_door(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_cross(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_slab(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);
int render_leaves(gertex::DisplayList<ShortLitColored> *list, BlockState *block, const Vec3i &pos);
int render_grass(gertex::DisplayList<ShortLitColored> *list, BlockState *block, const Vec3i &pos);
int render_wire(gertex::DisplayList<ShortLitColored> *list, BlockState *block, const Vec3i &pos);
int render_repeater(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos);

#endif