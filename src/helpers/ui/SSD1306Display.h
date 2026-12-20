#pragma once

#include "DisplayDriver.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#define SSD1306_NO_SPLASH
#include <Adafruit_SSD1306.h>
#ifdef SSD1306_UKR_FONT
  #include <U8g2_for_Adafruit_GFX.h>
#endif
#include <helpers/RefCountedDigitalPin.h>

#ifndef PIN_OLED_RESET
  #define PIN_OLED_RESET        21 // Reset pin # (or -1 if sharing Arduino reset pin)
#endif

#ifndef DISPLAY_ADDRESS
  #define DISPLAY_ADDRESS   0x3C
#endif

// -D SSD1306_UKR_FONT: текст розміру 1 малюється кириличним шрифтом U8g2
// (потрібна бібліотека olikraus/U8g2_for_Adafruit_GFX у lib_deps).
// Якщо літери не влізають, заміни UKR_FONT на u8g2_font_6x12_t_cyrillic.
#if defined(SSD1306_UKR_FONT) && !defined(UKR_FONT)
  #define UKR_FONT u8g2_font_5x8_t_cyrillic
#endif
// Текст розміру 2 з кирилицею (будь-який байт >= 0x80) малюється цим шрифтом U8g2;
// чистий ASCII розміру 2 лишається вбудованим шрифтом Adafruit, як і раніше. 9x15:
// "ТРИВОГА" = 63 px, є І/Ї/Є/Ґ; над базовою лінією 11 px (з Й/Ї), під нею 1 px.
// 10x20 теж має українські літери, але 16+2 px по висоті не лишають місця на
// сторінці шлюзу під рядки рівня, API і WiFi.
// Лише для шлюзу тривог: інші збірки з SSD1306_UKR_FONT великого кириличного тексту
// не мають, а шрифт коштує ~3.7 КБ flash (companion_radio_ble і так на ~99%).
#if defined(SSD1306_UKR_FONT) && defined(WITH_AIR_RAID_GATEWAY)
  #define SSD1306_UKR_FONT_LARGE
  #ifndef UKR_FONT_LARGE
    #define UKR_FONT_LARGE u8g2_font_9x15_t_cyrillic
  #endif
#endif

#if defined(PIN_OLED_CS) != defined(PIN_OLED_DC)
  #error "SPI OLED requires both PIN_OLED_CS and PIN_OLED_DC"
#endif

class SSD1306Display : public DisplayDriver {
  Adafruit_SSD1306 display;
#ifdef SSD1306_UKR_FONT
  U8G2_FOR_ADAFRUIT_GFX u8g2;
#endif
  bool _isOn;
  uint8_t _color;
  RefCountedDigitalPin* _peripher_power;
  int _text_size;
  int _cx, _cy;

  bool i2c_probe(TwoWire& wire, uint8_t addr);
public:
  SSD1306Display(RefCountedDigitalPin* peripher_power=NULL) : DisplayDriver(128, 64), 
#if defined(PIN_OLED_CS) && defined(PIN_OLED_DC)
      display(128, 64, &SPI, PIN_OLED_DC, PIN_OLED_RESET, PIN_OLED_CS),
#else
      display(128, 64, &Wire, PIN_OLED_RESET),
#endif
      _peripher_power(peripher_power)
  {
    _isOn = false;
    _text_size = 1;
    _cx = 0;
    _cy = 0;
  }
  bool begin();

  bool isOn() override { return _isOn; }
  void turnOn() override;
  void turnOff() override;
  void clear() override;
  void startFrame(ColorVal bkg = UIColor::window_bkg) override;
  void setTextSize(int sz) override;
  void setColor(ColorVal c) override;
  void setCursor(int x, int y) override;
  void print(const char* str) override;
  void fillRect(int x, int y, int w, int h) override;
  void drawRect(int x, int y, int w, int h) override;
  void drawXbm(int x, int y, const uint8_t* bits, int w, int h) override;
  uint16_t getTextWidth(const char* str) override;
#ifdef SSD1306_UKR_FONT
  void translateUTF8ToBlocks(char* dest, const char* src, size_t dest_size) override;
  void drawTextEllipsized(int x, int y, int max_width, const char* str) override;
#endif
  void endFrame() override;
};
