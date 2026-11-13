/* src/app/state_machine.c */
#include "app/state_common.h"
#include "app/drive.h"
#include "common/assert_handler.h"
#include "common/defines.h"

/* --- Substate data structures (Search, Attack, Retreat) --- */
typedef enum { SEARCH_STATE_ROTATE, SEARCH_STATE_FORWARD } search_state_e;
typedef enum { ATTACK_STATE_FORWARD, ATTACK_STATE_LEFT, ATTACK_STATE_RIGHT } attack_state_e;

struct state_machine_data {
    state_e state;
    struct state_common_data common;
    timer_t timer;
    state_event_e internal_event;
    search_state_e search_substate;
    attack_state_e attack_substate;
    uint8_t retreat_move_idx;
};

struct state_transition {
    state_e from;
    state_event_e event;
    state_e to;
};

/* Exact transition table from Episode #26 [00:21:24] */
static const struct state_transition state_transitions[] = {
    { STATE_WAIT,    STATE_EVENT_NONE,     STATE_WAIT    },
    { STATE_WAIT,    STATE_EVENT_LINE,     STATE_WAIT    },
    { STATE_WAIT,    STATE_EVENT_ENEMY,    STATE_WAIT    },
    { STATE_WAIT,    STATE_EVENT_COMMAND,  STATE_SEARCH  },
    { STATE_SEARCH,  STATE_EVENT_NONE,     STATE_SEARCH  },
    { STATE_SEARCH,  STATE_EVENT_TIMOUT,   STATE_SEARCH  },
    { STATE_SEARCH,  STATE_EVENT_ENEMY,    STATE_ATTACK  },
    { STATE_SEARCH,  STATE_EVENT_LINE,     STATE_RETREAT },
    { STATE_SEARCH,  STATE_EVENT_COMMAND,  STATE_MANUAL  },
    { STATE_ATTACK,  STATE_EVENT_ENEMY,    STATE_ATTACK  },
    { STATE_ATTACK,  STATE_EVENT_LINE,     STATE_RETREAT },
    { STATE_ATTACK,  STATE_EVENT_NONE,     STATE_SEARCH  },
    { STATE_ATTACK,  STATE_EVENT_TIMOUT,   STATE_SEARCH  },
    { STATE_ATTACK,  STATE_EVENT_COMMAND,  STATE_MANUAL  },
    { STATE_RETREAT, STATE_EVENT_LINE,     STATE_RETREAT },
    { STATE_RETREAT, STATE_EVENT_FINISHED,  STATE_SEARCH  },
    { STATE_RETREAT, STATE_EVENT_TIMOUT,   STATE_RETREAT },
    { STATE_RETREAT, STATE_EVENT_ENEMY,    STATE_RETREAT },
    { STATE_RETREAT, STATE_EVENT_NONE,     STATE_RETREAT },
    { STATE_RETREAT, STATE_EVENT_COMMAND,  STATE_MANUAL  },
    { STATE_MANUAL,  STATE_EVENT_COMMAND,  STATE_MANUAL  },
    { STATE_MANUAL,  STATE_EVENT_NONE,     STATE_MANUAL  },
    { STATE_MANUAL,  STATE_EVENT_LINE,     STATE_MANUAL  },
    { STATE_MANUAL,  STATE_EVENT_ENEMY,    STATE_MANUAL  },
};

void state_machine_post_internal_event(struct state_machine_data *d, state_event_e ev) {
    ASSERT(d->internal_event == STATE_EVENT_NONE);
    d->internal_event = ev;
}

static void state_search_enter(struct state_machine_data *d, state_e from, state_event_e ev) {
    if (from == STATE_SEARCH && ev == STATE_EVENT_NONE) { return; }
    if (from == STATE_SEARCH && ev == STATE_EVENT_TIMOUT) {
        d->search_substate = (d->search_substate == SEARCH_STATE_ROTATE)
                           ? SEARCH_STATE_FORWARD : SEARCH_STATE_ROTATE;
    } else if (from == STATE_RETREAT) {
        d->search_substate = SEARCH_STATE_ROTATE; /* Break out of back-and-forth loop [00:40:26] */
    }
    if (d->search_substate == SEARCH_STATE_ROTATE) {
        drive_set(DRIVE_DIR_ROTATE_LEFT, DRIVE_SPEED_SLOW);
        timer_start(&d->timer, 1000U);
    } else {
        drive_set(DRIVE_DIR_FORWARD, DRIVE_SPEED_FAST);
        timer_start(&d->timer, 3000U);
    }
}

static void state_attack_enter(struct state_machine_data *d, state_e from, state_event_e ev) {
    UNUSED(from); UNUSED(ev);
    if (enemy_at_front(&d->common.enemy)) {
        drive_set(DRIVE_DIR_FORWARD, DRIVE_SPEED_MAX);
    } else if (enemy_at_left(&d->common.enemy)) {
        drive_set(DRIVE_DIR_ARCTURN_MID_LEFT, DRIVE_SPEED_FAST);
    } else {
        drive_set(DRIVE_DIR_ARCTURN_MID_RIGHT, DRIVE_SPEED_FAST);
    }
    timer_start(&d->timer, 5000U);
}

static void state_retreat_enter(struct state_machine_data *d, state_e from, state_event_e ev) {
    if (from != STATE_RETREAT || ev == STATE_EVENT_LINE) {
        d->retreat_move_idx = 0U;
        if (d->common.line == LINE_BACK || d->common.line == LINE_BACK_LEFT || d->common.line == LINE_BACK_RIGHT) {
            drive_set(DRIVE_DIR_FORWARD, DRIVE_SPEED_MAX);
        } else {
            drive_set(DRIVE_DIR_REVERSE, DRIVE_SPEED_MAX);
        }
        timer_start(&d->timer, 300U); /* 300ms reverse burst [00:54:56] */
    } else if (ev == STATE_EVENT_TIMOUT) {
        d->retreat_move_idx++;
        if (d->retreat_move_idx == 1U) {
            drive_set(DRIVE_DIR_ROTATE_LEFT, DRIVE_SPEED_FAST);
            timer_start(&d->timer, 250U);
        } else {
            state_machine_post_internal_event(d, STATE_EVENT_FINISHED);
        }
    }
}

static void state_manual_enter(struct state_machine_data *d, state_event_e ev) {
    if (ev != STATE_EVENT_COMMAND) { return; }
    switch (d->common.cmd) {
    case IR_CMD_UP:    drive_set(DRIVE_DIR_FORWARD, DRIVE_SPEED_FAST);      break;
    case IR_CMD_DOWN:  drive_set(DRIVE_DIR_REVERSE, DRIVE_SPEED_FAST);      break;
    case IR_CMD_LEFT:  drive_set(DRIVE_DIR_ROTATE_LEFT, DRIVE_SPEED_FAST);  break;
    case IR_CMD_RIGHT: drive_set(DRIVE_DIR_ROTATE_RIGHT, DRIVE_SPEED_FAST); break;
    default:           drive_stop();                                        break;
    }
}

static state_event_e process_input(struct state_machine_data *d) {
    d->common.enemy = enemy_get();
    d->common.line  = line_get();
    d->common.cmd   = ir_remote_get_cmd();

    if (d->common.cmd != IR_CMD_NONE) { return STATE_EVENT_COMMAND; }
    if (d->internal_event != STATE_EVENT_NONE) {
        state_event_e ev = d->internal_event;
        d->internal_event = STATE_EVENT_NONE;
        return ev;
    }
    if (timer_timed_out(&d->timer)) {
        timer_clear(&d->timer);
        return STATE_EVENT_TIMOUT;
    }
    if (d->common.line != LINE_NONE)       { return STATE_EVENT_LINE; }
    if (enemy_detected(&d->common.enemy))  { return STATE_EVENT_ENEMY; }
    return STATE_EVENT_NONE;
}

void state_machine_run(void) {
    drive_init();
    line_init();
    enemy_init();
    ir_remote_init();

    struct state_machine_data d = { .state = STATE_WAIT, .internal_event = STATE_EVENT_NONE };
    d.common.sm_data = &d;
    d.common.timer   = &d.timer;

    while (1) {
        state_event_e ev = process_input(&d);
        for (unsigned i = 0; i < ARRAY_SIZE(state_transitions); i++) {
            if (state_transitions[i].from == d.state && state_transitions[i].event == ev) {
                state_e next = state_transitions[i].to;
                if (next != d.state) { timer_clear(&d.timer); }
                switch (next) {
                case STATE_WAIT:    drive_stop(); break;
                case STATE_SEARCH:  state_search_enter(&d, d.state, ev);  break;
                case STATE_ATTACK:  state_attack_enter(&d, d.state, ev);  break;
                case STATE_RETREAT: state_retreat_enter(&d, d.state, ev); break;
                case STATE_MANUAL:  state_manual_enter(&d, ev);           break;
                }
                d.state = next;
                break;
            }
        }
    }
}
