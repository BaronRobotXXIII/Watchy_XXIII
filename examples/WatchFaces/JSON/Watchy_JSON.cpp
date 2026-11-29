#include "Watchy_JSON.h"

// A watch face that renders the watch's state as a pretty-printed JSON object,
// the way it would look in a code editor: monospace, dark theme.
//
// {
//   "time": "14:30",
//   "date": "2026-11-25",
//   "steps": 4096,
//   "activity": "walking",
//   "weather": {
//     "temp": 72,
//     "condition": "Clear"
//   }
// }
//
// At the top of every hour it also taps the hour (12h, 1-12) out in Morse
// code on the vibration motor, so you can read the time without looking.

#define LINE_HEIGHT   16   // vertical advance between JSON lines
#define LEFT_MARGIN    6   // x of the "{" and "}"
#define TOP_Y         36   // baseline of the first JSON line
#define MAX_COND_LEN  14   // truncate the weather condition to fit the screen

// Morse timing (ms). Standard ratios: dash = 3 dots, gap between elements
// = 1 dot, gap between digits = 3 dots. 100ms dots are easy to feel.
#define MORSE_UNIT      100
#define MORSE_DOT       (1 * MORSE_UNIT)
#define MORSE_DASH      (3 * MORSE_UNIT)
#define MORSE_ELEM_GAP  (1 * MORSE_UNIT)
#define MORSE_DIGIT_GAP (3 * MORSE_UNIT)
#define MORSE_LEAD_IN   600 // pause before the code so it isn't mistaken for a tap

// Digits 0-9 in Morse; every digit is exactly five elements.
static const char *MORSE_DIGITS[10] = {
    "-----", ".----", "..---", "...--", "....-",
    ".....", "-....", "--...", "---..", "----."
};

// Survives deep sleep, so the chime fires once per hour no matter how many
// times the face is redrawn during minute :00 (button presses, menu exits).
static RTC_DATA_ATTR int8_t lastChimedHour = -1;

// Zero-padded two-digit helper (BIOS font has no printf padding).
static String pad2(int v){
    String s = String(v);
    if(v < 10) s = "0" + s;
    return s;
}

void WatchyJSON::drawWatchFace(){
    display.fillScreen(GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);
    display.setFont(&Px437_IBM_BIOS5pt7b);

    // --- title bar: "watchy.json" with an underline, editor-tab style ---
    display.setCursor(LEFT_MARGIN, 14);
    display.print("watchy.json");
    display.drawLine(0, 20, 199, 20, GxEPD_WHITE);

    // --- gather the data ---
    // 12/24h honours config.h (HOUR_12_24); keep it zero-padded for alignment.
    int displayHour = currentTime.Hour;
    if(HOUR_12_24 == 12){
        displayHour = ((currentTime.Hour + 11) % 12) + 1;
    }
    String timeStr = pad2(displayHour) + ":" + pad2(currentTime.Minute);

    // ISO 8601 date: YYYY-MM-DD
    String dateStr = String(tmYearToCalendar(currentTime.Year)) + "-" +
                     pad2(currentTime.Month) + "-" + pad2(currentTime.Day);

    // Reset the step counter at midnight, same as the stock faces.
    if(currentTime.Hour == 0 && currentTime.Minute == 0){
        sensor.resetStepCounter();
    }
    uint32_t stepCount = sensor.getCounter();

    weatherData currentWeather = getWeatherData();
    String tempStr = String(currentWeather.temperature);
    String condition = currentWeather.weatherDescription;
    if(condition.length() == 0){
        condition = WIFI_CONFIGURED ? "unknown" : "offline";
    }
    if(condition.length() > MAX_COND_LEN){
        condition = condition.substring(0, MAX_COND_LEN);
    }

    // --- render the JSON, line by line (line index drives the y position) ---
    printLine(0, "{");
    printKeyValue(1, "  ", "time",     timeStr,           true,  true);
    printKeyValue(2, "  ", "date",     dateStr,           true,  true);
    printKeyValue(3, "  ", "steps",    String(stepCount), false, true);
    printKeyValue(4, "  ", "activity", activityName(),    true,  true);
    printLine(5, "  \"weather\": {");
    printKeyValue(6, "    ", "temp",      tempStr,   false, true);
    printKeyValue(7, "    ", "condition", condition, true,  false);
    printLine(8, "  }");
    printLine(9, "}");

    // Terminal-style cursor block after the closing brace.
    display.fillRect(LEFT_MARGIN + 10, TOP_Y + 9 * LINE_HEIGHT - 9, 6, 11, GxEPD_WHITE);

    // --- hourly haptic Morse chime ---
    if(currentTime.Minute == 0 && currentTime.Hour != lastChimedHour){
        lastChimedHour = currentTime.Hour;
        chimeHourMorse();
    }
}

// Places the cursor at the given JSON line index and prints text there.
void WatchyJSON::printLine(int line, const char *text){
    display.setCursor(LEFT_MARGIN, TOP_Y + line * LINE_HEIGHT);
    display.print(text);
}

// Prints one `indent"key": value[,]` row at the given JSON line index.
void WatchyJSON::printKeyValue(int line, const char *indent, const char *key,
                               const String &value, bool quoted,
                               bool trailingComma){
    printLine(line, indent);
    display.print("\"");
    display.print(key);
    display.print("\": ");
    if(quoted) display.print("\"");
    display.print(value);
    if(quoted) display.print("\"");
    if(trailingComma) display.print(",");
}

// BMA423 on-chip activity recognition, enabled in Watchy::_bmaConfig().
const char *WatchyJSON::activityName(){
    switch(sensor.getActivityState()){
        case BMA423_USER_STATIONARY: return "still";
        case BMA423_USER_WALKING:    return "walking";
        case BMA423_USER_RUNNING:    return "running";
        default:                     return "unknown";
    }
}

// Taps the current hour (12h, so 1-12) in Morse, digit by digit.
// e.g. 3 o'clock -> "...--", 12 o'clock -> ".----" then "..---".
void WatchyJSON::chimeHourMorse(){
    int hour12 = ((currentTime.Hour + 11) % 12) + 1;
    String digits = String(hour12);

    delay(MORSE_LEAD_IN);
    for(unsigned int d = 0; d < digits.length(); d++){
        if(d > 0) delay(MORSE_DIGIT_GAP);
        const char *code = MORSE_DIGITS[digits[d] - '0'];
        for(int e = 0; code[e] != '\0'; e++){
            if(e > 0) delay(MORSE_ELEM_GAP);
            morsePulse(code[e] == '.' ? MORSE_DOT : MORSE_DASH);
        }
    }
}

// One solid motor pulse; always leaves the motor off.
void WatchyJSON::morsePulse(uint16_t ms){
    pinMode(VIB_MOTOR_PIN, OUTPUT);
    digitalWrite(VIB_MOTOR_PIN, HIGH);
    delay(ms);
    digitalWrite(VIB_MOTOR_PIN, LOW);
}
