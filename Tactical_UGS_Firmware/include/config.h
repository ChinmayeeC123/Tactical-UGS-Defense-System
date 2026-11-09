#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

// Hardware Pinout Definitions for ESP32-S3 Field Node
#define PIN_GEOPHONE_ADC    1     // ADC1 Channel 0 (Analog seismic signal from AD620)
#define PIN_COMPARATOR_WAKE 4     // Hardware Wake-up Interrupt from LM393
#define PIN_TAMPER_SWITCH   5     // Mechanical / Tilt anti-tamper switch (Active LOW)
#define PIN_THERMAL_SDA     8     // I2C Data line for AMG8833
#define PIN_THERMAL_SCL     9     // I2C Clock line for AMG8833
#define PIN_THERMAL_PWR     21    // P-MOSFET gate control to power AMG8833 (Active LOW)

// SX1278 LoRa SPI Pinout
#define LORA_SCK            12
#define LORA_MISO           13
#define LORA_MOSI           11
#define LORA_CS             10
#define LORA_RST            14
#define LORA_DIO0           2

// Radio Frequency Parameters
#define LORA_CARRIER_FREQ   433.0f // 433 MHz ISM Band
#define LORA_BANDWIDTH      125.0f // 125 kHz
#define LORA_SPREAD_FACTOR  9      // SF9 for balanced range and short airtime
#define LORA_CODING_RATE    7      // 4/7
#define LORA_TX_POWER       17     // +17 dBm

// DSP and Mathematical Parameters
#define SEISMIC_BUFFER_SIZE 128
#define SEISMIC_SAMPLING_HZ 250
#define KURTOSIS_THRESHOLD  5.5f   // Above 5.5 = impulsive footfall shock

// Telemetry Packet Structure (16 bytes packed binary frame)
#pragma pack(push, 1)
struct TacticalTelemetryPacket {
    uint8_t  node_id;        // Node identifier (e.g., 0x01)
    uint32_t timestamp_ms;   // Milliseconds since boot
    uint16_t adc_peak_mv;    // Peak geophone signal amplitude (mV)
    float    kurtosis_val;   // 4th-moment seismic statistical metric
    float    peak_thermal_c; // Maximum pixel temperature detected (°C)
    uint8_t  centroid_x;     // Heat centroid X coordinate (0 to 7)
    uint8_t  centroid_y;     // Heat centroid Y coordinate (0 to 7)
    uint8_t  status_flags;   // Bit 0: Tamper, Bit 1: Footfall, Bit 2: Thermal Confirmed
};
#pragma pack(pop)

#endif // CONFIG_H