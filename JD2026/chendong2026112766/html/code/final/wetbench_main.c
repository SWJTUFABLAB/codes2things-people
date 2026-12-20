/*
 * wetbench_main.c — STM32F103C8T6 (Blue Pill / Keil) wet-bench interlock
 *
 * Wiring:
 *   PA0 <- high-level M03 OUT       (3.3V, wet = LOW)
 *   PA1 <- low-level  M03 OUT       (3.3V, wet = LOW)
 *   PA2 -> TB6612FNG AIN1           (high = pump on; 10k pulldown to GND)
 *   PA3 -> active buzzer via 100-470 ohm to GND (high = on)
 *   PA9  -> USB-TTL RXD             (USART1 TX, 115200)
 *   PA10 <- USB-TTL TXD             (USART1 RX, 115200)
 *   PC13 onboard LED (active low): 0.5 s heartbeat
 *
 * TB6612: AIN2=GND, STBY=3.3V, PWMA=3.3V, VCC=3.3V, VM=5V (#44 pump),
 *         AO1/AO2 to pump, common GND with the Blue Pill.
 * No relay, no NPN.  ST-Link uses the 4-pin SWD header; BOOT0=BOOT1=0.
 */
#include <stdint.h>
#include <stdio.h>
#include "wetbench_hal.h"

#define PIN_HIGH_LEVEL   0u     /* PA0 */
#define PIN_LOW_LEVEL    1u     /* PA1 */

/* config */
#define SENSOR_DEBOUNCE_MS       250u
#define MAX_PUMP_ON_MS           300000u
#define LOW_LEVEL_ALARM_CONTINUOUS 0
#define LOW_ALARM_ON_MS          150u
#define LOW_ALARM_OFF_MS         850u
#define SERIAL_STATUS_INTERVAL_MS 2000u

typedef enum {
    ST_EMPTY = 0,
    ST_IDLE,
    ST_PUMPING,
    ST_FAULT_SENSOR,
    ST_FAULT_TIMEOUT
} state_t;

typedef enum {
    BS_NONE = 0,
    BS_BOOT,
    BS_START,
    BS_LOW_BURST,
    BS_LOW_CONT,
    BS_FAULT
} beep_source_t;

typedef struct {
    uint8_t  beeps_left;
    uint8_t  continuous;
    uint8_t  active;
    uint8_t  phase_on;
    uint16_t on_ms;
    uint16_t off_ms;
    uint32_t next_toggle_at;
} beep_t;

static state_t  state = ST_EMPTY;
static beep_t   beeper;
static beep_source_t beep_source = BS_NONE;

static uint8_t  high_stable = 0u;
static uint8_t  low_stable  = 0u;
static uint8_t  high_candidate = 0u;
static uint8_t  low_candidate  = 0u;
static uint32_t high_candidate_since = 0u;
static uint32_t low_candidate_since  = 0u;

static uint8_t  pump_on = 0u;
static uint32_t pump_started_at = 0u;
static uint32_t state_entered_at = 0u;
static uint32_t last_status_at = 0u;

static const char *state_name(state_t s)
{
    switch (s) {
        case ST_EMPTY:         return "EMPTY";
        case ST_IDLE:          return "IDLE";
        case ST_PUMPING:       return "PUMPING";
        case ST_FAULT_SENSOR:  return "FAULT_SENSOR";
        case ST_FAULT_TIMEOUT: return "FAULT_TIMEOUT";
    }
    return "?";
}

static void pump_set(uint8_t on)
{
    pump_on = on;
    hal_set_pump(on);
}

static void enter_state(state_t next, uint32_t now)
{
    if (state == next) return;
    state = next;
    state_entered_at = now;
    printf("[STATE] -> %s\r\n", state_name(next));
}

/* ------------------------- non-blocking buzzer ------------------------- */
static void beep_stop(void)
{
    beeper.active = 0u;
    beeper.continuous = 0u;
    beeper.beeps_left = 0u;
    beeper.phase_on = 0u;
    beep_source = BS_NONE;
    hal_set_buzzer(0u);
}

static void beep_start(uint8_t count, uint16_t on_ms, uint16_t off_ms,
                       uint8_t continuous, beep_source_t source)
{
    beeper.beeps_left = count;
    beeper.continuous = continuous;
    beeper.active = 1u;
    beeper.phase_on = 1u;
    beeper.on_ms = on_ms;
    beeper.off_ms = off_ms;
    beeper.next_toggle_at = hal_ms() + on_ms;
    beep_source = source;
    hal_set_buzzer(1u);
}

static void beep_update(uint32_t now)
{
    if (!beeper.active) {
        hal_set_buzzer(0u);
        return;
    }
    if ((int32_t)(now - beeper.next_toggle_at) < 0) return;

    if (beeper.phase_on) {
        beeper.phase_on = 0u;
        hal_set_buzzer(0u);
        if (!beeper.continuous) {
            if (beeper.beeps_left > 0u) beeper.beeps_left--;
            if (beeper.beeps_left == 0u) {
                beeper.active = 0u;
                beep_source = BS_NONE;
                return;
            }
        }
        beeper.next_toggle_at = now + beeper.off_ms;
    } else {
        beeper.phase_on = 1u;
        hal_set_buzzer(1u);
        beeper.next_toggle_at = now + beeper.on_ms;
    }
}

/* --------------------------- sensor debounce --------------------------- */
static void sensors_update(uint32_t now)
{
    uint8_t high_wet = hal_read_wet(PIN_HIGH_LEVEL);
    uint8_t low_wet  = hal_read_wet(PIN_LOW_LEVEL);

    if (high_wet != high_candidate) {
        high_candidate = high_wet;
        high_candidate_since = now;
    }
    if (low_wet != low_candidate) {
        low_candidate = low_wet;
        low_candidate_since = now;
    }
    if ((uint32_t)(now - high_candidate_since) >= SENSOR_DEBOUNCE_MS)
        high_stable = high_candidate;
    if ((uint32_t)(now - low_candidate_since) >= SENSOR_DEBOUNCE_MS)
        low_stable = low_candidate;
}

/* ---------------------------- faults / alarm --------------------------- */
static void start_sensor_fault(uint32_t now)
{
    pump_set(0u);
    enter_state(ST_FAULT_SENSOR, now);
    beep_start(0u, 180u, 180u, 1u, BS_FAULT);
    printf("[FAULT] H=WET & L=DRY -> pump inhibited. Check sensor order/wiring.\r\n");
}

static void start_timeout_fault(uint32_t now)
{
    pump_set(0u);
    enter_state(ST_FAULT_TIMEOUT, now);
    beep_start(0u, 180u, 180u, 1u, BS_FAULT);
    printf("[FAULT] Pump timeout -> stopped. Power-cycle to reset.\r\n");
}

/* ------------------------------ state machine -------------------------- */
static void handle_control(uint32_t now)
{
    if (state == ST_FAULT_TIMEOUT) {
        pump_set(0u);
        return;
    }

    /* Physically impossible combination: high wet but low dry. */
    if (high_stable && !low_stable) {
        if (state != ST_FAULT_SENSOR) {
            start_sensor_fault(now);
        } else {
            pump_set(0u);
        }
        return;
    }

    if (state == ST_FAULT_SENSOR) {
        if (beep_source == BS_FAULT) beep_stop();
        enter_state(low_stable ? ST_IDLE : ST_EMPTY, now);
    }

    switch (state) {
        case ST_EMPTY:
        case ST_IDLE:
            if (high_stable && low_stable) {
                pump_set(1u);
                pump_started_at = now;
                enter_state(ST_PUMPING, now);
                beep_start(1u, 80u, 80u, 0u, BS_START);
                printf("[PUMP] start: level above HIGH\r\n");
            } else if (state == ST_EMPTY && low_stable) {
                enter_state(ST_IDLE, now);
            } else if (state == ST_IDLE && !low_stable) {
                enter_state(ST_EMPTY, now);
            }
            break;

        case ST_PUMPING:
            if (!low_stable) {
                pump_set(0u);
                enter_state(ST_EMPTY, now);
                if (LOW_LEVEL_ALARM_CONTINUOUS) {
                    beep_start(0u, LOW_ALARM_ON_MS, LOW_ALARM_OFF_MS, 1u, BS_LOW_CONT);
                } else {
                    beep_start(3u, 100u, 120u, 0u, BS_LOW_BURST);
                }
                printf("[PUMP] stop: low level dry (dry-run protection)\r\n");
            } else if ((uint32_t)(now - pump_started_at) >= MAX_PUMP_ON_MS) {
                start_timeout_fault(now);
            }
            break;

        default:
            break;
    }

    if (LOW_LEVEL_ALARM_CONTINUOUS) {
        uint8_t low_dry_idle = ((state == ST_EMPTY || state == ST_IDLE) && !low_stable);
        if (low_dry_idle) {
            if (!beeper.active)
                beep_start(0u, LOW_ALARM_ON_MS, LOW_ALARM_OFF_MS, 1u, BS_LOW_CONT);
        } else if (beep_source == BS_LOW_CONT) {
            beep_stop();
        }
    }
}

static void print_status(uint32_t now, uint8_t force)
{
    if (!force && (uint32_t)(now - last_status_at) < SERIAL_STATUS_INTERVAL_MS)
        return;
    last_status_at = now;
    printf("t=%lums H=%s L=%s state=%s pump=%s buzzer=%s\r\n",
           (unsigned long)now,
           high_stable ? "WET" : "DRY",
           low_stable ? "WET" : "DRY",
           state_name(state),
           pump_on ? "ON" : "OFF",
           beeper.active ? "ON" : "OFF");
}

/* --------------------------------- main -------------------------------- */
int main(void)
{
    uint32_t now;
    uint8_t  led_on = 0u;
    uint32_t last_led_toggle = 0u;

    hal_init();
    hal_set_pump(0u);
    hal_set_buzzer(0u);

    printf("\r\n==============================================\r\n");
    printf(" STM32F103C8T6 Blue Pill wet-bench interlock\r\n");
    printf(" High M03 -> PA0  (wet=LOW, 3.3V)\r\n");
    printf(" Low  M03 -> PA1  (wet=LOW, 3.3V)\r\n");
    printf(" TB6612 AIN1 -> PA2 (pump on=HIGH)\r\n");
    printf(" Buzzer -> PA3 (active-high, series R)\r\n");
    printf(" Serial: PA9/PA10 @115200 (USART1) for USB-TTL logs\r\n");
    printf("==============================================\r\n");

    hal_delay_ms(400u);                 /* M03 power-up settling */

    high_stable = high_candidate = hal_read_wet(PIN_HIGH_LEVEL);
    low_stable  = low_candidate  = hal_read_wet(PIN_LOW_LEVEL);
    now = hal_ms();
    high_candidate_since = now;
    low_candidate_since = now;

    if (high_stable && !low_stable) {
        enter_state(ST_FAULT_SENSOR, now);
    } else if (low_stable) {
        enter_state(ST_IDLE, now);
    } else {
        enter_state(ST_EMPTY, now);
    }

    /* self-test beep; if initial conflict, override with fault tone */
    beep_start(1u, 180u, 100u, 0u, BS_BOOT);
    print_status(now, 1u);

    if (state == ST_FAULT_SENSOR) {
        beep_start(0u, 180u, 180u, 1u, BS_FAULT);
        printf("[FAULT] Initial H=WET & L=DRY. Pump inhibited.\r\n");
    }

    for (;;) {
        now = hal_ms();
        sensors_update(now);
        beep_update(now);
        handle_control(now);
        print_status(now, 0u);

        /* PC13 heartbeat every 500 ms (active-low LED) */
        if ((uint32_t)(now - last_led_toggle) >= 500u) {
            last_led_toggle = now;
            led_on = (uint8_t)!led_on;
            hal_set_led(led_on);
        }
    }
}
