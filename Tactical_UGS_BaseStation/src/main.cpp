#include <Arduino.h>
#include<esp_now.h>
#include<WiFi.h>
//#include <SPI.h>
//#include <RadioLib.h>

/*#define LORA_SCK    12
#define LORA_MISO   13
#define LORA_MOSI   11
#define LORA_CS     10
#define LORA_RST    14
#define LORA_DIO0   2
#define SYNC_BYTE   0xAA

SX1278 radio = new Module(LORA_CS, LORA_DIO0, LORA_RST, -1);*/
#define SYNC_BYTE   0xAA

#pragma pack(push, 1)
struct TacticalTelemetryPacket {
    uint8_t  node_id;
    uint32_t timestamp_ms;
    uint16_t adc_peak_mv;
    float    kurtosis_val;
    float    peak_thermal_c;
    uint8_t  centroid_x;
    uint8_t  centroid_y;
    uint8_t  status_flags;
};
#pragma pack(pop)

// Callback: Fires automatically whenever Field Node sends an ESP-NOW packet
// Updated for ESP32 Arduino Core v3.x (PlatformIO latest espressif32)
void OnDataRecv(const esp_now_recv_info_t *esp_now_info, const uint8_t *incomingData, int len) {
    if (len == sizeof(TacticalTelemetryPacket)) {
        Serial.write(SYNC_BYTE);
        Serial.write(incomingData, sizeof(TacticalTelemetryPacket));
        Serial.flush();
    }
}
void setup() {
   Serial.begin(115200);
   /*
    SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);

    int state = radio.begin(433.0, 125.0, 9, 7, 0x12, 17);
    if (state != RADIOLIB_ERR_NONE) {
        Serial.printf("[BASE] LoRa error: %d\n", state);
    } else {
        Serial.println("[BASE] Gateway Online.");
    }*/
   WiFi.mode(WIFI_STA);
    if (esp_now_init() != ESP_OK) {
        Serial.println("[BASE] ESP-NOW Init Failed!");
        return;
    }
    esp_now_register_recv_cb(OnDataRecv);
    Serial.println("[BASE] ESP-NOW Gateway Online.");
}

void loop() {
   /* TacticalTelemetryPacket packet;
    int state = radio.receive((uint8_t*)&packet, sizeof(TacticalTelemetryPacket));

    if (state == RADIOLIB_ERR_NONE) {
        Serial.write(SYNC_BYTE);
        Serial.write((uint8_t*)&packet, sizeof(TacticalTelemetryPacket));
        Serial.flush();
}*/
    
    delay(5);
}