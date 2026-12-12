#include "feedback.h"
#include "app_state.h"
#include "board_if.h"
#include "app_config.h"
#include <stdbool.h>
static uint32_t last_sample_ms;
static bool ever_sampled;
static void update_status(uint32_t status) {
    if (g_app.pot_status != status) {
        g_app.pot_status = status;
        g_app.pot_status_updated = true;
    }
    g_app.telemetry_data_valid = (status == 0u);
}
void Feedback_Init(void) {
    last_sample_ms = Board_Millis();
    ever_sampled = false;
}
void Feedback_Task(void) {
    if (g_app.adc_reinit_request) {
        (void)Board_RestartADC();
        g_app.adc_reinit_request = false;
        ever_sampled = false;
    }
    uint16_t adc[APP_MOTORS];
    if (Board_GetAdcSet(adc)) {
        uint32_t faults = 0u;
        for (unsigned i = 0; i < APP_MOTORS; ++i) {
            const unsigned lo = APP_POT_ADC_MIN[i], hi = APP_POT_ADC_MAX[i];
            bool valid = APP_POT_CALIBRATION_READY && (hi > lo) &&
                         (adc[i] >= lo) && (adc[i] <= hi);
            g_app.angle_valid[i] = valid;
            if (valid) {
                const float f = (float)((int32_t)adc[i] - (int32_t)lo) / (float)(hi - lo);
                g_app.angle_actual[i] = APP_POT_DEG_MIN[i] +
                    f * (APP_POT_DEG_MAX[i] - APP_POT_DEG_MIN[i]);
            } else {
                faults |= 1u << i;
                /* Keep previous angle_actual; do NOT invent a reading. */
            }
        }
        update_status(faults);
        g_app.feedback_updated = true;
        ever_sampled = true;
        last_sample_ms = Board_Millis();
    } else if (!ever_sampled ||
               (uint32_t)(Board_Millis() - last_sample_ms) >= APP_ADC_TIMEOUT_MS) {
        for (unsigned i = 0; i < APP_MOTORS; ++i) g_app.angle_valid[i] = false;
        update_status((1u << APP_MOTORS) - 1u);
    }
}
