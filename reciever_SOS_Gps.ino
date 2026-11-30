
#include "LoRaWan_APP.h"
#include "Arduino.h"
#include <string.h>

#define RF_FREQUENCY 865000000

#define LORA_BANDWIDTH 0
#define LORA_SPREADING_FACTOR 7
#define LORA_CODINGRATE 1
#define LORA_PREAMBLE_LENGTH 8
#define LORA_SYMBOL_TIMEOUT 0
#define LORA_FIX_LENGTH_PAYLOAD_ON false
#define LORA_IQ_INVERSION_ON false

#define BUFFER_SIZE 128

char rxpacket[BUFFER_SIZE];

static RadioEvents_t RadioEvents;

void OnRxDone(uint8_t *payload, uint16_t size,
              int16_t rssi, int8_t snr);

void setup() {
    Serial.begin(115200);

    Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);

    RadioEvents.RxDone = OnRxDone;

    Radio.Init(&RadioEvents);
    Radio.SetChannel(RF_FREQUENCY);

    Radio.SetRxConfig(
        MODEM_LORA,
        LORA_BANDWIDTH,
        LORA_SPREADING_FACTOR,
        LORA_CODINGRATE,
        0,
        LORA_PREAMBLE_LENGTH,
        LORA_SYMBOL_TIMEOUT,
        LORA_FIX_LENGTH_PAYLOAD_ON,
        0,
        true,
        0,
        0,
        LORA_IQ_INVERSION_ON,
        true
    );

    Serial.println("SummitSentinel Receiver Started");
    Serial.println("Waiting for LoRa packets...");

    Radio.Rx(0);
}

void loop() {
    Radio.IrqProcess();
}

void OnRxDone(uint8_t *payload, uint16_t size,
              int16_t rssi, int8_t snr) {

    if (size >= BUFFER_SIZE) {
        Serial.println("ERROR: Packet too large");
        Radio.Rx(0);
        return;
    }

    memcpy(rxpacket, payload, size);
    rxpacket[size] = '\0';

    Serial.print("LoRa: ");
    Serial.println(rxpacket);

    Serial.print("RSSI: ");
    Serial.println(rssi);

    Serial.print("SNR: ");
    Serial.println(snr);

    Radio.Rx(0);
}
