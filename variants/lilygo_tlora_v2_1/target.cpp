#include <Arduino.h>
#include "target.h"

LilyGoTLoraBoard board;

static SPIClass spi;
RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_0, P_LORA_RESET, P_LORA_DIO_1, spi);

WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);
EnvironmentSensorManager sensors;

#ifdef DISPLAY_CLASS
  DISPLAY_CLASS display;
#ifndef PIN_USER_BTN_PULLUP
  #define PIN_USER_BTN_PULLUP false
#endif
  // Кнопка на GPIO4 дає помітний дребезг контактів: без дебаунсу одиночні
  // натискання рахувалися як DOUBLE/TRIPLE_CLICK. 25 мс більше за типовий
  // дребезг (1-20 мс) і менше за паузу між подвійним кліком (150-250 мс).
  // false - кожен клік видається одразу при відпусканні, без вікна очікування
  // подвійного/потрійного кліку (так у шлюзі тривог: один клік = одна сторінка).
#ifndef USER_BTN_MULTICLICK
  #define USER_BTN_MULTICLICK true
#endif
  MomentaryButton user_btn(PIN_USER_BTN, 1000, true, PIN_USER_BTN_PULLUP, USER_BTN_MULTICLICK, 25);
  UITask ui_task(&board, &display);
#endif

bool radio_init() {
  fallback_clock.begin();
  rtc_clock.begin(Wire);

#if defined(P_LORA_SCLK)
  return radio.std_init(&spi);
#else
  return radio.std_init();
#endif
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng);  // create new random identity
}