/**
 * @file    menu.c
 * @brief   Parameter-edit menu with navigation alternation,
 *          "SEt" entry flash, blinking edit, and "SAvE" confirmation.
 *
 *   Three parameters:
 *     0: P.  1   Preweld / Pulse 1
 *     1: dLAy    Delay / Pause
 *     2: P.  2   Weld / Pulse 2
 *
 *   State flow:
 *     IDLE → NAV → ENTER_EDIT → EDIT → SAVE → NAV
 *       ^      |                          |
 *       |      +---- P42 / KEY long ------+
 *       +---------------------------------+
 *
 *   NAV     — encoder scrolls param names; idle 1s → alternates name/value
 *   ENTER   — "SEt" flash 500ms
 *   EDIT    — blinking value; encoder shows solid while turning
 *   SAVE    — "SAvE" flash 1000ms → back to NAV
 */

#include "spotwelder.h"
#include "timer.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "persist.h"

/* ---- value table (shared by all 3 parameters, in flash) ---- */
static const unsigned int value_table[26] = {
       0,   10,   20,   30,   40,   50,   60,   80,  100,  120,
     150,  200,  250,  300,  400,  500,  600,  800, 1000, 1200,
    1500, 2000, 2500, 3000, 4000, 5000
};
#define VALUE_COUNT  26

/* ---- parameter storage ----------------------------------------- */
static unsigned int  preweld_ms = 50;
static unsigned int  pause_ms   = 500;
static unsigned int  weld_ms    = 500;
static unsigned char table_idx[3] = {5, 15, 15};  /* value_table[5]=50, [15]=500 */

/* Display names — character codes for each parameter */
static const unsigned char name_chars[3][4] = {
    { CHAR_BLANK, CHAR_P, 1, CHAR_BLANK },         /* " P1 " */
    { CHAR_d,  CHAR_L, CHAR_A, CHAR_y },            /* "dLAy" */
    { CHAR_BLANK, CHAR_P, 2, CHAR_BLANK }          /* " P2 " */
};

/* DP bitmask — lower colon dot (bit 1) for P.1 / P.2 separator */
static const unsigned char name_dp[3] = { 2, 0, 2 };

/* ---- timing constants (milliseconds) --------------------------- */
#define NAV_IDLE_MS      1000   /* encoder idle before alternation  */
#define NAV_NAME_MS      1000   /* name duration during alternation */
#define NAV_VALUE_MS     2000   /* value duration during alternation */
#define NAV_CYCLE_MS     (NAV_NAME_MS + NAV_VALUE_MS)  /* 3000 */
#define ENTER_FLASH_MS    500   /* "SEt" display time              */
#define SAVE_FLASH_MS    1000   /* "SAvE" display time             */
#define EDIT_BLINK_ON     500   /* value visible during blink      */
#define EDIT_BLINK_OFF    250   /* value hidden during blink       */
#define EDIT_CYCLE_MS     (EDIT_BLINK_ON + EDIT_BLINK_OFF)  /* 750 */

/* ---- state machine ---------------------------------------------- */
typedef enum {
    ST_IDLE = 0,
    ST_NAV,            /* navigation/viewing with name/value alternation */
    ST_ENTER_EDIT,     /* "SEt" flash before editing                     */
    ST_EDIT,           /* editing with blinking value                    */
    ST_SAVE            /* "SAvE" flash after confirming                  */
} MenuState;

static MenuState     state;
static unsigned char current_param;       /* 0, 1, 2 */
static unsigned int  state_start_ms;      /* timer_ms() when state entered */
static unsigned int  last_encoder_ms;     /* last encoder movement time    */

/* ---- display helpers -------------------------------------------- */

static unsigned int param_value(void)
{
    return value_table[table_idx[current_param]];
}

static void set_param_index(signed char delta)
{
    signed short new_idx;

    new_idx = (signed short)table_idx[current_param] + delta;

    if (new_idx < 0) {
        new_idx = VALUE_COUNT - 1;
    } else if (new_idx >= (signed short)VALUE_COUNT) {
        new_idx = 0;
    }

    table_idx[current_param] = (unsigned char)new_idx;

    switch (current_param) {
        case 0: preweld_ms = value_table[new_idx]; break;
        case 1: pause_ms   = value_table[new_idx]; break;
        case 2: weld_ms    = value_table[new_idx]; break;
    }
}

static void show_name(void)
{
    display_string(name_chars[current_param], name_dp[current_param]);
}

static void show_value(void)
{
    display_number(param_value());
}

static void show_set(void)
{
    {
        unsigned char msg[4] = { CHAR_S, CHAR_E, CHAR_t, CHAR_BLANK };
        display_string(msg, 0);
    }
}

static void show_save(void)
{
    {
        unsigned char msg[4] = { CHAR_S, CHAR_A, CHAR_v, CHAR_E };
        display_string(msg, 0);
    }
}

static void show_blank(void)
{
    {
        unsigned char msg[4] = { CHAR_BLANK, CHAR_BLANK, CHAR_BLANK, CHAR_BLANK };
        display_string(msg, 0);
    }
}

/* ---- state runners ---------------------------------------------- */

static void nav_run(signed char enc, unsigned int now)
{
    /* Encoder: scroll parameter, show name solid, reset idle timer */
    if (enc != 0) {
        if (enc > 0 && current_param < 2) {
            current_param++;
        } else if (enc < 0 && current_param > 0) {
            current_param--;
        }
        show_name();
        last_encoder_ms = now;
    }

    /* After 1s idle: alternate name (1s) / value (2s) */
    {
        unsigned int idle_ms = (unsigned int)(now - last_encoder_ms);
        if (idle_ms >= NAV_IDLE_MS) {
            unsigned int phase = (idle_ms - NAV_IDLE_MS) % NAV_CYCLE_MS;
            if (phase < NAV_NAME_MS) {
                show_name();
            } else {
                show_value();
            }
        }
        /* else: keep showing whatever was last displayed (name from
           encoder move, or last alternation phase) */
    }

    /* KEY short → enter edit */
    if (input_key_short()) {
        state = ST_ENTER_EDIT;
        state_start_ms = now;
        show_set();
    }
}

static void enter_edit_run(unsigned int now)
{
    /* Wait for flash duration, then enter edit mode */
    if ((unsigned int)(now - state_start_ms) >= ENTER_FLASH_MS) {
        state = ST_EDIT;
        last_encoder_ms = now;
        show_value();
    }
    /* Ignore all inputs during this transitional state */
}

static void edit_run(signed char enc, unsigned int now)
{
    /* Encoder: adjust value, show solid, reset blink timer */
    if (enc != 0) {
        set_param_index(enc);
        show_value();
        last_encoder_ms = now;
    }

    /* Blink: solid for EDIT_BLINK_ON ms after last movement,
       then 500ms ON / 250ms OFF */
    {
        unsigned int elapsed = (unsigned int)(now - last_encoder_ms);
        if (elapsed < EDIT_BLINK_ON) {
            show_value();   /* solid while recently moved */
        } else {
            unsigned int phase = (elapsed - EDIT_BLINK_ON) % EDIT_CYCLE_MS;
            if (phase < EDIT_BLINK_ON) {
                show_value();
            } else {
                show_blank();
            }
        }
    }

    /* KEY short → save to flash and return to NAV */
    if (input_key_short()) {
        persist_save(table_idx);
        state = ST_SAVE;
        state_start_ms = now;
        show_save();
    }
}

static void save_run(unsigned int now)
{
    /* Wait for flash duration, then return to NAV */
    if ((unsigned int)(now - state_start_ms) >= SAVE_FLASH_MS) {
        state = ST_NAV;
        /* Start alternation immediately (not after 1s delay) */
        last_encoder_ms = now - NAV_IDLE_MS;
        show_name();
    }
    /* Ignore all inputs during this transitional state */
}

/* ---- public API ------------------------------------------------- */

void menu_init(void)
{
    state         = ST_IDLE;
    current_param = 0;

    /* Restore last saved parameters from flash (if any) */
    {
        unsigned char idx[3];
        if (persist_load(idx)) {
            table_idx[0] = idx[0];
            table_idx[1] = idx[1];
            table_idx[2] = idx[2];
            preweld_ms   = value_table[idx[0]];
            pause_ms     = value_table[idx[1]];
            weld_ms      = value_table[idx[2]];
        }
    }
}

void menu_enter(void)
{
    if (state != ST_IDLE) return;
    current_param   = 0;
    state           = ST_NAV;
    last_encoder_ms = timer_ms();
    show_name();
}

unsigned char menu_is_active(void)
{
    return (state != ST_IDLE);
}

void menu_exit(void)
{
    state = ST_IDLE;
}

void menu_run(void)
{
    signed char enc = input_enc_dir();
    unsigned int now = timer_ms();

    /* KEY long press exits from NAV or EDIT back to idle */
    if (input_key_long() &&
        (state == ST_NAV || state == ST_EDIT)) {
        state = ST_IDLE;
        return;
    }

    switch (state) {
        case ST_IDLE:       break;
        case ST_NAV:        nav_run(enc, now);        break;
        case ST_ENTER_EDIT: enter_edit_run(now);      break;
        case ST_EDIT:       edit_run(enc, now);       break;
        case ST_SAVE:       save_run(now);            break;
    }
}

/* ---- parameter accessors ---------------------------------------- */

unsigned int menu_get_preweld(void) { return preweld_ms; }
unsigned int menu_get_delay(void)   { return pause_ms;   }
unsigned int menu_get_weld(void)    { return weld_ms;    }
