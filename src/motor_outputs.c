#include "motor_outputs.h"
#include "app_config.h"
#include "app_state.h"
#include "board_if.h"
static bool active_dir[APP_MOTORS];
static bool guard_active[APP_MOTORS];
static uint32_t guard_start[APP_MOTORS];
void MotorOutputs_Init(void) {
    for (unsigned i = 0; i < APP_MOTORS; ++i) {
        active_dir[i] = false;
        guard_active[i] = false;
        Board_SetMotor(i, 0, false);
    }
}
void MotorOutputs_Task(void) {
    const uint32_t now = Board_Millis();
    for (unsigned i = 0; i < APP_MOTORS; ++i) {
        const bool enabled = g_app.driver_enable[i] && g_app.control_cmd_valid;
        const float duty = enabled ? g_app.pwm_duty[i] : 0.0f;
        if (!enabled || duty <= 0.0f) {
            guard_active[i] = false;
            Board_SetMotor(i, 0.0f, active_dir[i]);
            continue;
        }
        if (g_app.motor_dir[i] != active_dir[i]) {
            if (!guard_active[i]) { guard_start[i] = now; guard_active[i] = true; }
            Board_SetMotor(i, 0.0f, active_dir[i]);
            if ((uint32_t)(now - guard_start[i]) < APP_DIR_GUARD_MS) continue;
            active_dir[i] = g_app.motor_dir[i];
            guard_active[i] = false;
        }
        Board_SetMotor(i, duty, active_dir[i]);
    }
    g_app.driver_permissions_updated = false;
}
