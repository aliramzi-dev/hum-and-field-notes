#include <esp_bt.h>
#include <esp_bt_main.h>
#include <esp_gap_ble_api.h>
#include <esp_gatts_api.h>

const int POT_PIN = 34;  // knob wiper, ADC1 input
const uint16_t SERVICE_UUID = 0x00FF;  // the folder
const uint16_t CHAR_UUID = 0xFF01;  // the file
const uint16_t CCCD_UUID = 0x2902;  // the notify switch

esp_gatt_if_t gattsIf = ESP_GATT_IF_NONE;
uint16_t connId = 0, serviceHandle = 0, charHandle = 0, cccdHandle = 0;
bool connected = false, notifyOn = false;
uint8_t valueBuf[8] = {'0'};
esp_ble_adv_params_t advParams = {};
esp_ble_adv_data_t advData = {};

void onGap(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param) {
  if (event == ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT) {
    esp_ble_gap_start_advertising(&advParams);  // start shouting: I am here
  }
}

void onGatts(esp_gatts_cb_event_t event, esp_gatt_if_t gif, esp_ble_gatts_cb_param_t *param) {
  if (event == ESP_GATTS_REG_EVT) {
    gattsIf = gif;
    esp_ble_gap_set_device_name("ESP32-Pot");  // the name the phone shows
    esp_ble_gap_config_adv_data(&advData);
    esp_gatt_srvc_id_t srv = {};
    srv.is_primary = true;
    srv.id.uuid.len = ESP_UUID_LEN_16;
    srv.id.uuid.uuid.uuid16 = SERVICE_UUID;
    esp_ble_gatts_create_service(gif, &srv, 4);  // service, char, value, notify switch
  } else if (event == ESP_GATTS_CREATE_EVT) {
    serviceHandle = param->create.service_handle;
    esp_ble_gatts_start_service(serviceHandle);
    esp_bt_uuid_t uuid = {};
    uuid.len = ESP_UUID_LEN_16;
    uuid.uuid.uuid16 = CHAR_UUID;
    esp_attr_value_t val = {};
    val.attr_max_len = 8;
    val.attr_len = 1;
    val.attr_value = valueBuf;
    esp_attr_control_t ctl = {};
    ctl.auto_rsp = ESP_GATT_AUTO_RSP;
    esp_ble_gatts_add_char(serviceHandle, &uuid, ESP_GATT_PERM_READ,
                           ESP_GATT_CHAR_PROP_BIT_READ | ESP_GATT_CHAR_PROP_BIT_NOTIFY, &val, &ctl);
  } else if (event == ESP_GATTS_ADD_CHAR_EVT) {
    charHandle = param->add_char.attr_handle;
    esp_bt_uuid_t uuid = {};
    uuid.len = ESP_UUID_LEN_16;
    uuid.uuid.uuid16 = CCCD_UUID;
    esp_ble_gatts_add_char_descr(serviceHandle, &uuid, ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, NULL, NULL);
  } else if (event == ESP_GATTS_ADD_CHAR_DESCR_EVT) {
    cccdHandle = param->add_char_descr.attr_handle;
  } else if (event == ESP_GATTS_CONNECT_EVT) {
    connId = param->connect.conn_id;
    connected = true;
  } else if (event == ESP_GATTS_DISCONNECT_EVT) {
    connected = false;
    notifyOn = false;
    esp_ble_gap_start_advertising(&advParams);  // let the phone find us again
  } else if (event == ESP_GATTS_WRITE_EVT) {
    if (param->write.handle == cccdHandle && param->write.len == 2) {
      notifyOn = (param->write.value[0] & 0x01);  // phone switched notify on or off
    }
    if (param->write.need_rsp) {
      esp_ble_gatts_send_response(gif, param->write.conn_id, param->write.trans_id, ESP_GATT_OK, NULL);
    }
  }
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);  // readings 0..4095
  esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  esp_bt_controller_init(&cfg);
  esp_bt_controller_enable(ESP_BT_MODE_BLE);
  esp_bluedroid_init();
  esp_bluedroid_enable();
  advParams.adv_int_min = 0x20;
  advParams.adv_int_max = 0x40;
  advParams.adv_type = ADV_TYPE_IND;
  advParams.own_addr_type = BLE_ADDR_TYPE_PUBLIC;
  advParams.channel_map = ADV_CHNL_ALL;
  advParams.adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY;
  advData.include_name = true;
  advData.flag = ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT;
  esp_ble_gap_register_callback(onGap);
  esp_ble_gatts_register_callback(onGatts);
  esp_ble_gatts_app_register(0);
}

void loop() {
  int raw = analogRead(POT_PIN);
  int percent = raw * 100 / 4095;
  int len = snprintf((char *)valueBuf, sizeof(valueBuf), "%d", percent);
  esp_ble_gatts_set_attr_value(charHandle, len, valueBuf);  // store in the file
  if (connected && notifyOn) {
    esp_ble_gatts_send_indicate(gattsIf, connId, charHandle, len, valueBuf, false);  // push to the phone
  }
  Serial.println(percent);
  delay(1000);  // one value per second
}
