#ifndef RENDER_FLUIDS_HPP
#define RENDER_FLUIDS_HPP

#include <cstdint>
#include <math/vec3i.hpp>
#include <gertex/displaylist.hpp>
#include <registry/vertex_types.hpp>

class BlockState;
class World;
struct DisplayList;

Vec3f get_fluid_direction(World *world, BlockState *block, Vec3i pos);
int render_fluid(gertex::DisplayList<ShortLitIndexed> *list, BlockState *block, const Vec3i &pos, World *world);
#endif