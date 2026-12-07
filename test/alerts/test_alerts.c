#include <assert.h>
#include <string.h>

#include "obc_alerts.h"
#include "obc_gs_telemetry_pack.h"
#include "obc_gs_telemetry_unpack.h"
#include "obc_time.h"
#include "telemetry_manager.h"

static telemetry_data_t queued;
static unsigned calls;
static obc_error_code_t queue_result;
uint32_t getCurrentUnixTime(void) { return 0x12345678U; }
obc_error_code_t addTelemetryData(telemetry_data_t *data) {
  queued = *data;
  calls++;
  return queue_result;
}

int main(void) {
  for (unsigned id = 0; id < ALERT_ID_COUNT; ++id) {
    for (unsigned state = 0; state <= 1; ++state) {
      for (size_t length = 0; length <= ALERT_DATA_MAX_SIZE; ++length) {
        uint8_t context[ALERT_DATA_MAX_SIZE];
        for (size_t i = 0; i < sizeof(context); ++i) context[i] = (uint8_t)i;
        assert(SetAlert((AlertID)id, (Status)state, length ? context : NULL, length) == OBC_ERR_CODE_SUCCESS);
        memset(context, 0xFF, sizeof(context));
        assert(queued.id == TELEM_ALERT && queued.timestamp == 0x12345678U);
        for (size_t i = 0; i < ALERT_DATA_MAX_SIZE; ++i) assert(queued.alert.data[i] == (i < length ? i : 0));
        uint8_t wire[MAX_TELEMETRY_DATA_SIZE] = {0};
        uint32_t written = 0, offset = 0;
        assert(packTelemetry(&queued, wire, sizeof(wire), &written) == OBC_GS_ERR_CODE_SUCCESS);
        assert(written == 24 && wire[0] == TELEM_ALERT);
        assert(wire[1] == 0x12 && wire[2] == 0x34 && wire[3] == 0x56 && wire[4] == 0x78);
        assert(wire[5] == id && wire[6] == state && wire[7] == length);
        telemetry_data_t decoded = {0};
        assert(unpackTelemetry(wire, &offset, &decoded) == OBC_GS_ERR_CODE_SUCCESS);
        assert(offset == written && decoded.timestamp == queued.timestamp);
        assert(decoded.alert.alert_id == id && decoded.alert.status == state && decoded.alert.data_len == length);
        assert(memcmp(decoded.alert.data, queued.alert.data, ALERT_DATA_MAX_SIZE) == 0);
      }
    }
  }
  unsigned before = calls;
  assert(SetAlert((AlertID)-1, SET, NULL, 0) == OBC_ERR_CODE_INVALID_ARG);
  assert(SetAlert(ALERT_ID_COUNT, SET, NULL, 0) == OBC_ERR_CODE_INVALID_ARG);
  assert(SetAlert(UnderVoltageAlert, (Status)2, NULL, 0) == OBC_ERR_CODE_INVALID_ARG);
  assert(SetAlert(UnderVoltageAlert, SET, NULL, 1) == OBC_ERR_CODE_INVALID_ARG);
  uint8_t data[ALERT_DATA_MAX_SIZE + 1] = {0};
  assert(SetAlert(UnderVoltageAlert, SET, data, sizeof(data)) == OBC_ERR_CODE_INVALID_ARG);
  assert(calls == before);
  queue_result = OBC_ERR_CODE_QUEUE_FULL;
  assert(SetAlert(UnderVoltageAlert, SET, NULL, 0) == queue_result);
  queue_result = OBC_ERR_CODE_INVALID_STATE;
  assert(SetAlert(UnderVoltageAlert, CLEARED, NULL, 0) == queue_result);
  uint8_t wire[MAX_TELEMETRY_DATA_SIZE] = {0};
  uint32_t written = 0;
  queued.id = (telemetry_data_id_t)255;
  assert(packTelemetry(&queued, wire, sizeof(wire), &written) == OBC_GS_ERR_CODE_INVALID_ARG);
  queued.id = TELEM_ALERT;
  queued.alert.data_len = ALERT_DATA_MAX_SIZE + 1;
  assert(packTelemetry(&queued, wire, sizeof(wire), &written) == OBC_GS_ERR_CODE_INVALID_ARG);
  queued.alert.data_len = 0;
  assert(packTelemetry(&queued, wire, 1, &written) == OBC_GS_ERR_CODE_BUFF_TOO_SMALL);
  assert(packTelemetry(&queued, wire, sizeof(wire), &written) == OBC_GS_ERR_CODE_SUCCESS);
  for (unsigned field = 5; field <= 7; ++field) {
    uint8_t saved = wire[field];
    wire[field] = 255;
    uint32_t offset = 0;
    telemetry_data_t decoded = {0};
    assert(unpackTelemetry(wire, &offset, &decoded) == OBC_GS_ERR_CODE_INVALID_ARG);
    wire[field] = saved;
  }
  return 0;
}
