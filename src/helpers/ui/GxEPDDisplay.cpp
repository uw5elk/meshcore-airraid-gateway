
#include "GxEPDDisplay.h"

#ifdef EINK_CYRILLIC_FONT
  #include "EinkCyrillicFonts.h"
#endif

#ifndef DISPLAY_ROTATION
  #define DISPLAY_ROTATION 3
#endif

#ifdef ESP32
  SPIClass SPI1 = SPIClass(FSPI);
#endif

#ifndef EPD_WASHING_MACHINE_CYCLES
  #define EPD_WASHING_MACHINE_CYCLES 0
#endif

// Color scheme
ColorVal UIColor::window_bkg = GxEPD_WHITE;
ColorVal UIColor::title_bkg = GxEPD_WHITE;
ColorVal UIColor::title_txt = GxEPD_BLACK;
ColorVal UIColor::primary_txt = GxEPD_BLACK;
ColorVal UIColor::secondary_txt = GxEPD_BLACK;
ColorVal UIColor::warning_txt = GxEPD_BLACK;
ColorVal UIColor::popup_bkg = GxEPD_WHITE;
ColorVal UIColor::popup_txt = GxEPD_BLACK;
ColorVal UIColor::corp_blue = GxEPD_BLACK;

bool GxEPDDisplay::begin() {
  display.epd2.selectSPI(SPI1, SPISettings(4000000, MSBFIRST, SPI_MODE0));
#ifdef ESP32
  SPI1.begin(PIN_DISPLAY_SCLK, PIN_DISPLAY_MISO, PIN_DISPLAY_MOSI, PIN_DISPLAY_CS);
#else
  SPI1.begin();
#endif
  display.init(115200, true, 2, false);
  display.setRotation(DISPLAY_ROTATION);
  setTextSize(1);  // Default to size 1

  display.setFullWindow();

  for (int i = 0; i < EPD_WASHING_MACHINE_CYCLES; i++) {
    display.fillScreen(GxEPD_BLACK);
    display.display(false);
    delay(2000);
    display.fillScreen(GxEPD_WHITE);
    display.display(false);
    delay(2000);
  }

  display.setPartialWindow(0, 0, display.width(), display.height());
  _partial_refresh_count = 0;

  #if DISP_BACKLIGHT
  digitalWrite(DISP_BACKLIGHT, LOW);
  pinMode(DISP_BACKLIGHT, OUTPUT);
  #endif
  _init = true;
  _isOn = true;
  return true;
}

void GxEPDDisplay::turnOn() {
  if (!_init) begin();
  if (!_isOn) {
    _isOn = true;
  }
}

void GxEPDDisplay::turnOn(int max_partial) {
  setMaxPartialRefresh(max_partial);
  turnOn();
}

// 24x24 sleep icon, MSB-first (matches GxEPDDisplay::drawXbm)
static const uint8_t sleep_icon_24x24[] = {
  0x00, 0x00, 0xff, 0x00, 0x00, 0xff, 0x00, 0xe0, 0x0e, 0x03, 0xc0, 0x18,
  0x0f, 0x80, 0x70, 0x1f, 0x80, 0xff, 0x3f, 0x80, 0xff, 0x3f, 0x00, 0x00,
  0x7f, 0x3f, 0x00, 0x7f, 0x3f, 0x00, 0xff, 0x0e, 0x00, 0xff, 0x1c, 0x7c,
  0xff, 0xbf, 0x7c, 0xff, 0xbf, 0x38, 0xff, 0xc0, 0x7c, 0xff, 0xe0, 0x7c,
  0xff, 0xf0, 0x00, 0x7f, 0xfc, 0x00, 0x7f, 0xff, 0xf8, 0x3f, 0xff, 0xf0,
  0x1f, 0xff, 0xf0, 0x0f, 0xff, 0xe0, 0x07, 0xff, 0x80, 0x01, 0xff, 0x00
};

void GxEPDDisplay::drawSleepIcon() {
  const int W = 24, H = 24;
  int x = (int)(display.width() / scale_x) - W;   // top-right, logical coordinates
  int y = 0;

  display.fillRect((x - 5) * scale_x - 1, y * scale_y, (W+5) * scale_x + 2, (H-2) * scale_y + 1, GxEPD_WHITE);
  _curr_color = GxEPD_BLACK;
  drawXbm(x, y, sleep_icon_24x24, W, H);
  if (_busy_hook) display.epd2.setBusyCallback(busyCallback, this);
  display.display(true);
  display.epd2.setBusyCallback(NULL);
}

void GxEPDDisplay::turnOff(bool blank) {
  if (blank) {
    blankScreen();
  } else {
    drawSleepIcon();
  }
  _isOn = false;
  last_display_crc_value=0;
  display.hibernate();
}

void GxEPDDisplay::blankScreen() {
  // do full refresh before powering off to clear screen
  // no full refresh needed at wakeup
  if (_busy_hook) display.epd2.setBusyCallback(busyCallback, this);
  display.clearScreen(0xFF); // Clears microcontroller side RAM
  display.writeScreenBuffer(0xFF); // Forces 0xFF (White) into the display controller's history registers
  display.epd2.setBusyCallback(NULL);
  _partial_refresh_count = 0;
  last_display_crc_value = 0;
}

void GxEPDDisplay::clear() {
  display.fillScreen(GxEPD_WHITE);
  display.setTextColor(GxEPD_BLACK);
  display_crc.reset();
}

void GxEPDDisplay::startFrame(ColorVal bkg) {
  display.fillScreen(bkg);
  display.setTextColor(_curr_color = UIColor::primary_txt);
  display_crc.reset();
  if (_force_full_refresh 
      || (_max_partial_refresh > 0 
          && _partial_refresh_count >= _max_partial_refresh)) {
    // forces a full wipe of the screen ...
    if (_busy_hook) display.epd2.setBusyCallback(busyCallback, this);
    display.clearScreen(0xFF); // Clears microcontroller side RAM
    display.writeScreenBuffer(0xFF); // Forces 0xFF (White) into the display controller's history registers
    display.epd2.setBusyCallback(NULL);
    // we'll need a partial refresh after that (whatever crc value is)
    last_display_crc_value = 0;
    _partial_refresh_count = 0;
    _force_full_refresh = false;
  } else {
    display.setPartialWindow(0, 0, display.width(), display.height());
  }
}

void GxEPDDisplay::setTextSize(int sz) {
  display_crc.update<int>(sz);
  switch(sz) {
    case 1:  // Small
      display.setFont(&FreeSans9pt7b);
      break;
    case 2:  // Medium Bold
      display.setFont(&FreeSansBold12pt7b);
      break;
    case 3:  // Large
      display.setFont(&FreeSans18pt7b);
      break;
    default:
      display.setFont(&FreeSans9pt7b);
      break;
  }
#ifdef EINK_CYRILLIC_FONT
  switch(sz) {
    case 2:  _font = &EinkCyrSansBold12; break;
    case 3:  _font = &EinkCyrSans18;     break;
    default: _font = &EinkCyrSans9;      break;
  }
#endif
}

void GxEPDDisplay::setColor(ColorVal c) {
  display_crc.update<ColorVal> (c);
  display.setTextColor(_curr_color = c);
}

void GxEPDDisplay::setCursor(int x, int y) {
  display_crc.update<int>(x);
  display_crc.update<int>(y);
  display.setCursor((x+offset_x)*scale_x, (y+offset_y)*scale_y);
#ifdef EINK_CYRILLIC_FONT
  _cx = (x+offset_x)*scale_x;   // те саме округлення, що й у display.setCursor
  _cy = (y+offset_y)*scale_y;
#endif
}

#ifdef EINK_CYRILLIC_FONT

const EinkCyrFont* GxEPDDisplay::font() const {
  return _font ? _font : &EinkCyrSans9;
}

// Наступний символ UTF-8. Биті послідовності дають U+FFFD (малюється як □)
// і просуваються на 1 байт, тож ніколи не виходять за межі рядка.
uint32_t GxEPDDisplay::nextCodepoint(const char*& p) {
  uint8_t c = (uint8_t)*p;
  if (c < 0x80) { p++; return c; }
  int n;
  uint32_t cp;
  if ((c & 0xE0) == 0xC0)      { n = 1; cp = c & 0x1F; }
  else if ((c & 0xF0) == 0xE0) { n = 2; cp = c & 0x0F; }
  else if ((c & 0xF8) == 0xF0) { n = 3; cp = c & 0x07; }
  else { p++; return 0xFFFD; }
  for (int i = 1; i <= n; i++) {
    uint8_t cc = (uint8_t)p[i];
    if ((cc & 0xC0) != 0x80) { p++; return 0xFFFD; }
    cp = (cp << 6) | (cc & 0x3F);
  }
  p += n + 1;
  return cp;
}

const EinkCyrGlyph* GxEPDDisplay::findGlyph(uint32_t cp) const {
  const EinkCyrFont* f = font();
  int lo = 0, hi = f->count - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    uint16_t c = f->glyphs[mid].cp;
    if (c == cp) return &f->glyphs[mid];
    if (c < cp) lo = mid + 1; else hi = mid - 1;
  }
  return NULL;
}

int GxEPDDisplay::glyphAdvance(uint32_t cp) const {
  const EinkCyrGlyph* g = findGlyph(cp);
  if (!g) g = findGlyph(0x25A1);   // □ для символів, яких немає у шрифті (емодзі тощо)
  return g ? g->xAdvance : 0;
}

int GxEPDDisplay::drawGlyph(int x, int y, uint32_t cp) {
  const EinkCyrGlyph* g = findGlyph(cp);
  if (!g) g = findGlyph(0x25A1);
  if (!g) return 0;
  const uint8_t* bm = font()->bitmap + g->offset;
  uint8_t bits = 0;
  uint16_t bit = 0;
  for (int yy = 0; yy < g->h; yy++) {
    int run = -1;   // початок поточного горизонтального відрізка
    for (int xx = 0; xx < g->w; xx++, bit++) {
      if ((bit & 7) == 0) bits = pgm_read_byte(bm + (bit >> 3));
      bool on = bits & 0x80;
      bits <<= 1;
      if (on && run < 0) run = xx;
      if (!on && run >= 0) {
        display.drawFastHLine(x + g->xOffset + run, y + g->yOffset + yy, xx - run, _curr_color);
        run = -1;
      }
    }
    if (run >= 0) display.drawFastHLine(x + g->xOffset + run, y + g->yOffset + yy, g->w - run, _curr_color);
  }
  return g->xAdvance;
}

int GxEPDDisplay::wordWidth(const char* p, const char* end) const {
  int w = 0;
  while (p < end && *p) w += glyphAdvance(nextCodepoint(p));
  return w;
}

// Як і раніше, текст, що не влазить, переноситься на наступний рядок з x = 0
// (Adafruit_GFX робив це по літерах), але тепер по словах. Слово, довше за
// ширину екрана, розбивається по символах.
void GxEPDDisplay::print(const char* str) {
  display_crc.update<char>(str, strlen(str));

  const int screen_w = display.width();
  const int line_h = font()->yAdvance;
  const int space_w = glyphAdvance(' ');
  bool soft_wrapped = false;   // щойно перенесли рядок: пробіли на початку пропускаємо

  const char* p = str;
  while (*p) {
    char c = *p;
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

    const char* q = p;
    while (*q && *q != ' ' && *q != '\n' && *q != '\r') q++;
    int w = wordWidth(p, q);
    if (_cx > 0 && _cx + w > screen_w) { _cx = 0; _cy += line_h; }
    while (p < q) {
      uint32_t cp = nextCodepoint(p);
      if (w > screen_w && _cx > 0 && _cx + glyphAdvance(cp) > screen_w) { _cx = 0; _cy += line_h; }
      _cx += drawGlyph(_cx, _cy, cp);
    }
    soft_wrapped = false;
  }
  display.setCursor(_cx, _cy);
}

#else

void GxEPDDisplay::print(const char* str) {
  display_crc.update<char>(str, strlen(str));
  display.print(str);
}

#endif

void GxEPDDisplay::fillRect(int x, int y, int w, int h) {
  display_crc.update<int>(x);
  display_crc.update<int>(y);
  display_crc.update<int>(w);
  display_crc.update<int>(h);
  display.fillRect(x*scale_x, y*scale_y, w*scale_x, h*scale_y, _curr_color);
}

void GxEPDDisplay::drawRect(int x, int y, int w, int h) {
  display_crc.update<int>(x);
  display_crc.update<int>(y);
  display_crc.update<int>(w);
  display_crc.update<int>(h);
  display.drawRect(x*scale_x, y*scale_y, w*scale_x, h*scale_y, _curr_color);
}

void GxEPDDisplay::drawXbm(int x, int y, const uint8_t* bits, int w, int h) {
  display_crc.update<int>(x);
  display_crc.update<int>(y);
  display_crc.update<int>(w);
  display_crc.update<int>(h);
  display_crc.update<uint8_t>(bits, w * h / 8);
  // Calculate the base position in display coordinates
  uint16_t startX = x * scale_x;
  uint16_t startY = y * scale_y;
  
  // Width in bytes for bitmap processing
  uint16_t widthInBytes = (w + 7) / 8;
  
  // Process the bitmap row by row
  for (uint16_t by = 0; by < h; by++) {
    // Calculate the target y-coordinates for this logical row
    int y1 = startY + (int)(by * scale_y);
    int y2 = startY + (int)((by + 1) * scale_y);
    int block_h = y2 - y1;
    
    // Scan across the row bit by bit
    for (uint16_t bx = 0; bx < w; bx++) {
      // Calculate the target x-coordinates for this logical column
      int x1 = startX + (int)(bx * scale_x);
      int x2 = startX + (int)((bx + 1) * scale_x);
      int block_w = x2 - x1;
      
      // Get the current bit
      uint16_t byteOffset = (by * widthInBytes) + (bx / 8);
      uint8_t bitMask = 0x80 >> (bx & 7);
      bool bitSet = pgm_read_byte(bits + byteOffset) & bitMask;
      
      // If the bit is set, draw a block of pixels
      if (bitSet) {
        // Draw the block as a filled rectangle
        display.fillRect(x1, y1, block_w, block_h, _curr_color);
      }
    }
  }
}

uint16_t GxEPDDisplay::getTextWidth(const char* str) {
#ifdef EINK_CYRILLIC_FONT
  // ширина від курсора (x = 0) до крайнього правого пікселя. Пробіли на початку
  // рахуються: інакше вирівняний праворуч рядок на кшталт "  4.56" (sensors,
  // формат %6.2f) не влазить і print() переносить його на наступний рядок.
  int x = 0, minx = 0, maxx = -32768;
  const char* p = str;
  while (*p) {
    if (*p == '\n') { x = 0; p++; continue; }
    uint32_t cp = nextCodepoint(p);
    if (cp == ' ') { x += glyphAdvance(' '); if (x - 1 > maxx) maxx = x - 1; continue; }
    const EinkCyrGlyph* g = findGlyph(cp);
    if (!g) g = findGlyph(0x25A1);
    if (!g) continue;
    if (g->w > 0) {
      if (x + g->xOffset < minx) minx = x + g->xOffset;
      if (x + g->xOffset + g->w - 1 > maxx) maxx = x + g->xOffset + g->w - 1;
    }
    x += g->xAdvance;
  }
  uint16_t w = (maxx >= minx) ? (maxx - minx + 1) : 0;
#else
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(str, 0, 0, &x1, &y1, &w, &h);
#endif
  return ceil((w + 1) / scale_x);
}

#ifdef EINK_CYRILLIC_FONT

// Шрифт уміє UTF-8, тому замість блоків залишаємо цілі символи UTF-8 і друковані
// ASCII. Те, чого немає у шрифті (емодзі), print() намалює як □.
void GxEPDDisplay::translateUTF8ToBlocks(char* dest, const char* src, size_t dest_size) {
  if (dest_size == 0) return;
  size_t j = 0;
  const char* p = src;
  while (*p) {
    const char* start = p;
    uint32_t cp = nextCodepoint(p);
    size_t n = p - start;
    if (cp < 0x20 || cp == 0x7F) continue;            // керівні символи
    if (cp == 0xFFFD && n == 1) cp = 0x25A1;           // битий байт -> □
    if (cp == 0x25A1 && n == 1) { start = "\xE2\x96\xA1"; n = 3; }
    if (j + n >= dest_size) break;
    memcpy(dest + j, start, n);
    j += n;
  }
  dest[j] = 0;
}

// Обрізання по цілих символах UTF-8, щоб не розривати кириличні літери.
void GxEPDDisplay::drawTextEllipsized(int x, int y, int max_width, const char* str) {
  char temp_str[256];
  size_t len = strlen(str);
  if (len >= sizeof(temp_str) - 5) len = sizeof(temp_str) - 5;
  while (len > 0 && (((uint8_t)str[len]) & 0xC0) == 0x80) len--;   // не різати посеред символу
  memcpy(temp_str, str, len);
  temp_str[len] = 0;

  if (getTextWidth(temp_str) <= max_width) {
    setCursor(x, y);
    print(temp_str);
    return;
  }

  const char* ellipsis = "... ";   // пропорційний шрифт: пробіл після трикрапки, як у DisplayDriver
  int ellipsis_width = getTextWidth(ellipsis);
  while (len > 0 && getTextWidth(temp_str) > max_width - ellipsis_width) {
    len--;
    while (len > 0 && (((uint8_t)temp_str[len]) & 0xC0) == 0x80) len--;
    temp_str[len] = 0;
  }
  strcat(temp_str, ellipsis);

  setCursor(x, y);
  print(temp_str);
}

#endif

void GxEPDDisplay::endFrame() {
  if (_isOn == false) return;
  uint32_t crc = display_crc.finalize();
  if (crc != last_display_crc_value) {
    // keep the rest of the firmware running while the panel refreshes (~0.5s partial)
    if (_busy_hook) display.epd2.setBusyCallback(busyCallback, this);
    display.display(true);
    display.epd2.setBusyCallback(NULL);
    _partial_refresh_count++;
  }
  last_display_crc_value = crc;
}
