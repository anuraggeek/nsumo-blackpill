/* src/app/input_history.h */
#ifndef INPUT_HISTORY_H
#define INPUT_HISTORY_H

/* Remembers the last few things the robot saw (enemy and line), so the
 * search state can turn toward the side where the enemy was last seen.
 * Ported from the Artful Bytes series (Episode #27). */

#include "app/enemy.h"
#include "app/line.h"

/* Number of inputs remembered */
#define INPUT_HISTORY_SIZE (6U)

struct ring_buffer;

struct input
{
    struct enemy enemy;
    line_e line;
};

/* Saves the input unless nothing was detected or it equals the latest saved input */
void input_history_save(struct ring_buffer *history, const struct input *input);
/* Most recent enemy seen to the left or right (ENEMY_POS_NONE if there is none) */
struct enemy input_history_last_directed_enemy(const struct ring_buffer *history);

#endif
