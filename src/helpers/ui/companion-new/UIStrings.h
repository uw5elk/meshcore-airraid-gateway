#pragma once

// Рядки інтерфейсу companion. -D UI_LANG_UK вмикає українську.
// Технічні терміни (FQ, SF, BW, CR, TX, dBm, GPS, Pin, IP, advert, API, WiFi)
// навмисно лишаються англійською.
//
// Текст розміру 2/3 перекладається лише там, де великі шрифти мають кирилицю
// (e-paper з -D EINK_CYRILLIC_FONT). На SSD1306 кирилиця є лише в розмірі 1,
// тому великі написи там лишаються англійською.

#if defined(UI_LANG_UK) && defined(EINK_CYRILLIC_FONT)
  #define UI_LARGE_CYRILLIC 1
#endif

#ifdef UI_LANG_UK

  #define STR_PRESS_ENTER      "натисни Enter"
  #define STR_LONG_PRESS       "утримуй"

  // одиниці часу: секунди, хвилини, години
  #define STR_SEC              "с"
  #define STR_MIN              "хв"
  #define STR_HOUR             "год"

  #define STR_DATE_SEP         "."
  #define STR_DATE_EMPTY_SHORT "--.--.--"
  #define STR_DATE_EMPTY_LONG  "--.--.----"

  #define STR_MSG_COMPACT      "Вхідні:%d"
  #define STR_UNREAD_MSG       "Вхідні: %d"
  #define STR_CONNECTED        "< Підключено >"
  #define STR_NO_RECENT        "Advert: немає"
  #define STR_NOISE_FLOOR      "NF: %d dBm"
  #define STR_TOGGLE           "BLE ON/OFF: "
  #define STR_ADVERT           "Advert: "
  #define STR_DISCOVER         "Discover: "
  #define STR_HIBERNATE        "Сон: "
  #define STR_HIBERNATING      "засинаю..."

  #define STR_GPS_NO_FIX       "NO FIX"
  #define STR_GPS_OFF_HW       "GPS: OFF (hw)"
  #define STR_GPS_OFF_SW       "GPS: OFF (sw)"
  #define STR_GPS_OFF          "GPS: OFF"
  #define STR_GPS_ON           "GPS: ON"
  #define STR_GPS_ACTIVE       "ACTIVE"
  #define STR_GPS_SLEEP        "SLEEP"
  #define STR_GPS_NO_ACCESS    "GPS: немає"
  #define STR_GPS_SAT          "SAT"
  #define STR_GPS_POS          "POS"
  #define STR_GPS_ALT          "ALT, m"

  #define STR_NO_SENSORS       "Сенсори: немає"
  #define STR_SENS_GPS         "gps"
  #define STR_SENS_VOLTAGE     "U, V"
  #define STR_SENS_CURRENT     "I, A"
  #ifdef EINK_CYRILLIC_FONT
    #define STR_SENS_TEMP      "T, °C"
  #else
    #define STR_SENS_TEMP      "T, C"   // у шрифті OLED немає знака °
  #endif
  #define STR_SENS_HUMIDITY    "RH, %"
  #define STR_SENS_PRESSURE    "P, hPa"
  #define STR_SENS_ALTITUDE    "ALT, m"
  #define STR_SENS_POWER       "Pwr, W"
  #define STR_SENS_UNKNOWN     "?"

  #define STR_AIRRAID_TITLE    "Тривога Кривий Ріг"
  #define STR_API_AGO          "API: %ld с тому"
  #define STR_UPTIME           "Uptime: %lud %02u:%02u"
  #define STR_MSG_UNREAD       "MSG: %d"   // сторінка DIAG: технічна позначка, як Heap/Stack

  #define STR_ALERT_RECENT     "Останні advert"
  #define STR_ALERT_REP_DISC   "Discover"
  #define STR_ALERT_ADV_SENT   "Advert надіслано!"
  #define STR_ALERT_ADV_FAIL   "Advert: помилка"
  #define STR_PRESS_JOYSTICK   "Натисни джойстик"
  #define STR_LOCKED_MENU      "Блок: Menu x2"
  #define STR_KEYS_LOCKED      "Кнопки заблок."
  #define STR_UNLOCKED         "Розблоковано"
  #define STR_GPS_ENABLED      "GPS: ON"
  #define STR_GPS_DISABLED     "GPS: OFF"
  #define STR_BUZZER_OFF       "Звук: OFF"
  #define STR_BUZZER_ON        "Звук: ON"

  #define STR_PREVIEW_UNREAD   "Вхідні: %d"

#else

  #define STR_PRESS_ENTER      "press Enter"
  #define STR_LONG_PRESS       "long press"

  #define STR_SEC              "s"
  #define STR_MIN              "m"
  #define STR_HOUR             "h"

  #define STR_DATE_SEP         "/"
  #define STR_DATE_EMPTY_SHORT "--/--/--"
  #define STR_DATE_EMPTY_LONG  "--/--/----"

  #define STR_MSG_COMPACT      "MSG:%d"
  #define STR_UNREAD_MSG       "Unread Msg: %d"
  #define STR_CONNECTED        "< Connected >"
  #define STR_NO_RECENT        "No recent adverts"
  #define STR_NOISE_FLOOR      "Noise floor: %d"
  #define STR_TOGGLE           "toggle: "
  #define STR_ADVERT           "advert: "
  #define STR_DISCOVER         "discover: "
  #define STR_HIBERNATE        "hibernate:"
  #define STR_HIBERNATING      "hibernating..."

  #define STR_GPS_NO_FIX       "no fix"
  #define STR_GPS_OFF_HW       "gps off(hw)"
  #define STR_GPS_OFF_SW       "gps off(sw)"
  #define STR_GPS_OFF          "gps off"
  #define STR_GPS_ON           "gps on"
  #define STR_GPS_ACTIVE       "active"
  #define STR_GPS_SLEEP        "sleep"
  #define STR_GPS_NO_ACCESS    "Can't access GPS"
  #define STR_GPS_SAT          "sat"
  #define STR_GPS_POS          "pos"
  #define STR_GPS_ALT          "alt"

  #define STR_NO_SENSORS       "No sensor readings"
  #define STR_SENS_GPS         "gps"
  #define STR_SENS_VOLTAGE     "voltage"
  #define STR_SENS_CURRENT     "current"
  #define STR_SENS_TEMP        "temperature"
  #define STR_SENS_HUMIDITY    "humidity"
  #define STR_SENS_PRESSURE    "pressure"
  #define STR_SENS_ALTITUDE    "altitude"
  #define STR_SENS_POWER       "power"
  #define STR_SENS_UNKNOWN     "unk"

  #define STR_AIRRAID_TITLE    "Tryvoga KR"
  #define STR_API_AGO          "API: %lds ago"
  #define STR_UPTIME           "Uptime: %lud %02u:%02u"
  #define STR_MSG_UNREAD       "MSG: %d unread"

  #define STR_ALERT_RECENT     "Recent adverts"
  #define STR_ALERT_REP_DISC   "Repeater disc"
  #define STR_ALERT_ADV_SENT   "Advert sent!"
  #define STR_ALERT_ADV_FAIL   "Advert failed.."
  #define STR_PRESS_JOYSTICK   "Now press joystick"
  #define STR_LOCKED_MENU      "Locked: Menu x2"
  #define STR_KEYS_LOCKED      "Keys locked"
  #define STR_UNLOCKED         "Unlocked"
  #define STR_GPS_ENABLED      "GPS: Enabled"
  #define STR_GPS_DISABLED     "GPS: Disabled"
  #define STR_BUZZER_OFF       "Buzzer: OFF"
  #define STR_BUZZER_ON        "Buzzer: ON"

  #define STR_PREVIEW_UNREAD   "Unread: %d"

#endif

// Великий текст (розмір 2/3)
#ifdef UI_LARGE_CYRILLIC
  #define STR_L_MSG            "Вхідні: %d"
  #define STR_L_LOW_BATTERY    "Батарея сіла."
  #define STR_L_SHUTTING_DOWN  "Вимикаюсь!"
#else
  #define STR_L_MSG            "MSG: %d"
  #define STR_L_LOW_BATTERY    "Low Battery."
  #define STR_L_SHUTTING_DOWN  "Shutting Down!"
#endif
