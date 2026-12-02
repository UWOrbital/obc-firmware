#pragma once

#include <stddef.h>

#include "obc_errors.h"
#include "obc_gs_alerts.h"

#ifdef __cplusplus
extern "C" {
#endif

// Task-context API. Copies context before returning; NULL is valid for zero length.
// Every call emits a SET/CLEARED event, including repeated states. No local latch.
// Return queue failures to the caller so it can decide whether to retry.
obc_error_code_t SetAlert(AlertID alert_id, Status status, const void *data, size_t data_len);

#ifdef __cplusplus
}
#endif
