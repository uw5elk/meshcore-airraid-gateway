#include "SSD1306Display.h"
#include <string.h>

bool SSD1306Display::i2c_probe(TwoWire& wire, uint8_t addr) {
  wire.beginTransmission(addr);
  uint8_t error = wire.endTransmission();
  return (error == 0);
}

// Color scheme
ColorVal UIColor::window_bkg = SSD1306_BLACK;
ColorVal UIColor::title_bkg = SSD1306_BLACK;
ColorVal UIColor::title_txt = SSD1306_WHITE;
ColorVal UIColor::primary_txt = SSD1306_WHITE;
ColorVal UIColor::secondary_txt = SSD1306_WHITE;
ColorVal UIColor::warning_txt = SSD1306_WHITE;
ColorVal UIColor::popup_bkg = SSD1306_BLACK;
ColorVal UIColor::popup_txt = SSD1306_WHITE;
ColorVal UIColor::corp_blue = SSD1306_WHITE;

bool SSD1306Display::begin() {
  if (!_isOn) {
    if (_peripher_power) _peripher_power->claim();
    _isOn = true;
  }
  #ifdef DISPLAY_ROTATION
  display.setRotation(DISPLAY_ROTATION);
  #endif
  bool success = display.begin(SSD1306_SWITCHCAPVCC, DISPLAY_ADDRESS, true, false);
#ifdef SSD1306_UKR_FONT
  u8g2.begin(display);
  u8g2.setFontMode(1);        // прозорий фон
  u8g2.setFontDirection(0);
  u8g2.setFont(UKR_FONT);
#endif
  #if defined(PIN_OLED_CS) && defined(PIN_OLED_DC)
  return success;
  #else
  return success && i2c_probe(Wire, DISPLAY_ADDRESS);
  #endif
}

void SSD1306Display::turnOn() {
  if (!_isOn) {
    if (_peripher_power) _peripher_power->claim();
    _isOn = true;  // set before begin() to prevent double claim
    if (_peripher_power) begin();  // re-init display after power was cut
  }
  display.ssd1306_command(SSD1306_DISPLAYON);
}

void SSD1306Display::turnOff() {
  display.ssd1306_command(SSD1306_DISPLAYOFF);
  if (_isOn) {
    if (_peripher_power) {
#if PIN_OLED_RESET >= 0
      digitalWrite(PIN_OLED_RESET, LOW);
#endif
      _peripher_power->release();
    }
    _isOn = false;
  }
}

void SSD1306Display::clear() {
  display.clearDisplay();
  display.display();
}

void SSD1306Display::startFrame(ColorVal bkg) {
  display.clearDisplay();  // TODO: apply 'bkg'
  _color = SSD1306_WHITE;
  display.setTextColor(_color);
#ifdef SSD1306_UKR_FONT
  u8g2.setForegroundColor(_color);
#endif
  display.setTextSize(1);
  _text_size = 1;
  _cx = 0;
  _cy = 0;
  display.cp437(true);         // Use full 256 char 'Code Page 437' font
}

void SSD1306Display::setTextSize(int sz) {
  _text_size = sz;
  display.setTextSize(sz);
}

void SSD1306Display::setColor(ColorVal c) {
  _color = c;
  display.setTextColor(_color);
#ifdef SSD1306_UKR_FONT
  u8g2.setForegroundColor(_color);
#endif
}

void SSD1306Display::setCursor(int x, int y) {
  _cx = x;
  _cy = y;
  display.setCursor(x, y);
}

// Текст розміру 1 малюється шрифтом U8g2 з кирилицею, з переносом по словах
// (U8g2 сам не переносить). Довгі слова розбиваються по символах UTF-8.
// Інші розміри - як раніше, вбудованим шрифтом Adafruit.
#ifdef SSD1306_UKR_FONT_LARGE
static bool hasNonAscii(const char* s) {
  for (; *s; s++) {
    if ((unsigned char)*s >= 0x80) return true;
  }
  return false;
}
#endif

void SSD1306Display::print(const char* str) {
#ifndef SSD1306_UKR_FONT
  display.print(str);
#else
#ifdef SSD1306_UKR_FONT_LARGE
  if (_text_size == 2 && hasNonAscii(str)) {   // великий кириличний: один рядок, без переносу
    u8g2.setFont(UKR_FONT_LARGE);
    u8g2.drawUTF8(_cx, _cy + u8g2.getFontAscent(), str);
    _cx += u8g2.getUTF8Width(str);
    u8g2.setFont(UKR_FONT);
    display.setCursor(_cx, _cy);
    return;
  }
#endif
  if (_text_size != 1) {
    display.print(str);
    _cx = display.getCursorX();
    _cy = display.getCursorY();
    return;
  }

  const int asc = u8g2.getFontAscent();
  const int line_h = asc - u8g2.getFontDescent();
  const int screen_w = display.width();
  const int space_w = u8g2.getUTF8Width(" ");
  bool soft_wrapped = false;   // щойно перенесли рядок: пробіли на початку пропускаємо

  const char* p = str;
  while (*p) {
    unsigned char c = (unsigned char)*p;

    if (c == '\r') { p++; continue; }
    if (c == '\n') { _cx = 0; _cy += line_h; soft_wrapped = false; p++; continue; }

    if (c == ' ') {
      if (!soft_wrapped) {
        if (_cx + space_w > screen_w) { _cx = 0; _cy += line_h; soft_wrapped = true; }
        else _cx += space_w;
      }
      p++;
      continue;
    }

    // слово до найближчого пробілу / переводу рядка
    const char* q = p;
    while (*q && *q != ' ' && *q != '\n' && *q != '\r') q++;
    size_t len = q - p;

    char buf[64];
    if (len < sizeof(buf)) {
      memcpy(buf, p, len);
      buf[len] = 0;
      int w = u8g2.getUTF8Width(buf);
      if (_cx > 0 && _cx + w > screen_w) { _cx = 0; _cy += line_h; }
      if (w <= screen_w) {
        u8g2.drawUTF8(_cx, _cy + asc, buf);
        _cx += w;
        soft_wrapped = false;
        p = q;
        continue;
      }
    } else if (_cx > 0) {
      _cx = 0; _cy += line_h;
    }

    // слово довше за рядок екрана: розбиваємо по символах UTF-8
    while (p < q) {
      size_t n = 1;
      unsigned char b = (unsigned char)*p;
      if (b >= 0xF0) n = 4;
      else if (b >= 0xE0) n = 3;
      else if (b >= 0xC0) n = 2;
      if (n > (size_t)(q - p)) n = q - p;
      char cb[8];
      memcpy(cb, p, n);
      cb[n] = 0;
      int cw = u8g2.getUTF8Width(cb);
      if (_cx > 0 && _cx + cw > screen_w) { _cx = 0; _cy += line_h; }
      u8g2.drawUTF8(_cx, _cy + asc, cb);
      _cx += cw;
      p += n;
    }
    soft_wrapped = false;
  }
  display.setCursor(_cx, _cy);
#endif
}
void SSD1306Display::fillRect(int x, int y, int w, int h) {
  display.fillRect(x, y, w, h, _color);
}

void SSD1306Display::drawRect(int x, int y, int w, int h) {
  display.drawRect(x, y, w, h, _color);
}

void SSD1306Display::drawXbm(int x, int y, const uint8_t* bits, int w, int h) {
  display.drawBitmap(x, y, bits, w, h, _color);
}

uint16_t SSD1306Display::getTextWidth(const char* str) {
#ifdef SSD1306_UKR_FONT
  if (_text_size == 1) {
    return u8g2.getUTF8Width(str);
  }
#ifdef SSD1306_UKR_FONT_LARGE
  if (_text_size == 2 && hasNonAscii(str)) {
    u8g2.setFont(UKR_FONT_LARGE);
    uint16_t w = u8g2.getUTF8Width(str);
    u8g2.setFont(UKR_FONT);
    return w;
  }
#endif
#endif
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(str, 0, 0, &x1, &y1, &w, &h);
  return w;
}

#ifdef SSD1306_UKR_FONT
// Залишає друковані ASCII і повні UTF-8 послідовності, решту відкидає.
void SSD1306Display::translateUTF8ToBlocks(char* dest, const char* src, size_t dest_size) {
  if (dest_size == 0) return;
  size_t j = 0;
  size_t i = 0;
  while (src[i] != 0) {
    unsigned char c = (unsigned char)src[i];
    size_t n;
    if (c < 0x80) n = 1;
    else if ((c & 0xE0) == 0xC0) n = 2;
    else if ((c & 0xF0) == 0xE0) n = 3;
    else if ((c & 0xF8) == 0xF0) n = 4;
    else { i++; continue; }   // зайвий continuation-байт

    if (n == 1) {
      if (c >= 32 && c <= 126) {
        if (j + 1 >= dest_size) break;
        dest[j++] = (char)c;
      }
      i++;
      continue;
    }

    size_t k = 1;
    while (k < n && src[i + k] != 0 && (((unsigned char)src[i + k]) & 0xC0) == 0x80) k++;
    if (k < n) { i += k; continue; }   // обірвана послідовність
    if (j + n >= dest_size) break;
    memcpy(dest + j, src + i, n);
    j += n;
    i += n;
  }
  dest[j] = 0;
}

// Обрізання по символах UTF-8, щоб не розривати кириличні літери.
void SSD1306Display::drawTextEllipsized(int x, int y, int max_width, const char* str) {
  char temp_str[256];
  size_t len = strlen(str);
  if (len >= sizeof(temp_str) - 4) len = sizeof(temp_str) - 4;
  memcpy(temp_str, str, len);
  temp_str[len] = 0;

  if (getTextWidth(temp_str) <= max_width) {
    setCursor(x, y);
    print(temp_str);
    return;
  }

  const char* ellipsis = "...";
  int ellipsis_width = getTextWidth(ellipsis);

  while (len > 0 && getTextWidth(temp_str) > max_width - ellipsis_width) {
    len--;
    while (len > 0 && (((unsigned char)temp_str[len]) & 0xC0) == 0x80) len--;
    temp_str[len] = 0;
  }
  strcat(temp_str, ellipsis);

  setCursor(x, y);
  print(temp_str);
}
#endif  // SSD1306_UKR_FONT

void SSD1306Display::endFrame() {
  display.display();
}
