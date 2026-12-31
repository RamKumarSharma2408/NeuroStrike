#include "world/collision.h"

#include <math.h>
#include <stddef.h>

static int clamp_int(int value, int min_val, int max_val) {
    if (value < min_val) return min_val;
    if (value > max_val) return max_val;
    return value;
}

int ns_is_tile_solid(const NS_TileGrid* grid, int tx, int ty) {
    if (grid == NULL || grid->tiles == NULL || grid->tile_size <= 0) {
        return 1;
    }
    if (tx < 0 || ty < 0 || tx >= grid->width || ty >= grid->height) {
        return 1;
    }
    /* 0 = floor, 2 = shadow floor (walkable); 1 (or other non-zero) = solid wall */
    const int val = grid->tiles[ty * grid->width + tx];
    return (val == 0 || val == 2) ? 0 : 1;
}

int ns_rect_collides_grid(const NS_TileGrid* grid, NS_RectF rect) {
    if (grid == NULL || grid->tiles == NULL || grid->tile_size <= 0) {
        return 1;
    }

    const float ts = (float)grid->tile_size;
    /* Shrink right/bottom edges by a tiny epsilon so exact tile-edge alignment
       does not falsely register as overlapping the next tile. */
    const float eps = 0.001f;

    const int left_tile = (int)floorf(rect.x / ts);
    const int right_tile = (int)floorf((rect.x + rect.w - eps) / ts);
    const int top_tile = (int)floorf(rect.y / ts);
    const int bottom_tile = (int)floorf((rect.y + rect.h - eps) / ts);

    for (int ty = top_tile; ty <= bottom_tile; ++ty) {
        for (int tx = left_tile; tx <= right_tile; ++tx) {
            if (ns_is_tile_solid(grid, tx, ty)) {
                return 1;
            }
        }
    }
    return 0;
}

/* Snap entity against the wall edge along the axis of movement so it rests
   flush with the obstacle instead of leaving a gap. */
static float resolve_axis_x(const NS_TileGrid* grid, NS_RectF moved, float original_x, float dx) {
    if (!ns_rect_collides_grid(grid, moved)) {
        return moved.x;
    }

    const float ts = (float)grid->tile_size;
    if (dx > 0.0f) {
        int wall_tx = clamp_int((int)floorf((moved.x + moved.w - 0.001f) / ts), 0, grid->width);
        NS_RectF snapped = moved;
        snapped.x = (float)wall_tx * ts - moved.w;
        if (!ns_rect_collides_grid(grid, snapped)) {
            return snapped.x;
        }
    } else if (dx < 0.0f) {
        int wall_tx = clamp_int((int)floorf(moved.x / ts), -1, grid->width - 1);
        NS_RectF snapped = moved;
        snapped.x = (float)(wall_tx + 1) * ts;
        if (!ns_rect_collides_grid(grid, snapped)) {
            return snapped.x;
        }
    }
    return original_x;
}

static float resolve_axis_y(const NS_TileGrid* grid, NS_RectF moved, float original_y, float dy) {
    if (!ns_rect_collides_grid(grid, moved)) {
        return moved.y;
    }

    const float ts = (float)grid->tile_size;
    if (dy > 0.0f) {
        int wall_ty = clamp_int((int)floorf((moved.y + moved.h - 0.001f) / ts), 0, grid->height);
        NS_RectF snapped = moved;
        snapped.y = (float)wall_ty * ts - moved.h;
        if (!ns_rect_collides_grid(grid, snapped)) {
            return snapped.y;
        }
    } else if (dy < 0.0f) {
        int wall_ty = clamp_int((int)floorf(moved.y / ts), -1, grid->height - 1);
        NS_RectF snapped = moved;
        snapped.y = (float)(wall_ty + 1) * ts;
        if (!ns_rect_collides_grid(grid, snapped)) {
            return snapped.y;
        }
    }
    return original_y;
}

NS_RectF ns_move_with_wall_slide(const NS_TileGrid* grid, NS_RectF rect, float dx, float dy) {
    /* Separate X and Y resolution: if X hits a wall, Y can still slide along it. */
    NS_RectF result = rect;

    if (dx != 0.0f) {
        NS_RectF try_x = result;
        try_x.x += dx;
        result.x = resolve_axis_x(grid, try_x, result.x, dx);
    }

    if (dy != 0.0f) {
        NS_RectF try_y = result;
        try_y.y += dy;
        result.y = resolve_axis_y(grid, try_y, result.y, dy);
    }

    return result;
}
