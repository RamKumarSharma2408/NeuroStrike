#include "ai/los.h"

#include <math.h>
#include <stddef.h>

static float normalize_angle(float angle) {
    const float pi = 3.14159265358979323846f;
    const float two_pi = 2.0f * pi;
    while (angle > pi) angle -= two_pi;
    while (angle < -pi) angle += two_pi;
    return angle;
}

/*
 * Uses Amanatides-Woo grid DDA traversal so every tile cell crossed by the ray
 * is checked in exact order, preventing rays from skipping thin wall corners.
 */
static NS_PointF dda_raycast(const NS_TileGrid* grid,
                             float ox,
                             float oy,
                             float dir_x,
                             float dir_y,
                             float max_dist) {
    NS_PointF end_pt = {ox + dir_x * max_dist, oy + dir_y * max_dist};
    if (grid == NULL || grid->tiles == NULL || grid->tile_size <= 0 || max_dist <= 0.0f) {
        return (NS_PointF){ox, oy};
    }

    const float ts = (float)grid->tile_size;
    int tx = (int)floorf(ox / ts);
    int ty = (int)floorf(oy / ts);

    if (ns_is_tile_solid(grid, tx, ty)) {
        return (NS_PointF){ox, oy};
    }

    const int step_x = (dir_x >= 0.0f) ? 1 : -1;
    const int step_y = (dir_y >= 0.0f) ? 1 : -1;

    const float t_delta_x = (fabsf(dir_x) > 1e-6f) ? (ts / fabsf(dir_x)) : 1e30f;
    const float t_delta_y = (fabsf(dir_y) > 1e-6f) ? (ts / fabsf(dir_y)) : 1e30f;

    float next_x_bound = (step_x > 0) ? ((float)(tx + 1) * ts) : ((float)tx * ts);
    float next_y_bound = (step_y > 0) ? ((float)(ty + 1) * ts) : ((float)ty * ts);

    float t_max_x = (fabsf(dir_x) > 1e-6f) ? ((next_x_bound - ox) / dir_x) : 1e30f;
    float t_max_y = (fabsf(dir_y) > 1e-6f) ? ((next_y_bound - oy) / dir_y) : 1e30f;

    float t = 0.0f;
    const int max_steps = grid->width + grid->height + 8;

    for (int i = 0; i < max_steps; ++i) {
        if (t_max_x < t_max_y) {
            t = t_max_x;
            t_max_x += t_delta_x;
            tx += step_x;
        } else {
            t = t_max_y;
            t_max_y += t_delta_y;
            ty += step_y;
        }

        if (t >= max_dist) {
            return end_pt;
        }

        if (ns_is_tile_solid(grid, tx, ty)) {
            return (NS_PointF){ox + dir_x * t, oy + dir_y * t};
        }
    }

    return end_pt;
}

int ns_has_line_of_sight(const NS_TileGrid* grid, float x1, float y1, float x2, float y2) {
    const float dx = x2 - x1;
    const float dy = y2 - y1;
    const float dist = sqrtf(dx * dx + dy * dy);
    if (dist < 1e-4f) {
        const float ts = (grid != NULL && grid->tile_size > 0) ? (float)grid->tile_size : 1.0f;
        return ns_is_tile_solid(grid, (int)floorf(x1 / ts), (int)floorf(y1 / ts)) ? 0 : 1;
    }

    const float dir_x = dx / dist;
    const float dir_y = dy / dist;
    const NS_PointF hit = dda_raycast(grid, x1, y1, dir_x, dir_y, dist);

    const float hdx = hit.x - x1;
    const float hdy = hit.y - y1;
    const float hit_dist = sqrtf(hdx * hdx + hdy * hdy);
    return (hit_dist >= dist - 0.5f) ? 1 : 0;
}

NS_PointF ns_cast_ray(const NS_TileGrid* grid, float ox, float oy, float angle_rad, float max_range) {
    return dda_raycast(grid, ox, oy, cosf(angle_rad), sinf(angle_rad), max_range);
}

int ns_is_in_vision_cone(const NS_TileGrid* grid,
                         float ox,
                         float oy,
                         float facing_rad,
                         float half_fov_rad,
                         float range,
                         float tx,
                         float ty) {
    const float dx = tx - ox;
    const float dy = ty - oy;
    const float dist_sq = dx * dx + dy * dy;
    if (dist_sq > range * range) {
        return 0;
    }
    if (dist_sq < 1e-4f) {
        return 1;
    }

    const float angle_to_target = atan2f(dy, dx);
    const float diff = fabsf(normalize_angle(angle_to_target - facing_rad));
    if (diff > half_fov_rad) {
        return 0;
    }

    return ns_has_line_of_sight(grid, ox, oy, tx, ty);
}

void ns_cast_vision_cone(const NS_TileGrid* grid,
                         float ox,
                         float oy,
                         float facing_rad,
                         float half_fov_rad,
                         float range,
                         int ray_count,
                         NS_PointF* out_points) {
    if (out_points == NULL || ray_count <= 0) {
        return;
    }
    if (ray_count == 1) {
        out_points[0] = ns_cast_ray(grid, ox, oy, facing_rad, range);
        return;
    }

    const float start_angle = facing_rad - half_fov_rad;
    const float step = (2.0f * half_fov_rad) / (float)(ray_count - 1);
    for (int i = 0; i < ray_count; ++i) {
        const float angle = start_angle + step * (float)i;
        out_points[i] = ns_cast_ray(grid, ox, oy, angle, range);
    }
}
