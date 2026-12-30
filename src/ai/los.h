#ifndef NEUROSTRIKE_AI_LOS_H
#define NEUROSTRIKE_AI_LOS_H

#include "world/collision.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NS_PointF {
    float x;
    float y;
} NS_PointF;

/**
 * Returns 1 if an unobstructed line of sight exists between (x1, y1) and (x2, y2)
 * on the tile grid, or 0 if any solid tile blocks the ray.
 */
int ns_has_line_of_sight(const NS_TileGrid* grid, float x1, float y1, float x2, float y2);

/**
 * Casts a single ray from (ox, oy) along angle_rad up to max_range pixels.
 * Returns the hit point on the first solid tile, or the point at max_range.
 */
NS_PointF ns_cast_ray(const NS_TileGrid* grid, float ox, float oy, float angle_rad, float max_range);

/**
 * Returns 1 if target (tx, ty) is within range, inside the vision cone
 * [facing_rad - half_fov_rad, facing_rad + half_fov_rad], and not occluded by walls.
 */
int ns_is_in_vision_cone(const NS_TileGrid* grid,
                         float ox,
                         float oy,
                         float facing_rad,
                         float half_fov_rad,
                         float range,
                         float tx,
                         float ty);

/**
 * Casts `ray_count` evenly spaced rays across the vision cone and writes their
 * endpoints into `out_points` (must hold at least `ray_count` elements).
 */
void ns_cast_vision_cone(const NS_TileGrid* grid,
                         float ox,
                         float oy,
                         float facing_rad,
                         float half_fov_rad,
                         float range,
                         int ray_count,
                         NS_PointF* out_points);

#ifdef __cplusplus
}
#endif

#endif /* NEUROSTRIKE_AI_LOS_H */
