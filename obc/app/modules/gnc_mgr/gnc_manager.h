#pragma once

#include "obc_errors.h"

#include <stdlib.h>
#include <stdint.h>

/**
 * @brief Set the GNC task period. Will be used for when we want to run GNC tasks more or less frequently (QEYnet
 * pointing, attitude adjustments)
 * @param periodMs period to set the GNC periodic task time to. Note that periodMS can be set to any value between
 * 0-50ms, but can only be increased by intervals of 50ms (e.g 100ms, 150ms, 200ms, ...)
 * @return OBC_ERR_CODE_SUCCESS on success, else an error code
 */
obc_error_code_t setGncTaskPeriod(uint16_t periodMs);

/**
 * @brief Start the magnetorquer commanding test. Safe to call from any task
 * (used by the CMD_GNC_MTQ_TEST_START command callback).
 *
 * The GNC task then repeats this cycle indefinitely, taking over the actuators
 * from the normal GNC pipeline:
 *   1. ramp the MTQ duty cycle from 0 % to +MTQ_TEST_MAX_DUTY_PERCENT (forward
 *      polarity) in MTQ_TEST_DUTY_STEP_PERCENT steps, MTQ_TEST_STEP_DELAY_MS apart
 *   2. hold for MTQ_TEST_HOLD_MS, then drop to 0 %
 *   3. ramp from 0 % to -MTQ_TEST_MAX_DUTY_PERCENT (reverse polarity) the same way
 *   4. hold for MTQ_TEST_HOLD_MS, drop to 0 % and start again from step 1
 *
 * With the values in gnc_manager.c: 0 -> +50 % in 5 % steps every 100 ms, hold
 * 5 s, 0 -> -50 %, hold 5 s, repeat.
 *
 * @return OBC_ERR_CODE_SUCCESS
 */
obc_error_code_t startGncMtqTest(void);

/**
 * @brief Stop the magnetorquer commanding test (CMD_GNC_MTQ_TEST_STOP command
 * callback). The GNC task puts the MTQ into standby (both bridge inputs low)
 * on its next cycle and resumes the normal GNC pipeline.
 *
 * @return OBC_ERR_CODE_SUCCESS
 */
obc_error_code_t stopGncMtqTest(void);
