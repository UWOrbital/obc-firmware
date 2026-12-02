#include "obc_alerts.h"

#include <string.h>

#include "obc_time.h"
#include "telemetry_manager.h"

obc_error_code_t SetAlert(AlertID alert_id, Status status, const void *data, size_t data_len) {
  if ((unsigned)alert_id >= ALERT_ID_COUNT || (status != CLEARED && status != SET) || data_len > ALERT_DATA_MAX_SIZE ||
      (data_len != 0 && data == NULL)) {
    return OBC_ERR_CODE_INVALID_ARG;
  }

  telemetry_data_t message = {0};
  message.id = TELEM_ALERT;
  message.timestamp = getCurrentUnixTime();
  message.alert.alert_id = alert_id;
  message.alert.status = status;
  message.alert.data_len = (uint8_t)data_len;
  if (data_len != 0) {
    memcpy(message.alert.data, data, data_len);
  }
  return addTelemetryData(&message);
}
