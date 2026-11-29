/* src/app/state_machine.c */
#include "app/state_common.h"
#include "app/drive.h"
#include "app/input_history.h"
#include "app/state_retreat.h"
#include "common/ring_buffer.h"
#include "common/assert_handler.h"
#include "common/defines.h"

/* Search timeouts from Episode #27 */
#define SEARCH_STATE_ROTATE_TIMEOUT_MS (400U)
#define SEARCH_STATE_FORWARD_TIMEOUT_MS (3000U)

/* --- Substate data structures (Search, Attack). Retreat is in state_retreat.c --- */
typedef enum {
    SEARCH_STATE_ROTATE,
    SEARCH_STATE_FORWARD
} search_state_e;
typedef enum {
    ATTACK_STATE_FORWARD,
    ATTACK_STATE_LEFT,
    ATTACK_STATE_RIGHT
} attack_state_e;

struct state_machine_data
{
    state_e state;
    struct state_common_data common;
    timer_t timer;
    state_event_e internal_event;
    search_state_e search_substate;
    attack_state_e attack_substate;
    struct state_retreat_data retreat;
    struct ring_buffer input_history;
};

struct state_transition
{
    state_e from;
    state_event_e event;
    state_e to;
};

/* Exact transition table from Episode #26 [00:21:24] */
static const struct state_transition state_transitions[] = {
    { STATE_WAIT, STATE_EVENT_NONE, STATE_WAIT },
    { STATE_WAIT, STATE_EVENT_LINE, STATE_WAIT },
    { STATE_WAIT, STATE_EVENT_ENEMY, STATE_WAIT },
    { STATE_WAIT, STATE_EVENT_COMMAND, STATE_SEARCH },
    { STATE_SEARCH, STATE_EVENT_NONE, STATE_SEARCH },
    { STATE_SEARCH, STATE_EVENT_TIMOUT, STATE_SEARCH },
    { STATE_SEARCH, STATE_EVENT_ENEMY, STATE_ATTACK },
    { STATE_SEARCH, STATE_EVENT_LINE, STATE_RETREAT },
    { STATE_SEARCH, STATE_EVENT_COMMAND, STATE_MANUAL },
    { STATE_ATTACK, STATE_EVENT_ENEMY, STATE_ATTACK },
    { STATE_ATTACK, STATE_EVENT_LINE, STATE_RETREAT },
    { STATE_ATTACK, STATE_EVENT_NONE, STATE_SEARCH },
    { STATE_ATTACK, STATE_EVENT_TIMOUT, STATE_SEARCH },
    { STATE_ATTACK, STATE_EVENT_COMMAND, STATE_MANUAL },
    { STATE_RETREAT, STATE_EVENT_LINE, STATE_RETREAT },
    { STATE_RETREAT, STATE_EVENT_FINISHED, STATE_SEARCH },
    { STATE_RETREAT, STATE_EVENT_TIMOUT, STATE_RETREAT },
    { STATE_RETREAT, STATE_EVENT_ENEMY, STATE_RETREAT },
    { STATE_RETREAT, STATE_EVENT_NONE, STATE_RETREAT },
    { STATE_RETREAT, STATE_EVENT_COMMAND, STATE_MANUAL },
    { STATE_MANUAL, STATE_EVENT_COMMAND, STATE_MANUAL },
    { STATE_MANUAL, STATE_EVENT_NONE, STATE_MANUAL },
    { STATE_MANUAL, STATE_EVENT_LINE, STATE_MANUAL },
    { STATE_MANUAL, STATE_EVENT_ENEMY, STATE_MANUAL },
};

void state_machine_post_internal_event(struct state_machine_data *d, state_event_e ev)
{
    ASSERT(d->internal_event == STATE_EVENT_NONE);
    d->internal_event = ev;
}

static void state_search_enter(struct state_machine_data *d, state_e from, state_event_e ev)
{
    if (from == STATE_SEARCH && ev == STATE_EVENT_NONE) {
        return;
    }
    if (from == STATE_SEARCH && ev == STATE_EVENT_TIMOUT) {
        d->search_substate = (d->search_substate == SEARCH_STATE_ROTATE) ? SEARCH_STATE_FORWARD
                                                                         : SEARCH_STATE_ROTATE;
    } else if (from == STATE_RETREAT) {
        d->search_substate = SEARCH_STATE_ROTATE; /* Break out of back-and-forth loop [00:40:26] */
    }
    if (d->search_substate == SEARCH_STATE_ROTATE) {
        /* Rotate toward the side where the enemy was last seen [Episode #27] */
        const struct enemy last_enemy = input_history_last_directed_enemy(&d->input_history);
        if (enemy_at_right(&last_enemy)) {
            drive_set(DRIVE_DIR_ROTATE_RIGHT, DRIVE_SPEED_FAST);
        } else {
            drive_set(DRIVE_DIR_ROTATE_LEFT, DRIVE_SPEED_FAST);
        }
        timer_start(&d->timer, SEARCH_STATE_ROTATE_TIMEOUT_MS);
    } else {
        drive_set(DRIVE_DIR_FORWARD, DRIVE_SPEED_FAST);
        timer_start(&d->timer, SEARCH_STATE_FORWARD_TIMEOUT_MS);
    }
}

static void state_attack_enter(struct state_machine_data *d, state_e from, state_event_e ev)
{
    UNUSED(from);
    UNUSED(ev);
    if (enemy_at_front(&d->common.enemy)) {
        drive_set(DRIVE_DIR_FORWARD, DRIVE_SPEED_MAX);
    } else if (enemy_at_left(&d->common.enemy)) {
        drive_set(DRIVE_DIR_ARCTURN_MID_LEFT, DRIVE_SPEED_FAST);
    } else {
        drive_set(DRIVE_DIR_ARCTURN_MID_RIGHT, DRIVE_SPEED_FAST);
    }
    timer_start(&d->timer, 5000U);
}

static void state_manual_enter(struct state_machine_data *d, state_event_e ev)
{
    if (ev != STATE_EVENT_COMMAND) {
        return;
    }
    switch (d->common.cmd) {
    case IR_CMD_UP:
        drive_set(DRIVE_DIR_FORWARD, DRIVE_SPEED_FAST);
        break;
    case IR_CMD_DOWN:
        drive_set(DRIVE_DIR_REVERSE, DRIVE_SPEED_FAST);
        break;
    case IR_CMD_LEFT:
        drive_set(DRIVE_DIR_ROTATE_LEFT, DRIVE_SPEED_FAST);
        break;
    case IR_CMD_RIGHT:
        drive_set(DRIVE_DIR_ROTATE_RIGHT, DRIVE_SPEED_FAST);
        break;
    default:
        drive_stop();
        break;
    }
}

static state_event_e process_input(struct state_machine_data *d)
{
    d->common.enemy = enemy_get();
    d->common.line = line_get();
    d->common.cmd = ir_remote_get_cmd();
    const struct input input = { .enemy = d->common.enemy, .line = d->common.line };
    input_history_save(&d->input_history, &input);

    if (d->common.cmd != IR_CMD_NONE) {
        return STATE_EVENT_COMMAND;
    }
    if (d->internal_event != STATE_EVENT_NONE) {
        state_event_e ev = d->internal_event;
        d->internal_event = STATE_EVENT_NONE;
        return ev;
    }
    if (timer_timed_out(&d->timer)) {
        timer_clear(&d->timer);
        return STATE_EVENT_TIMOUT;
    }
    if (d->common.line != LINE_NONE) {
        return STATE_EVENT_LINE;
    }
    if (enemy_detected(&d->common.enemy)) {
        return STATE_EVENT_ENEMY;
    }
    return STATE_EVENT_NONE;
}

void state_machine_run(void)
{
    drive_init();
    line_init();
    enemy_init();
    ir_remote_init();

    /* Storage for the input history ring buffer */
    static uint8_t input_history_buffer[INPUT_HISTORY_SIZE * sizeof(struct input)];

    struct state_machine_data d = { .state = STATE_WAIT, .internal_event = STATE_EVENT_NONE };
    d.common.sm_data = &d;
    d.common.timer = &d.timer;
    d.input_history.buffer = input_history_buffer;
    d.input_history.elem_size = sizeof(struct input);
    d.input_history.size = INPUT_HISTORY_SIZE;
    d.common.input_history = &d.input_history;
    d.retreat.common = &d.common;
    state_retreat_init(&d.retreat);

    while (1) {
        state_event_e ev = process_input(&d);
        for (unsigned i = 0; i < ARRAY_SIZE(state_transitions); i++) {
            if (state_transitions[i].from == d.state && state_transitions[i].event == ev) {
                state_e next = state_transitions[i].to;
                if (next != d.state) {
                    timer_clear(&d.timer);
                }
                switch (next) {
                case STATE_WAIT:
                    drive_stop();
                    break;
                case STATE_SEARCH:
                    state_search_enter(&d, d.state, ev);
                    break;
                case STATE_ATTACK:
                    state_attack_enter(&d, d.state, ev);
                    break;
                case STATE_RETREAT:
                    state_retreat_enter(&d.retreat, d.state, ev);
                    break;
                case STATE_MANUAL:
                    state_manual_enter(&d, ev);
                    break;
                }
                d.state = next;
                break;
            }
        }
    }
}
