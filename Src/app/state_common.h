/* src/app/state_common.h */

#ifndef STATE_COMMON_H
#define STATE_COMMON_H

#include "app/enemy.h"
#include "app/line.h"
#include "app/timer.h"
#include "drivers/ir_remote.h"

typedef enum {
    STATE_WAIT,
    STATE_SEARCH,
    STATE_ATTACK,
    STATE_RETREAT,
    STATE_MANUAL
} state_e;

typedef enum {
    STATE_EVENT_TIMOUT,
    STATE_EVENT_LINE,
    STATE_EVENT_ENEMY,
    STATE_EVENT_FINISHED,
    STATE_EVENT_COMMAND,
    STATE_EVENT_NONE
} state_event_e;

struct state_machine_data;
struct ring_buffer;

struct state_common_data
{
    struct state_machine_data *sm_data;
    timer_t *timer;
    struct enemy enemy;
    line_e line;
    ir_cmd_e cmd;
    struct ring_buffer *input_history; /* Last few inputs, see app/input_history.h */
};

void state_machine_post_internal_event(struct state_machine_data *data, state_event_e event);

#endif
