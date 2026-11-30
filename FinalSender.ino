
#include "LoRaWan_APP.h"
#include "Arduino.h"
#include <TinyGPSPlus.h>
#include <Wire.h>
#include <math.h>
#include <string.h>

#define SOS_BUTTON 7
#define TREKKER_ID "T01"

#define GPS_RX_PIN 4
#define GPS_TX_PIN 5

#define SDA_PIN 41
#define SCL_PIN 42

#define MPU_ADDR_1 0x68
#define MPU_ADDR_2 0x69

#define RF_FREQUENCY 865000000
#define TX_OUTPUT_POWER 5
#define LORA_BANDWIDTH 0
#define LORA_SPREADING_FACTOR 7
#define LORA_CODINGRATE 1
#define LORA_PREAMBLE_LENGTH 8
#define LORA_SYMBOL_TIMEOUT 0
#define LORA_FIX_LENGTH_PAYLOAD_ON false
#define LORA_IQ_INVERSION_ON false

#define BUFFER_SIZE 128

// Fall detection settings
const float IMPACT_THRESHOLD = 2.5;
const float QUIET_ACCEL_MIN = 0.75;
const float QUIET_ACCEL_MAX = 1.25;
const float QUIET_GYRO_MAX = 25.0;

const unsigned long SENSOR_INTERVAL = 10;
const unsigned long QUIET_CONFIRM_TIME = 2000;
const unsigned long FALL_CONFIRM_TIMEOUT = 8000;

TinyGPSPlus gps;

char txpacket[BUFFER_SIZE];

bool lora_idle = true;
bool mpuReady = false;
bool fallDetected = false;
bool impactDetected = false;

byte mpuAddress = MPU_ADDR_1;

unsigned long lastSendTime = 0;
const unsigned long SEND_INTERVAL = 1000;

unsigned long lastSensorRead = 0;
unsigned long impactTime = 0;
unsigned long quietStartTime = 0;

static RadioEvents_t RadioEvents;

void OnTxDone(void);
void OnTxTimeout(void);

// ---------------- MPU COMMUNICATION ----------------

bool detectMPU() {
    byte addresses[] = {MPU_ADDR_1, MPU_ADDR_2};

    for (byte i = 0; i < 2; i++) {
        Wire.beginTransmission(addresses[i]);

        if (Wire.endTransmission() == 0) {
            mpuAddress = addresses[i];
            return true;
        }
    }

    return false;
}

bool readMPU(byte reg, byte count, byte *data) {
    Wire.beginTransmission(mpuAddress);
    Wire.write(reg);

    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    if (Wire.requestFrom((uint8_t)mpuAddress, count) != count) {
        return false;
    }

    for (byte i = 0; i < count; i++) {
        data[i] = Wire.read();
    }

    return true;
}

bool writeMPU(byte reg, byte value) {
    Wire.beginTransmission(mpuAddress);
    Wire.write(reg);
    Wire.write(value);

    return Wire.endTransmission() == 0;
}

int16_t combineBytes(byte high, byte low) {
    return (int16_t)((high << 8) | low);
}

// ---------------- MPU INITIALIZATION ----------------

void initializeMPU() {
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);

    if (!detectMPU()) {
        Serial.println("MPU NOT DETECTED - Fall detection disabled");
        return;
    }

    Serial.print("MPU found at 0x");
    Serial.println(mpuAddress, HEX);

    byte id;

    if (!readMPU(0x75, 1, &id)) {
        Serial.println("MPU communication failed");
        return;
    }

    Serial.print("WHO_AM_I: 0x");
    Serial.println(id, HEX);

    // Wake up sensor
    if (!writeMPU(0x6B, 0x00)) return;

    // Accelerometer range: +/- 8g
    if (!writeMPU(0x1C, 0x10)) return;

    // Gyroscope range: +/- 500 degrees/sec
    if (!writeMPU(0x1B, 0x08)) return;

    delay(100);

    mpuReady = true;

    Serial.println("MPU initialized");
    Serial.println("Fall detection enabled");
}

// ---------------- FALL DETECTION ----------------

void readMPUData() {
    if (!mpuReady || fallDetected) return;

    if (millis() - lastSensorRead < SENSOR_INTERVAL) return;

    lastSensorRead = millis();

    byte data[14];

    if (!readMPU(0x3B, 14, data)) {
        Serial.println("MPU reading failed");
        mpuReady = false;
        return;
    }

    int16_t axRaw = combineBytes(data[0], data[1]);
    int16_t ayRaw = combineBytes(data[2], data[3]);
    int16_t azRaw = combineBytes(data[4], data[5]);

    int16_t gxRaw = combineBytes(data[8], data[9]);
    int16_t gyRaw = combineBytes(data[10], data[11]);
    int16_t gzRaw = combineBytes(data[12], data[13]);

    // +/- 8g: 4096 LSB/g
    float ax = axRaw / 4096.0;
    float ay = ayRaw / 4096.0;
    float az = azRaw / 4096.0;

    // +/- 500 degrees/sec: 65.5 LSB/(degree/sec)
    float gx = gxRaw / 65.5;
    float gy = gyRaw / 65.5;
    float gz = gzRaw / 65.5;

    float acceleration = sqrt(
        ax * ax + ay * ay + az * az
    );

    float rotation = sqrt(
        gx * gx + gy * gy + gz * gz
    );

    unsigned long now = millis();

    // Stage 1: Detect strong impact
    if (!impactDetected &&
        acceleration >= IMPACT_THRESHOLD) {

        impactDetected = true;
        impactTime = now;
        quietStartTime = 0;

        Serial.println("Possible fall impact detected!");
    }

    if (!impactDetected) return;

    // Stage 2: Check for inactivity after impact
    bool quiet =
        acceleration >= QUIET_ACCEL_MIN &&
        acceleration <= QUIET_ACCEL_MAX &&
        rotation < QUIET_GYRO_MAX;

    if (quiet) {
        if (quietStartTime == 0) {
            quietStartTime = now;
        }

        if (now - quietStartTime >= QUIET_CONFIRM_TIME) {
            fallDetected = true;
            impactDetected = false;

            Serial.println("FALL CONFIRMED!");
            Serial.println("FALL_SOS ACTIVATED");
        }
    } else {
        quietStartTime = 0;
    }

    // Cancel an unconfirmed candidate after timeout
    if (now - impactTime >= FALL_CONFIRM_TIMEOUT) {
        impactDetected = false;
        quietStartTime = 0;

        Serial.println("Fall not confirmed");
    }
}

// ---------------- STATUS ----------------

const char* getStatus() {
    if (fallDetected) {
        return "FALL_SOS";
    }

    if (digitalRead(SOS_BUTTON) == LOW) {
        return "SOS";
    }

    return "NORMAL";
}

// ---------------- SETUP ----------------

void setup() {
    Serial.begin(115200);

    Serial1.begin(
        9600,
        SERIAL_8N1,
        GPS_RX_PIN,
        GPS_TX_PIN
    );

    Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);

    pinMode(SOS_BUTTON, INPUT_PULLUP);

    initializeMPU();

    RadioEvents.TxDone = OnTxDone;
    RadioEvents.TxTimeout = OnTxTimeout;

    Radio.Init(&RadioEvents);
    Radio.SetChannel(RF_FREQUENCY);

    Radio.SetTxConfig(
        MODEM_LORA,
        TX_OUTPUT_POWER,
        0,
        LORA_BANDWIDTH,
        LORA_SPREADING_FACTOR,
        LORA_CODINGRATE,
        LORA_PREAMBLE_LENGTH,
        LORA_FIX_LENGTH_PAYLOAD_ON,
        true,
        0,
        0,
        LORA_IQ_INVERSION_ON,
        3000
    );

    Serial.println("SummitSentinel GPS + LoRa + Fall Detection Ready");
}

// ---------------- MAIN LOOP ----------------

void loop() {
    // GPS processing
    while (Serial1.available()) {
        gps.encode(Serial1.read());
    }

    // Fall detection
    readMPUData();

    // LoRa transmission
    if (lora_idle &&
        millis() - lastSendTime >= SEND_INTERVAL) {

        lastSendTime = millis();

        const char* status = getStatus();

        if (gps.location.isValid() &&
            gps.location.age() < 5000) {

            snprintf(
                txpacket,
                BUFFER_SIZE,
                "ID:%s,STATUS:%s,LAT:%.6f,LON:%.6f",
                TREKKER_ID,
                status,
                gps.location.lat(),
                gps.location.lng()
            );

        } else {
            snprintf(
                txpacket,
                BUFFER_SIZE,
                "ID:%s,STATUS:%s,LAT:NA,LON:NA",
                TREKKER_ID,
                status
            );
        }

        Serial.print("Sending packet: ");
        Serial.println(txpacket);

        Radio.Send(
            (uint8_t*)txpacket,
            strlen(txpacket)
        );

        lora_idle = false;
    }

    Radio.IrqProcess();
}

// ---------------- LORA CALLBACKS ----------------

void OnTxDone(void) {
    Serial.println("TX done");
    lora_idle = true;
}

void OnTxTimeout(void) {
    Radio.Sleep();
    Serial.println("TX Timeout");
    lora_idle = true;
}
