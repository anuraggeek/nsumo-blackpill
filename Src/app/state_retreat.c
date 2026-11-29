/* src/app/state_retreat.c */
#include "app/state_retreat.h"
#include "app/drive.h"
#include "app/timer.h"
#include "common/assert_handler.h"
#include <stdbool.h>

#define MOVE_MAX_CNT (3U)

struct move
{
    drive_dir_e dir;
    drive_speed_e speed;
    uint16_t duration_ms;
};

struct retreat_state
{
    struct move moves[MOVE_MAX_CNT];
    uint8_t move_cnt;
};

/* Each retreat state is a short sequence of timed moves */
static const struct retreat_state retreat_states[] = {
    [RETREAT_STATE_REVERSE] = {
        .move_cnt = 1,
        .moves = { { DRIVE_DIR_REVERSE, DRIVE_SPEED_MAX, 300 } },
    },
    [RETREAT_STATE_FORWARD] = {
        .move_cnt = 1,
        .moves = { { DRIVE_DIR_FORWARD, DRIVE_SPEED_FAST, 300 } },
    },
    [RETREAT_STATE_ROTATE_LEFT] = {
        .move_cnt = 1,
        .moves = { { DRIVE_DIR_ROTATE_LEFT, DRIVE_SPEED_FAST, 150 } },
    },
    [RETREAT_STATE_ROTATE_RIGHT] = {
        .move_cnt = 1,
        .moves = { { DRIVE_DIR_ROTATE_RIGHT, DRIVE_SPEED_FAST, 150 } },
    },
    [RETREAT_STATE_ARCTURN_LEFT] = {
        .move_cnt = 1,
        .moves = { { DRIVE_DIR_ARCTURN_SHARP_LEFT, DRIVE_SPEED_MAX, 150 } },
    },
    [RETREAT_STATE_ARCTURN_RIGHT] = {
        .move_cnt = 1,
        .moves = { { DRIVE_DIR_ARCTURN_SHARP_RIGHT, DRIVE_SPEED_MAX, 150 } },
    },
    /* Back off, then turn so the robot ends up facing the enemy on its left */
    [RETREAT_STATE_ALIGN_LEFT] = {
        .move_cnt = 3,
        .moves = {
            { DRIVE_DIR_REVERSE, DRIVE_SPEED_MAX, 300 },
            { DRIVE_DIR_ARCTURN_SHARP_LEFT, DRIVE_SPEED_MAX, 250 },
            { DRIVE_DIR_ARCTURN_MID_RIGHT, DRIVE_SPEED_MAX, 300 },
        },
    },
    /* Back off, then turn so the robot ends up facing the enemy on its right */
    [RETREAT_STATE_ALIGN_RIGHT] = {
        .move_cnt = 3,
        .moves = {
            { DRIVE_DIR_REVERSE, DRIVE_SPEED_MAX, 300 },
            { DRIVE_DIR_ARCTURN_SHARP_RIGHT, DRIVE_SPEED_MAX, 250 },
            { DRIVE_DIR_ARCTURN_MID_LEFT, DRIVE_SPEED_MAX, 300 },
        },
    },
};

static bool retreat_state_done(const struct state_retreat_data *data)
{
    return data->move_idx >= retreat_states[data->state].move_cnt;
}

static const struct move *current_move(const struct state_retreat_data *data)
{
    return &retreat_states[data->state].moves[data->move_idx];
}

static retreat_state_e next_retreat_state(const struct state_retreat_data *data)
{
    const struct enemy *enemy = &data->common->enemy;
    switch (data->common->line) {
    case LINE_FRONT_LEFT:
        if (enemy_at_right(enemy) || enemy_at_front(enemy)) {
            return RETREAT_STATE_ALIGN_RIGHT;
        } else if (enemy_at_left(enemy)) {
            return RETREAT_STATE_ALIGN_LEFT;
        }
        return RETREAT_STATE_REVERSE;
    case LINE_FRONT_RIGHT:
        if (enemy_at_left(enemy) || enemy_at_front(enemy)) {
            return RETREAT_STATE_ALIGN_LEFT;
        } else if (enemy_at_right(enemy)) {
            return RETREAT_STATE_ALIGN_RIGHT;
        }
        return RETREAT_STATE_REVERSE;
    case LINE_BACK_LEFT:
        if (current_move(data)->dir == DRIVE_DIR_REVERSE) {
            /* Reversed into the line with the back left corner: the line is to the left */
            return RETREAT_STATE_ARCTURN_RIGHT;
        } else if (data->state == RETREAT_STATE_ARCTURN_RIGHT) {
            /* Still detecting the line to the left, keep arc-turning */
            return RETREAT_STATE_ARCTURN_RIGHT;
        }
        return RETREAT_STATE_FORWARD;
    case LINE_BACK_RIGHT:
        if (current_move(data)->dir == DRIVE_DIR_REVERSE) {
            /* Reversed into the line with the back right corner: the line is to the right */
            return RETREAT_STATE_ARCTURN_LEFT;
        } else if (data->state == RETREAT_STATE_ARCTURN_LEFT) {
            /* Still detecting the line to the right, keep arc-turning */
            return RETREAT_STATE_ARCTURN_LEFT;
        }
        return RETREAT_STATE_FORWARD;
    case LINE_FRONT:
        if (enemy_at_left(enemy)) {
            return RETREAT_STATE_ALIGN_LEFT;
        } else if (enemy_at_right(enemy)) {
            return RETREAT_STATE_ALIGN_RIGHT;
        }
        return RETREAT_STATE_REVERSE;
    case LINE_BACK:
        return RETREAT_STATE_FORWARD;
    case LINE_LEFT:
        return RETREAT_STATE_ARCTURN_RIGHT;
    case LINE_RIGHT:
        return RETREAT_STATE_ARCTURN_LEFT;
    case LINE_DIAGONAL_LEFT:
    case LINE_DIAGONAL_RIGHT:
        /* Ambiguous if the dohyo is in front or behind (line_get() never returns these) */
        ASSERT(0);
        break;
    case LINE_NONE:
        ASSERT(0);
        break;
    }
    return RETREAT_STATE_REVERSE;
}

static void start_retreat_move(const struct state_retreat_data *data)
{
    ASSERT(data->move_idx < retreat_states[data->state].move_cnt);
    const struct move *move = &retreat_states[data->state].moves[data->move_idx];
    timer_start(data->common->timer, move->duration_ms);
    drive_set(move->dir, move->speed);
}

static void state_retreat_run(struct state_retreat_data *data)
{
    /* Same order as the series: next_retreat_state() looks at the first move
     * of the retreat state we are coming from */
    data->move_idx = 0U;
    data->state = next_retreat_state(data);
    start_retreat_move(data);
}

void state_retreat_enter(struct state_retreat_data *data, state_e from, state_event_e event)
{
    switch (from) {
    case STATE_SEARCH:
    case STATE_ATTACK:
        /* Only a detected line takes us here from search or attack */
        ASSERT(event == STATE_EVENT_LINE);
        state_retreat_run(data);
        break;
    case STATE_RETREAT:
        switch (event) {
        case STATE_EVENT_LINE:
            /* Line detected again (or still): start over from the new situation */
            state_retreat_run(data);
            break;
        case STATE_EVENT_TIMOUT:
            /* Current move finished: start the next one, or leave the retreat state */
            data->move_idx++;
            if (retreat_state_done(data)) {
                state_machine_post_internal_event(data->common->sm_data, STATE_EVENT_FINISHED);
            } else {
                start_retreat_move(data);
            }
            break;
        case STATE_EVENT_ENEMY:
        case STATE_EVENT_NONE:
            /* Ignore the enemy while retreating */
            break;
        case STATE_EVENT_FINISHED:
        case STATE_EVENT_COMMAND:
            ASSERT(0);
            break;
        }
        break;
    case STATE_WAIT:
    case STATE_MANUAL:
        ASSERT(0);
        break;
    }
}

void state_retreat_init(struct state_retreat_data *data)
{
    data->state = RETREAT_STATE_REVERSE;
    data->move_idx = 0U;
}
