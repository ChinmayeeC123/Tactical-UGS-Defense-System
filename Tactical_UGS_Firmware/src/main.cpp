#include <Arduino.h>
#include<esp_now.h>
#include<WiFi.h>
/*#i8nclude <SPI.h>
#include <Wire.h>
#include <RadioLib.h>
#include <Adafruit_AMG88xx.h>*/

#include "config.h"
#include "dsp_kurtosis.h"
//#include "thermal_centroid.h"
// Base Station MAC Address: 58:2A:BD:D8:71:1C
uint8_t baseStationMAC[] = {0x58, 0x2A, 0xBD, 0xD8, 0x71, 0x1C};
esp_now_peer_info_t peerInfo;

// Hardware instances
//SX1278 radio = new Module(LORA_CS, LORA_DIO0, LORA_RST, -1);
//Adafruit_AMG88xx amg;

// Buffers and State
float seismicBuffer[SEISMIC_BUFFER_SIZE];
volatile bool tamperTriggered = false;
volatile bool motionWakeTriggered = false;

// Interrupt Service Routines
void IRAM_ATTR isrTamper() {
    tamperTriggered = true;
}

void IRAM_ATTR isrWake() {
    motionWakeTriggered = true;
}

// Zeroization Routine to clear volatile memory on tamper
void executeMemoryZeroization() {
    volatile uint8_t* ram_start = (volatile uint8_t*)0x3FC80000;
    for (size_t i = 0; i < 4096; i++) {
        ram_start[i] = 0xAA;
        ram_start[i] = 0x55;
        ram_start[i] = 0x00;
    }
}

void sendTelemetryAlert(TacticalTelemetryPacket& pkt) {
   // radio.transmit((uint8_t*)&pkt, sizeof(TacticalTelemetryPacket));
esp_err_t result = esp_now_send(baseStationMAC, (uint8_t*)&pkt, sizeof(TacticalTelemetryPacket));
    if (result == ESP_OK) {
        Serial.println("[ESP-NOW] Packet dispatched to Base Station.");
    } else {
        Serial.printf("[ESP-NOW] Send error: %d\n", result);
    }
}

void sampleSeismicWindow() {
    const uint32_t sampleIntervalUs = 1000000 / SEISMIC_SAMPLING_HZ;
    for (int i = 0; i < SEISMIC_BUFFER_SIZE; i++) {
        uint32_t tStart = micros();
        int raw_adc = analogRead(PIN_GEOPHONE_ADC);
        seismicBuffer[i] = ((raw_adc - 2048) * 3300.0f) / 4096.0f;
        while (micros() - tStart < sampleIntervalUs);
    }
}

void setup() {
    Serial.begin(115200);

    pinMode(PIN_COMPARATOR_WAKE, INPUT);
    pinMode(PIN_TAMPER_SWITCH, INPUT_PULLUP);
    pinMode(PIN_THERMAL_PWR, OUTPUT);
    digitalWrite(PIN_THERMAL_PWR, HIGH);

    attachInterrupt(digitalPinToInterrupt(PIN_TAMPER_SWITCH), isrTamper, FALLING);
    attachInterrupt(digitalPinToInterrupt(PIN_COMPARATOR_WAKE), isrWake, RISING);

    /*SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
    int state = radio.begin(LORA_CARRIER_FREQ, LORA_BANDWIDTH, LORA_SPREAD_FACTOR, LORA_CODING_RATE, 0x12, LORA_TX_POWER);
    if (state != RADIOLIB_ERR_NONE) {
        Serial.printf("[LORA] Init code: %d\n", state);
    } else {
        Serial.println("[LORA] Initialized successfully at 433 MHz.");
    }

    Wire.begin(PIN_THERMAL_SDA, PIN_THERMAL_SCL);
    Serial.println("[SYSTEM] Tactical UGS Armed.");*/
    WiFi.mode(WIFI_STA);
    if (esp_now_init() != ESP_OK) {
        Serial.println("[ESP-NOW] Init failed!");
        return;
    }

    memcpy(peerInfo.peer_addr, baseStationMAC, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("[ESP-NOW] Failed to add Base Station peer!");
        return;
    }

    Serial.println("[SYSTEM] Tactical UGS Armed (ESP-NOW Mode).");
}

void loop() {
    if (tamperTriggered) {
        Serial.println("[ALERT] TAMPER TRIP! Zeroizing & transmitting distress frame...");
        TacticalTelemetryPacket tamperPkt = {};
        tamperPkt.node_id = 0x01;
        tamperPkt.timestamp_ms = millis();
        tamperPkt.status_flags = 0x01;
        sendTelemetryAlert(tamperPkt);
        executeMemoryZeroization();
        tamperTriggered = false;
        delay(1000);
        return;
    }

    sampleSeismicWindow();
    float kurt = SeismicDSP::computeKurtosis(seismicBuffer, SEISMIC_BUFFER_SIZE);

    float peak_mv = 0.0f;
    for (int i = 0; i < SEISMIC_BUFFER_SIZE; i++) {
        if (fabs(seismicBuffer[i]) > peak_mv) peak_mv = fabs(seismicBuffer[i]);
    }

    if (kurt > KURTOSIS_THRESHOLD) {
        Serial.printf("[SEISMIC] Footfall confirmed! Kurtosis: %.2f | Peak: %.1fmV\n", kurt, peak_mv);

        digitalWrite(PIN_THERMAL_PWR, LOW);
        delay(50);

        /*if (!amg.begin(0x69)) {
            amg.begin(0x68);
        }

        float thermalPixels[ROWS * COLS];
        amg.readPixels(thermalPixels);

        float grid[ROWS][COLS];
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                grid[r][c] = thermalPixels[r * COLS + c];
            }
        }

        CentroidResult thermal = ThermalEngine::analyzeGrid(grid);*/
        digitalWrite(PIN_THERMAL_PWR, LOW);

        TacticalTelemetryPacket packet;
        packet.node_id = 0x01;
        packet.timestamp_ms = millis();
        packet.adc_peak_mv = (uint16_t)peak_mv;
        packet.kurtosis_val = kurt;
        packet.peak_thermal_c = 0.01f;
        //packet.centroid_x = (uint8_t)round(thermal.center_x);
        //packet.centroid_y = (uint8_t)round(thermal.center_y);
        packet.centroid_x=4;
        packet.centroid_y=4;
        packet.status_flags = (1 << 1);

       /* if (thermal.is_biological) {
            packet.status_flags |= (1 << 2);
            Serial.printf("[CONFIRMED INTRUSION] Human Centroid: (%d, %d)\n", 
                          packet.centroid_x, packet.centroid_y);
        }*/

        sendTelemetryAlert(packet);
        delay(500);
    }

    delay(20);
}