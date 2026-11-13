/* src/app/enemy.c */
#include "app/enemy.h"
#include "drivers/vl53l0x.h"
#include "common/assert_handler.h"

#define RANGE_MAX_DOHYO_MM (750U)
#define RANGE_CLOSE_MM     (200U)
#define RANGE_MID_MM       (450U)

void enemy_init(void) {
    bool ok = vl53l0x_init();
    ASSERT(ok);
}

struct enemy enemy_get(void) {
    vl53l0x_ranges_t r;
    bool fresh = false;
    vl53l0x_read_range_multiple(r, &fresh);

    bool f = r[VL53L0X_IDX_FRONT] < RANGE_MAX_DOHYO_MM;
    bool l = r[VL53L0X_IDX_LEFT]  < RANGE_MAX_DOHYO_MM;
    bool rt= r[VL53L0X_IDX_RIGHT] < RANGE_MAX_DOHYO_MM;

    struct enemy e = { ENEMY_POS_NONE, ENEMY_RANGE_NONE };
    uint16_t min_d = VL53L0X_OUT_OF_RANGE;

    if (f && l && rt)     { e.position = ENEMY_POS_FRONT_ALL;   min_d = r[VL53L0X_IDX_FRONT]; }
    else if (f && l)      { e.position = ENEMY_POS_FRONT_LEFT;  min_d = r[VL53L0X_IDX_FRONT]; }
    else if (f && rt)     { e.position = ENEMY_POS_FRONT_RIGHT; min_d = r[VL53L0X_IDX_FRONT]; }
    else if (f)           { e.position = ENEMY_POS_FRONT;       min_d = r[VL53L0X_IDX_FRONT]; }
    else if (l)           { e.position = ENEMY_POS_LEFT;        min_d = r[VL53L0X_IDX_LEFT];  }
    else if (rt)          { e.position = ENEMY_POS_RIGHT;       min_d = r[VL53L0X_IDX_RIGHT]; }

    if (e.position != ENEMY_POS_NONE) {
        if (min_d < RANGE_CLOSE_MM)    { e.range = ENEMY_RANGE_CLOSE; }
        else if (min_d < RANGE_MID_MM) { e.range = ENEMY_RANGE_MID;   }
        else                           { e.range = ENEMY_RANGE_FAR;   }
    }
    return e;
}

bool enemy_detected(const struct enemy *e) { return e->position != ENEMY_POS_NONE; }
bool enemy_at_front(const struct enemy *e) {
    return e->position == ENEMY_POS_FRONT || e->position == ENEMY_POS_FRONT_ALL;
}
bool enemy_at_left(const struct enemy *e) {
    return e->position == ENEMY_POS_LEFT || e->position == ENEMY_POS_FRONT_LEFT;
}
bool enemy_at_right(const struct enemy *e) {
    return e->position == ENEMY_POS_RIGHT || e->position == ENEMY_POS_FRONT_RIGHT;
}
