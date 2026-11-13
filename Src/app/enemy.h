/* src/app/enemy.h */
#ifndef ENEMY_H
#define ENEMY_H
#include <stdbool.h>

typedef enum {
    ENEMY_POS_NONE = 0,
    ENEMY_POS_FRONT_LEFT,
    ENEMY_POS_FRONT,
    ENEMY_POS_FRONT_RIGHT,
    ENEMY_POS_LEFT,
    ENEMY_POS_RIGHT,
    ENEMY_POS_FRONT_ALL
} enemy_pos_e;

typedef enum {
    ENEMY_RANGE_NONE = 0,
    ENEMY_RANGE_CLOSE, /* < 200 mm */
    ENEMY_RANGE_MID,   /* 200..450 mm */
    ENEMY_RANGE_FAR    /* 450..800 mm */
} enemy_range_e;

struct enemy {
    enemy_pos_e position;
    enemy_range_e range;
};

void enemy_init(void);
struct enemy enemy_get(void);
bool enemy_detected(const struct enemy *e);
bool enemy_at_front(const struct enemy *e);
bool enemy_at_left(const struct enemy *e);
bool enemy_at_right(const struct enemy *e);

#endif
