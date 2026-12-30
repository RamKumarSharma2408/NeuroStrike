#ifndef NEUROSTRIKE_WORLD_COLLISION_H
#define NEUROSTRIKE_WORLD_COLLISION_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Axis-aligned bounding box in world pixel coordinates.
 */
typedef struct NS_RectF {
    float x;
    float y;
    float w;
    float h;
} NS_RectF;

/**
 * Read-only view of a 2D tile grid used by C collision and LOS routines.
 * Tile values: 0 = walkable floor, non-zero = solid wall.
 */
typedef struct NS_TileGrid {
    const int* tiles;
    int width;
    int height;
    int tile_size;
} NS_TileGrid;

/**
 * Returns 1 if the tile at (tx, ty) is solid or out of bounds, 0 if walkable.
 */
int ns_is_tile_solid(const NS_TileGrid* grid, int tx, int ty);

/**
 * Returns 1 if the rectangle overlaps any solid tile in the grid, 0 otherwise.
 */
int ns_rect_collides_grid(const NS_TileGrid* grid, NS_RectF rect);

/**
 * Moves `rect` by (dx, dy) against `grid`, resolving X and Y axes separately
 * so the entity slides smoothly along walls instead of sticking.
 */
NS_RectF ns_move_with_wall_slide(const NS_TileGrid* grid, NS_RectF rect, float dx, float dy);

#ifdef __cplusplus
}
#endif

#endif /* NEUROSTRIKE_WORLD_COLLISION_H */
