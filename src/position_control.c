#include "position_control.h"
#include "app_config.h"
#include "app_state.h"
#include "board_if.h"
#include <math.h>
static float integral[APP_MOTORS];
static float old_error[APP_MOTORS];
static uint32_t last_cycle;
static bool was_active[APP_MOTORS];
static float limit(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
void PositionControl_Init(void) {
    last_cycle = Board_Millis();
    for (unsigned i = 0; i < APP_MOTORS; ++i) {
        integral[i] = old_error[i] = 0.0f;
        was_active[i] = false;
    }
}
void PositionControl_Task(void) {
    uint32_t now = Board_Millis();
    uint32_t elapsed = (uint32_t)(now - last_cycle);
    if (elapsed < APP_CONTROL_PERIOD_MS) return;
    last_cycle = now;
    const float dt = (float)elapsed * 0.001f;
    bool any_valid = false;
    for (unsigned i = 0; i < APP_MOTORS; ++i) {
        bool active = g_app.control_enable[i] && g_app.angle_valid[i] && g_app.have_valid_command;
        if (!active) {
            g_app.pwm_duty[i] = 0;
            integral[i] = old_error[i] = 0;
            was_active[i] = false;
            continue;
        }
        any_valid = true;
        const float err = g_app.angle_set[i] - g_app.angle_actual[i];
        if (!was_active[i]) { old_error[i] = err; was_active[i] = true; }
        const float diff = (err - old_error[i]) / dt;
        old_error[i] = err;
        const float tentative_i = limit(integral[i] + err * dt, -1.0f, 1.0f);
        const float raw = APP_PID_KP[i] * err + APP_PID_KI[i] * tentative_i + APP_PID_KD[i] * diff;
        /* Conditional integration (anti-windup). */
        if ((raw >= -1.0f && raw <= 1.0f) || (raw > 1.0f && err < 0) || (raw < -1.0f && err > 0))
            integral[i] = tentative_i;
        const float output = limit(APP_PID_KP[i] * err + APP_PID_KI[i] * integral[i] + APP_PID_KD[i] * diff,
                                   -1.0f, 1.0f);
        g_app.motor_dir[i] = output >= 0.0f;
        g_app.pwm_duty[i] = fabsf(output);
    }
    g_app.control_cmd_valid = any_valid;
    g_app.new_setpoint_flag = false;
    g_app.feedback_updated = false;
    g_app.control_permissions_updated = false;
    ++g_app.control_cycle_counter;
    g_app.control_cycle_done = true;
}
