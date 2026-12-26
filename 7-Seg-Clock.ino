/* Bits in order 1,2,3,4,5,6,7,8
Left Digits
.--2--.
|     |
3     1
|     |
.--4--
|     |
5     7
|     |
.--6--.
8 : lower light

Right digits
.--14--.
|     |
15     13
|     |
.--16--.
|     |
9     11
|     |
.--10--.
12 : higher light

*/

// ======================= WIFI =======================
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "wifi_credentials.h"
WebServer server(80);

// ====================== WEBSITE STUFF ===============
const char webpage[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-7">
<meta name="viewport" content="width=device-width, initial-scale=1">

<title>Clock Control</title>

<style>

body
{
    font-family: Arial, sans-serif;
    background-color: #111;
    color: white;

    max-width: 600px;
    margin: auto;
    padding: 20px;
}

h1
{
    text-align: center;
}

h2
{
    margin-top: 0;
}

.card
{
    background: #222;
    padding: 15px;
    border-radius: 10px;
    margin-bottom: 15px;
}

button
{
    width: 100%;
    padding: 12px;

    margin-top: 8px;

    border: none;
    border-radius: 8px;

    background-color: #3b82f6;
    color: white;

    font-size: 16px;
    cursor: pointer;
}

button:hover
{
    background-color: #2563eb;
}

button.secondary
{
    background-color: #4b5563;
}

button.secondary:hover
{
    background-color: #374151;
}

button.danger
{
    background-color: #dc2626;
}

button.danger:hover
{
    background-color: #b91c1c;
}

input
{
    width: 100%;
    padding: 10px;

    margin-top: 8px;
    margin-bottom: 8px;

    box-sizing: border-box;

    border: 1px solid #444;
    border-radius: 6px;

    background: #111;
    color: white;

    font-size: 16px;
}

input[type=range]
{
    width: 100%;
}

.fields
{
    display: flex;
    gap: 8px;
    align-items: center;
}

.fields input[type=number]
{
    flex: 1;
    min-width: 0;
    text-align: center;
}

.fields span
{
    color: #888;
}

.status
{
    line-height: 1.8;
}

.footer
{
    text-align: center;
    color: #888;
    margin-top: 20px;
    font-size: 12px;
}

</style>
</head>

<body>

<h1>🕒 Clock.local</h1>

<div class="card">

<h2>Status</h2>

<div class="status">

<b>Mode:</b> %MODE%<br>
<b>Clock:</b> %NOW%<br>
<b>Format:</b> %FORMAT%<br>
<b>Brightness:</b> %BRIGHTNESS%<br>
<b>Timer:</b> %TIMER% (%TIMER_STATE%)<br>
<b>Stopwatch:</b> %STOPWATCH% (%STOPWATCH_STATE%)<br>
<b>Alarm:</b> %ALARM% (%ALARM_STATE%)<br>
<b>Buzzer:</b> %BUZZER%<br>
<b>IP:</b> %IP%

</div>

</div>

<div class="card">

<h2>Mode</h2>

<form action="/mode" method="get">
<input type="hidden" name="m" value="clock">
<button type="submit">Clock</button>
</form>

<form action="/mode" method="get">
<input type="hidden" name="m" value="text">
<button type="submit">Text</button>
</form>

<form action="/mode" method="get">
<input type="hidden" name="m" value="timer">
<button type="submit">Timer</button>
</form>

<form action="/mode" method="get">
<input type="hidden" name="m" value="stopwatch">
<button type="submit">Stopwatch</button>
</form>

<form action="/mode" method="get">
<input type="hidden" name="m" value="alarm">
<button type="submit">Alarm</button>
</form>

</div>

<div class="card">

<h2>Display Controls</h2>

<form action="/timeformat" method="get">
<button type="submit">Toggle 12 / 24 Hour</button>
</form>

</div>

<div class="card">

<h2>Brightness</h2>

<form action="/brightness" method="get">

<input
    type="range"
    min="0"
    max="255"
    name="value"
    value="%BRIGHTNESS_VALUE%">

<button type="submit">
Apply Brightness
</button>

</form>

</div>

<div class="card">

<h2>Timer</h2>

<form action="/timer" method="get">

<input type="hidden" name="action" value="start">

<div class="fields">
<input type="number" name="h" min="0" max="99" value="%TIMER_H%"><span>h</span>
<input type="number" name="m" min="0" max="59" value="%TIMER_M%"><span>m</span>
<input type="number" name="s" min="0" max="59" value="%TIMER_S%"><span>s</span>
</div>

<button type="submit">
Start / Set Timer
</button>

</form>

<form action="/timer" method="get">
<input type="hidden" name="action" value="pause">
<button type="submit" class="secondary">%TIMER_PAUSE_LABEL%</button>
</form>

<form action="/timer" method="get">
<input type="hidden" name="action" value="reset">
<button type="submit" class="secondary">Reset Timer</button>
</form>

</div>

<div class="card">

<h2>Stopwatch</h2>

<form action="/stopwatch" method="get">
<input type="hidden" name="action" value="start">
<button type="submit">Start / Resume</button>
</form>

<form action="/stopwatch" method="get">
<input type="hidden" name="action" value="stop">
<button type="submit" class="secondary">Stop</button>
</form>

<form action="/stopwatch" method="get">
<input type="hidden" name="action" value="reset">
<button type="submit" class="secondary">Reset Stopwatch</button>
</form>

</div>

<div class="card">

<h2>Alarm</h2>

<form action="/alarm" method="get">

<input type="hidden" name="action" value="set">

<div class="fields">
<input type="number" name="h" min="0" max="23" value="%ALARM_H%"><span>h</span>
<input type="number" name="m" min="0" max="59" value="%ALARM_M%"><span>m</span>
<input type="number" name="s" min="0" max="59" value="%ALARM_S%"><span>s</span>
</div>

<button type="submit">
Set Alarm (24 hour)
</button>

</form>

<form action="/alarm" method="get">
<input type="hidden" name="action" value="enable">
<button type="submit" class="secondary">Enable Alarm</button>
</form>

<form action="/alarm" method="get">
<input type="hidden" name="action" value="disable">
<button type="submit" class="secondary">Disable Alarm</button>
</form>

<form action="/alarm" method="get">
<input type="hidden" name="action" value="stop">
<button type="submit" class="danger">Stop Buzzer</button>
</form>

</div>

<div class="card">

<h2>Text Message</h2>

<form action="/setText" method="get">

<input
    type="text"
    name="text"
    value="%TEXT%">

<button type="submit">
Update Text
</button>

</form>

</div>

<div class="footer">
ESP32 NTP Clock Controller
</div>

</body>
</html>
)rawliteral";

// ===== CLOCK IMPLEMENTATION & WIFI RECONNECT ========
#include <time.h>

unsigned long lastSyncAttempt = 0;
const unsigned long syncInterval = 24UL * 60UL * 60UL * 1000UL; // 24 hours
const unsigned long wifiRetryInterval = 30000;                  // 30 seconds
unsigned long lastWiFiRetry = 0;
bool wasConnected = false;

unsigned long lastColonToggle = 0;
const unsigned long colonPeriod = 500; // 500 ms on, 500 ms off

unsigned long lastDisplayRefresh = 0;

bool colonOn = true;

// ======================= BRIGHTNESS LEVELS =======================
// Brightness is stored as an 8-bit PWM value (0 = off, 255 = full on).
// These are the two levels the future photoresistor auto-brightness
// mode will switch between.
const uint8_t BRIGHTNESS_LOW_PERCENT = 1;
const uint8_t BRIGHTNESS_HIGH_PERCENT = 10;
const uint8_t BRIGHTNESS_LOW = (255 * BRIGHTNESS_LOW_PERCENT + 50) / 100;   // 3  (~1%)
const uint8_t BRIGHTNESS_HIGH = (255 * BRIGHTNESS_HIGH_PERCENT + 50) / 100; // 26 (~10%)

// =====================SETTINGS======================
enum DisplayMode
{
  MODE_TEXT = 0,
  MODE_CLOCK = 1,
  MODE_TIMER = 2,
  MODE_STOPWATCH = 3,
  MODE_ALARM = 4
};

struct Settings
{
  int mode = MODE_CLOCK;

  bool twelveHour = true;

  uint8_t brightness = BRIGHTNESS_HIGH; // boot at 10%

  String text = "HELLO WORLD";
};

Settings settings;

// ======================= TIMER =======================
// Counts down from a duration (max 99:59:59).
// Uses millis() so it keeps running while the web UI is being used.

struct TimerState
{
  bool running = false;
  bool paused = false;
  bool finished = false;

  unsigned long durationMs = 10UL * 60UL * 1000UL; // default 10 minutes
  unsigned long endTime = 0;
  unsigned long remainingMs = 10UL * 60UL * 1000UL;
};

TimerState timerState;

// Set when the timer reaches 0 and the buzzer should sound.
bool timerAlarmActive = false;
unsigned long timerAlarmStart = 0;

// ======================= STOPWATCH =======================
// Counts up from the moment it is started. Stop pauses it,
// Start/Resume continues, Reset goes back to 0.

struct StopwatchState
{
  bool running = false;
  unsigned long startTime = 0;
  unsigned long elapsedMs = 0;
};

StopwatchState stopwatchState;

// ======================= ALARM =======================
// Fires once per day when the local clock matches the set time.

struct AlarmState
{
  bool enabled = true;
  bool ringing = false;

  int hour = 7;
  int minute = 0;
  int second = 0;

  int lastTriggeredDay = -1; // tm_yday of the last trigger
  unsigned long ringStart = 0;
};

AlarmState alarmState;

unsigned long lastAlarmCheck = 0;
const unsigned long alarmCheckPeriod = 200; // ms

// ======================= BUZZER =======================
// Buzzer output pin.
// Set buzzerPin to -1 to disable the buzzer completely.
//
// This assumes an ACTIVE buzzer (it beeps when the pin is high).
// For a PASSIVE buzzer, drive the pin with a PWM tone instead of
// a steady HIGH in buzzerWrite().
const int buzzerPin = 23;

// Set to false if your buzzer is active-low.
const bool buzzerActiveHigh = true;

// How long the buzzer rings before silencing itself automatically.
const unsigned long buzzerAutoStopMs = 60000; // 60 seconds

struct BuzzerState
{
  bool on = false;
  unsigned long lastToggle = 0;
};

BuzzerState buzzerState;

// ======================= NTP =======================
const char *ntpServer = "pool.ntp.org";

// Pacific Time
const long gmtOffset_sec = -8 * 3600;
const int daylightOffset_sec = 3600;

// ======================= PINS =======================
int clkPin = 18;
int sdiPin = 19;
int lePin = 21;
int oePin = 22;

// Reserved for the photoresistor auto-brightness sensor (not implemented yet).
// Wire the midpoint of the LDR / fixed-resistor voltage divider to this pin.
// GPIO 34 is input-only and on ADC1, so it does not conflict with WiFi.
const int ldrPin = 34; // ADC1_CH6

// ======================= Brightness =======================
const int pwmChannel = 0;
const int pwmFreq = 240;
const int pwmResolution = 8;

// The display's OE pin is active-low, so the PWM duty is inverted:
// a higher settings.brightness value means more on-time (brighter display).
void applyBrightness()
{
  ledcWrite(pwmChannel, 255 - settings.brightness);
}

// ======================= TIMER (display refresh) =======================
hw_timer_t *timer = NULL;

// ======================= DISPLAY DATA =======================
String inputString = "000000";

// Staging buffer: written by encodeAndPack() with interrupts disabled.
volatile uint16_t dataWords[3] = {
    0b1101100110000101,
    0b1111010101011111,
    0b1111010011010110};

// Snapshot used by the ISR for one complete frame. It is only
// replaced at the start of a frame, so the shift register can
// never see a half-updated set of words.
volatile uint16_t frameWords[3] = {0, 0, 0};
volatile bool framePending = false;

volatile int currentByte = 0;
volatile int currentBit = 15;

// Start in the HIGH phase so the first interrupt runs the LOW
// (data setup) half of the clock cycle. Otherwise the very first
// frame is shifted by one bit and shows garbage until it latches.
volatile bool clkState = true;
volatile bool bit = 1;

// ======================= SCROLL SYSTEM =======================

int scrollPos = 0;
unsigned long lastScrollTime = 0;

const unsigned long initialPause = 2000;
const unsigned long scrollPeriod = 1000;

bool firstDisplay = true;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// ============================================================
// YOU MUST IMPLEMENT THIS (your segment mapping)
// ============================================================
uint16_t encodeChar(char c, int i)
{
  bool isLeft = (i % 2 == 0);

  // normalize
  if (c >= 'a' && c <= 'z')
    c -= 32;

  if (isLeft)
  {
    switch (c)
    {
    //         123456789X123456
    case 'A':
      return 0b1111101000000000;
    case 'B':
      return 0b0011111000000000;
    case 'C':
      return 0b0110110000000000;
    case 'D':
      return 0b1001111000000000;
    case 'E':
      return 0b0111110000000000;
    case 'F':
      return 0b0111100000000000;
    case 'G':
      return 0b0110111000000000;
    case 'H':
      return 0b0011101000000000;
    case 'I':
      return 0b0100100000000000;
    case 'J':
      return 0b0100011000000000;
    case 'K':
      return 0b0111101100000000;
    case 'L':
      return 0b0010110000000000;
    case 'M':
      return 0b0101101000000000;
    case 'N':
      return 0b0001101000000000;
    case 'O':
      return 0b0001111000000000;
    case 'P':
      return 0b1111100000000000;
    case 'Q':
      return 0b1111001000000000;
    case 'R':
      return 0b0001100000000000;
    case 'S':
      return 0b0110011000000000;
    case 'T':
      return 0b0011110000000000;
    case 'U':
      return 0b0000111000000000;
    case 'V':
      return 0b1010010000000000;
    case 'W':
      return 0b1011010000000000;
    case 'X':
      return 0b0000101000000000;
    case 'Y':
      return 0b1011011000000000;
    case 'Z':
      return 0b1100110000000000;
    case '0':
      return 0b1110111000000000;
    case '1':
      return 0b1000001000000000;
    case '2':
      return 0b1101110000000000;
    case '3':
      return 0b1101011000000000;
    case '4':
      return 0b1011001000000000;
    case '5':
      return 0b0111011000000000;
    case '6':
      return 0b0111111000000000;
    case '7':
      return 0b1100001000000000;
    case '8':
      return 0b1111111000000000;
    case '9':
      return 0b1111011000000000;
    default:
      return 0x0000;
    }
  }
  else
  {
    switch (c)
    {
    //         123456789X123456
    case 'A':
      return 0b0000000010101111;
    case 'B':
      return 0b0000000011100011;
    case 'C':
      return 0b0000000011000110;
    case 'D':
      return 0b0000000011101001;
    case 'E':
      return 0b0000000011000111;
    case 'F':
      return 0b0000000010000111;
    case 'G':
      return 0b0000000011100110;
    case 'H':
      return 0b0000000010100011;
    case 'I':
      return 0b0000000010000100;
    case 'J':
      return 0b0000000001100100;
    case 'K':
      return 0b0000000010100111;
    case 'L':
      return 0b0000000011000010;
    case 'M':
      return 0b0000000010100101;
    case 'N':
      return 0b0000000010100001;
    case 'O':
      return 0b0000000011100001;
    case 'P':
      return 0b0000000010001111;
    case 'Q':
      return 0b0000000000101111;
    case 'R':
      return 0b0000000010000001;
    case 'S':
      return 0b0000000001100110;
    case 'T':
      return 0b0000000011000011;
    case 'U':
      return 0b0000000011100000;
    case 'V':
      return 0b0000000001001010;
    case 'W':
      return 0b0000000001001011;
    case 'X':
      return 0b0000000010100000;
    case 'Y':
      return 0b0000000001101011;
    case 'Z':
      return 0b0000000011001100;
    case '0':
      return 0b0000000011101110;
    case '1':
      return 0b0000000000101000;
    case '2':
      return 0b0000000011001101;
    case '3':
      return 0b0000000001101101;
    case '4':
      return 0b0000000000101011;
    case '5':
      return 0b0000000001100111;
    case '6':
      return 0b0000000011100111;
    case '7':
      return 0b0000000000101100;
    case '8':
      return 0b0000000011101111;
    case '9':
      return 0b0000000001101111;
    default:
      return 0x0000;
    }
  }
}

// ============================================================
// CONNECT TO NETWORK
// ============================================================
void connectWiFi()
{
  Serial.print("Connecting to WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");
}

// ============================================================
// HANDLE NTP TIME
// ============================================================
void getNTPTime()
{
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  struct tm timeinfo;

  Serial.print("Waiting for NTP");

  while (!getLocalTime(&timeinfo))
  {
    Serial.print(".");
    delay(500);
  }

  Serial.println();
  Serial.println("NTP synchronized");

  Serial.printf("Epoch = %ld\n", time(nullptr));

  Serial.printf("Current time = %02d:%02d:%02d\n",
                timeinfo.tm_hour,
                timeinfo.tm_min,
                timeinfo.tm_sec);
}

// ============================================================
// Synchronize the clock
// ============================================================
void synchronizeClock()
{
  Serial.println("Synchronizing clock...");
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  struct tm timeinfo;

  if (getLocalTime(&timeinfo, 10000))
  {
    Serial.println("Clock synchronized.");
    lastSyncAttempt = millis();
  }
  else
  {
    Serial.println("Synchronization failed.");
  }
}

// ============================================================
// TIME FORMATTING HELPERS
// ============================================================
String formatDurationSeconds(unsigned long totalSeconds)
{
  const unsigned long maxSeconds = 99UL * 3600UL + 59UL * 60UL + 59UL;

  if (totalSeconds > maxSeconds)
    totalSeconds = maxSeconds;

  int hours = totalSeconds / 3600UL;
  int minutes = (totalSeconds % 3600UL) / 60UL;
  int seconds = totalSeconds % 60UL;

  char buf[7];
  snprintf(buf, sizeof(buf), "%02d%02d%02d", hours, minutes, seconds);

  return String(buf);
}

String formatClockTime(const struct tm &timeinfo)
{
  int hour = timeinfo.tm_hour;

  if (settings.twelveHour)
  {
    hour = hour % 12;
    if (hour == 0)
      hour = 12;
  }

  char buf[7];
  snprintf(buf, sizeof(buf), "%02d%02d%02d",
           hour,
           timeinfo.tm_min,
           timeinfo.tm_sec);

  return String(buf);
}

// "123456" -> "12:34:56"
String addColons(const String &digits)
{
  if (digits.length() != 6)
    return digits;

  return digits.substring(0, 2) + ":" +
         digits.substring(2, 4) + ":" +
         digits.substring(4, 6);
}

// ============================================================
// TIMER
// ============================================================
void startTimer(unsigned long durationMs)
{
  if (durationMs == 0)
    return;

  timerState.durationMs = durationMs;
  timerState.remainingMs = durationMs;
  timerState.endTime = millis() + durationMs;

  timerState.running = true;
  timerState.paused = false;
  timerState.finished = false;

  timerAlarmActive = false;

  Serial.print("Timer started: ");
  Serial.println(durationMs / 1000);
}

void pauseTimer()
{
  if (!timerState.running)
    return;

  unsigned long now = millis();

  if ((int32_t)(now - timerState.endTime) >= 0)
  {
    timerState.remainingMs = 0;
    timerState.running = false;
    timerState.paused = false;
    timerState.finished = true;

    timerAlarmActive = true;
    timerAlarmStart = now;

    Serial.println("Timer finished.");
    return;
  }

  timerState.remainingMs = timerState.endTime - now;

  timerState.running = false;
  timerState.paused = true;

  Serial.println("Timer paused.");
}

void resumeTimer()
{
  if (!timerState.paused)
    return;

  timerState.endTime = millis() + timerState.remainingMs;

  timerState.running = true;
  timerState.paused = false;

  Serial.println("Timer resumed.");
}

void resetTimer()
{
  timerState.running = false;
  timerState.paused = false;
  timerState.finished = false;

  timerState.remainingMs = timerState.durationMs;

  timerAlarmActive = false;

  Serial.println("Timer reset.");
}

unsigned long getTimerRemaining()
{
  if (timerState.running)
  {
    unsigned long now = millis();

    if ((int32_t)(now - timerState.endTime) >= 0)
      return 0;

    return timerState.endTime - now;
  }

  return timerState.remainingMs;
}

String getTimerString()
{
  unsigned long remainingMs = getTimerRemaining();

  // Round up so a 10 second timer shows 10 until the first
  // full second has elapsed, then 9, 8, ... 1, 0.
  unsigned long totalSeconds = (remainingMs + 999UL) / 1000UL;

  return formatDurationSeconds(totalSeconds);
}

// Checks whether the timer has reached 0 and requests the buzzer.
void updateTimerState()
{
  if (!timerState.running)
    return;

  unsigned long now = millis();

  if ((int32_t)(now - timerState.endTime) < 0)
    return;

  timerState.remainingMs = 0;
  timerState.running = false;
  timerState.paused = false;
  timerState.finished = true;

  timerAlarmActive = true;
  timerAlarmStart = now;

  Serial.println("Timer finished.");

  if (settings.mode == MODE_TIMER)
    refreshModeDisplay(true);
}

// ============================================================
// STOPWATCH
// ============================================================
void startStopwatch()
{
  if (stopwatchState.running)
    return;

  stopwatchState.startTime = millis();
  stopwatchState.running = true;

  Serial.println("Stopwatch started.");
}

void stopStopwatch()
{
  if (!stopwatchState.running)
    return;

  stopwatchState.elapsedMs += millis() - stopwatchState.startTime;
  stopwatchState.running = false;

  Serial.println("Stopwatch stopped.");
}

void resetStopwatch()
{
  stopwatchState.running = false;
  stopwatchState.elapsedMs = 0;

  Serial.println("Stopwatch reset.");
}

unsigned long getStopwatchElapsed()
{
  if (stopwatchState.running)
    return stopwatchState.elapsedMs + (millis() - stopwatchState.startTime);

  return stopwatchState.elapsedMs;
}

String getStopwatchString()
{
  return formatDurationSeconds(getStopwatchElapsed() / 1000UL);
}

// ============================================================
// ALARM
// ============================================================
void setAlarm(int hour, int minute, int second)
{
  alarmState.hour = constrain(hour, 0, 23);
  alarmState.minute = constrain(minute, 0, 59);
  alarmState.second = constrain(second, 0, 59);

  alarmState.enabled = true;
  alarmState.ringing = false;
  alarmState.lastTriggeredDay = -1;

  Serial.printf("Alarm set to %02d:%02d:%02d\n",
                alarmState.hour,
                alarmState.minute,
                alarmState.second);
}

void enableAlarm()
{
  alarmState.enabled = true;
  alarmState.lastTriggeredDay = -1;

  Serial.println("Alarm enabled.");
}

void disableAlarm()
{
  alarmState.enabled = false;
  alarmState.ringing = false;

  Serial.println("Alarm disabled.");
}

String getAlarmString()
{
  char buf[7];
  snprintf(buf, sizeof(buf), "%02d%02d%02d",
           alarmState.hour,
           alarmState.minute,
           alarmState.second);

  return String(buf);
}

// Fires the alarm once per day when the clock matches the set time.
void updateAlarm()
{
  unsigned long now = millis();

  if (now - lastAlarmCheck < alarmCheckPeriod)
    return;

  lastAlarmCheck = now;

  if (!alarmState.enabled || alarmState.ringing)
    return;

  struct tm timeinfo;

  if (!getLocalTime(&timeinfo, 0))
    return;

  if (timeinfo.tm_hour != alarmState.hour ||
      timeinfo.tm_min != alarmState.minute ||
      timeinfo.tm_sec != alarmState.second)
    return;

  if (alarmState.lastTriggeredDay == timeinfo.tm_yday)
    return;

  alarmState.lastTriggeredDay = timeinfo.tm_yday;
  alarmState.ringing = true;
  alarmState.ringStart = now;

  Serial.println("Alarm!");
}

// ============================================================
// BUZZER
// ============================================================
void buzzerWrite(bool on)
{
  if (buzzerPin < 0)
    return;

  digitalWrite(buzzerPin, (on == buzzerActiveHigh) ? HIGH : LOW);
}

void silenceBuzzer()
{
  timerAlarmActive = false;
  alarmState.ringing = false;

  buzzerState.on = false;
  buzzerWrite(false);

  Serial.println("Buzzer silenced.");
}

// Beeps while the timer or alarm wants attention.
void updateBuzzer()
{
  unsigned long now = millis();

  if (timerAlarmActive && now - timerAlarmStart >= buzzerAutoStopMs)
    timerAlarmActive = false;

  if (alarmState.ringing && now - alarmState.ringStart >= buzzerAutoStopMs)
    alarmState.ringing = false;

  bool shouldSound = timerAlarmActive || alarmState.ringing;

  if (!shouldSound)
  {
    if (buzzerState.on)
    {
      buzzerState.on = false;
      buzzerWrite(false);
    }

    return;
  }

  // 350 ms on, 350 ms off.
  const unsigned long beepPeriod = 350;

  if (now - buzzerState.lastToggle >= beepPeriod)
  {
    buzzerState.lastToggle = now;
    buzzerState.on = !buzzerState.on;
    buzzerWrite(buzzerState.on);
  }
}

// ============================================================
// DISPLAY REFRESH
// ============================================================
bool modeUsesColon()
{
  switch (settings.mode)
  {
  case MODE_CLOCK:
    return true;

  case MODE_TIMER:
    return timerState.running;

  case MODE_STOPWATCH:
    return stopwatchState.running;

  default:
    return false;
  }
}

bool modeShowsColon()
{
  switch (settings.mode)
  {
  case MODE_CLOCK:
    return colonOn;

  case MODE_TIMER:
    return timerState.running ? colonOn : true;

  case MODE_STOPWATCH:
    return stopwatchState.running ? colonOn : true;

  case MODE_ALARM:
    return true;

  default:
    return false;
  }
}

void refreshModeDisplay(bool force)
{
  String newString = inputString;

  switch (settings.mode)
  {
  case MODE_CLOCK:
  {
    struct tm timeinfo;

    if (getLocalTime(&timeinfo))
      newString = formatClockTime(timeinfo);

    break;
  }

  case MODE_TIMER:
    newString = getTimerString();
    break;

  case MODE_STOPWATCH:
    newString = getStopwatchString();
    break;

  case MODE_ALARM:
    newString = getAlarmString();
    break;

  default:
    return;
  }

  if (force || newString != inputString)
  {
    inputString = newString;
    encodeAndPack();
  }
}

// Initially set the display string
void setupDisplay()
{
  if (settings.mode == MODE_TEXT)
  {
    inputString = settings.text;
    scrollPos = 0;
    firstDisplay = true;
    lastScrollTime = millis();
    return;
  }

  if (settings.mode == MODE_CLOCK)
  {
    struct tm timeinfo;

    if (!getLocalTime(&timeinfo))
    {
      Serial.println("getLocalTime failed");
      inputString = "000000";
      return;
    }
  }

  refreshModeDisplay(true);
}

// ============================================================
// PACK 6 CHARS → 3x 16-bit WORDS
// ============================================================
void encodeAndPack()
{
  uint16_t displayChars[6];
  uint16_t w0;
  uint16_t w1;
  uint16_t w2;

  int len = inputString.length();

  if (len <= 6)
  {
    for (int i = 0; i < 6; i++)
    {
      char displayChar = ' ';

      if (i < len)
        displayChar = inputString[i];

      displayChars[i] = encodeChar(displayChar, i);
    }
  }
  else
  {
    String scrollString = inputString + " ";
    int scrollLen = scrollString.length();

    for (int i = 0; i < 6; i++)
    {
      char displayChar =
          scrollString[(scrollPos + i) % scrollLen];

      displayChars[i] = encodeChar(displayChar, i);
    }
  }

  w0 = (displayChars[0] | displayChars[1]);
  w1 = (displayChars[2] | displayChars[3]);
  w2 = (displayChars[4] | displayChars[5]);

  const uint16_t colonMask = (1 << 4) | (1 << 8);

  if (modeShowsColon())
  {
    w0 |= colonMask;
    w1 |= colonMask;
    w2 |= colonMask;
  }

  // Stage the complete frame and let the ISR pick it up at the
  // start of its next frame. Interrupts are disabled during the
  // three writes so the ISR can never latch a mixed frame.
  portENTER_CRITICAL(&mux);
  dataWords[0] = w0;
  dataWords[1] = w1;
  dataWords[2] = w2;
  framePending = true;
  portEXIT_CRITICAL(&mux);
}

// ---------------- ISR: FULL SHIFT ENGINE ----------------
void IRAM_ATTR onClock()
{

  clkState = !clkState;
  if (clkState == LOW)
  {
    digitalWrite(clkPin, LOW);

    // ---- FRAME START: take a consistent snapshot ----
    if (currentByte == 0 && currentBit == 15 && framePending)
    {
      frameWords[0] = dataWords[0];
      frameWords[1] = dataWords[1];
      frameWords[2] = dataWords[2];
      framePending = false;
    }

    // ---- DATA STABLE PHASE (CLOCK LOW) ----
    if (currentByte < 3)
    {
      // compute NEXT bit early (stable window)
      uint8_t bit = (frameWords[currentByte] >> currentBit) & 0x01;
      digitalWrite(sdiPin, bit);
    }
  }

  // ---- CLOCK EDGE (SHIFT OCCURS HERE) ----
  else
  {
    if (currentByte < 3)
    {
      digitalWrite(clkPin, HIGH);
      currentBit--;

      if (currentBit < 0)
      {
        currentBit = 15;
        currentByte++;
      }
    }

    else if (currentByte == 3)
    {
      // latch at end of frame
      digitalWrite(lePin, HIGH);
      currentByte++;
    }
    else
    {
      digitalWrite(lePin, LOW);
      currentByte = 0;
    }
  }
}

// ========================= Webpage Handlers ================

String modeName()
{
  switch (settings.mode)
  {
  case MODE_TEXT:
    return "TEXT";

  case MODE_CLOCK:
    return "CLOCK";

  case MODE_TIMER:
    return "TIMER";

  case MODE_STOPWATCH:
    return "STOPWATCH";

  case MODE_ALARM:
    return "ALARM";

  default:
    return "UNKNOWN";
  }
}

String timerStateText()
{
  if (timerState.running)
    return "running";

  if (timerState.paused)
    return "paused";

  if (timerState.finished)
    return "finished";

  return "ready";
}

String alarmStateText()
{
  if (alarmState.ringing)
    return "RINGING";

  if (alarmState.enabled)
    return "enabled";

  return "disabled";
}

void redirectHome()
{
  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

void handleRoot()
{
  String html = webpage;

  html.replace("%MODE%", modeName());

  String nowString = "--:--:--";
  struct tm timeinfo;

  if (getLocalTime(&timeinfo))
    nowString = addColons(formatClockTime(timeinfo));

  html.replace("%NOW%", nowString);

  html.replace("%FORMAT%", settings.twelveHour ? "12 Hour" : "24 Hour");

  html.replace("%BRIGHTNESS%", String((settings.brightness * 100 + 127) / 255) + "%");

  html.replace("%TEXT%", settings.text);

  html.replace("%IP%", WiFi.localIP().toString());

  html.replace("%BRIGHTNESS_VALUE%", String(settings.brightness));

  // Timer
  html.replace("%TIMER%", addColons(getTimerString()));
  html.replace("%TIMER_STATE%", timerStateText());
  html.replace("%TIMER_PAUSE_LABEL%",
               timerState.running ? "Pause Timer" : "Resume Timer");
  html.replace("%TIMER_H%", String(timerState.durationMs / 3600000UL));
  html.replace("%TIMER_M%", String((timerState.durationMs / 60000UL) % 60UL));
  html.replace("%TIMER_S%", String((timerState.durationMs / 1000UL) % 60UL));

  // Stopwatch
  html.replace("%STOPWATCH%", addColons(getStopwatchString()));
  html.replace("%STOPWATCH_STATE%", stopwatchState.running ? "running" : "stopped");

  // Alarm
  html.replace("%ALARM%", addColons(getAlarmString()));
  html.replace("%ALARM_STATE%", alarmStateText());
  html.replace("%ALARM_H%", String(alarmState.hour));
  html.replace("%ALARM_M%", String(alarmState.minute));
  html.replace("%ALARM_S%", String(alarmState.second));

  // Buzzer
  if (buzzerPin < 0)
    html.replace("%BUZZER%", "placeholder (pin not set)");
  else
    html.replace("%BUZZER%", "GPIO " + String(buzzerPin));

  server.send(200, "text/html", html);
}

void handleSetText()
{
  if (server.hasArg("text"))
  {
    settings.text = server.arg("text");
    settings.mode = MODE_TEXT;

    inputString = settings.text;
    scrollPos = 0;
    firstDisplay = true;
    lastScrollTime = millis();

    encodeAndPack();

    Serial.print("New text: ");
    Serial.println(settings.text);
  }

  redirectHome();
}

void handleMode()
{
  String m = server.arg("m");
  int newMode = settings.mode;

  if (m == "clock")
    newMode = MODE_CLOCK;
  else if (m == "text")
    newMode = MODE_TEXT;
  else if (m == "timer")
    newMode = MODE_TIMER;
  else if (m == "stopwatch")
    newMode = MODE_STOPWATCH;
  else if (m == "alarm")
    newMode = MODE_ALARM;
  else
    newMode = (settings.mode == MODE_CLOCK) ? MODE_TEXT : MODE_CLOCK;

  settings.mode = newMode;

  if (newMode == MODE_TEXT)
  {
    inputString = settings.text;
    scrollPos = 0;
    firstDisplay = true;
    lastScrollTime = millis();

    encodeAndPack();
  }
  else
  {
    refreshModeDisplay(true);
  }

  Serial.print("Mode: ");
  Serial.println(modeName());

  redirectHome();
}

void handleTimeFormat()
{
  settings.twelveHour = !settings.twelveHour;

  if (settings.mode == MODE_CLOCK)
    refreshModeDisplay(true);

  redirectHome();
}

void handleBrightness()
{
  if (server.hasArg("value"))
  {
    settings.brightness =
        constrain(server.arg("value").toInt(), 0, 255);

    applyBrightness();
  }

  redirectHome();
}

void handleTimerControl()
{
  String action = server.arg("action");

  if (action == "start")
  {
    unsigned long durationMs = timerState.durationMs;

    if (server.hasArg("h") || server.hasArg("m") || server.hasArg("s"))
    {
      int h = constrain(server.arg("h").toInt(), 0, 99);
      int m = constrain(server.arg("m").toInt(), 0, 59);
      int s = constrain(server.arg("s").toInt(), 0, 59);

      durationMs = ((unsigned long)h * 3600UL +
                    (unsigned long)m * 60UL +
                    (unsigned long)s) *
                   1000UL;
    }

    if (durationMs > 0)
    {
      startTimer(durationMs);
      settings.mode = MODE_TIMER;
      refreshModeDisplay(true);
    }
  }
  else if (action == "pause")
  {
    if (timerState.running)
      pauseTimer();
    else if (timerState.paused)
      resumeTimer();

    settings.mode = MODE_TIMER;
    refreshModeDisplay(true);
  }
  else if (action == "reset")
  {
    resetTimer();

    settings.mode = MODE_TIMER;
    refreshModeDisplay(true);
  }

  redirectHome();
}

void handleStopwatchControl()
{
  String action = server.arg("action");

  if (action == "start")
  {
    startStopwatch();
    settings.mode = MODE_STOPWATCH;
    refreshModeDisplay(true);
  }
  else if (action == "stop")
  {
    stopStopwatch();
    settings.mode = MODE_STOPWATCH;
    refreshModeDisplay(true);
  }
  else if (action == "reset")
  {
    resetStopwatch();
    settings.mode = MODE_STOPWATCH;
    refreshModeDisplay(true);
  }

  redirectHome();
}

void handleAlarmControl()
{
  String action = server.arg("action");

  if (action == "set")
  {
    int h = constrain(server.arg("h").toInt(), 0, 23);
    int m = constrain(server.arg("m").toInt(), 0, 59);
    int s = constrain(server.arg("s").toInt(), 0, 59);

    setAlarm(h, m, s);

    settings.mode = MODE_ALARM;
    refreshModeDisplay(true);
  }
  else if (action == "enable")
  {
    enableAlarm();
  }
  else if (action == "disable")
  {
    disableAlarm();
  }
  else if (action == "stop")
  {
    silenceBuzzer();
  }

  redirectHome();
}

// ---------------- SETUP ----------------
void setup()
{
  Serial.begin(115200);

  pinMode(clkPin, OUTPUT);
  pinMode(sdiPin, OUTPUT);
  pinMode(lePin, OUTPUT);
  pinMode(oePin, OUTPUT);

  digitalWrite(clkPin, LOW);
  digitalWrite(sdiPin, LOW);
  digitalWrite(lePin, LOW);

  // Configure the buzzer output (pin 23 by default).
  if (buzzerPin >= 0)
  {
    pinMode(buzzerPin, OUTPUT);
    buzzerWrite(false);
  }

  ledcSetup(pwmChannel, pwmFreq, pwmResolution);
  ledcAttachPin(oePin, pwmChannel);
  applyBrightness();

  connectWiFi();

  // Webpage Setup
  if (MDNS.begin("clock"))
  {
    MDNS.addService("http", "tcp", 80);

    Serial.println("mDNS started");
    Serial.println("Open http://clock.local");
  }
  else
  {
    Serial.println("mDNS failed");
  }

  server.on("/", handleRoot);
  server.on("/setText", handleSetText);
  server.on("/mode", handleMode);
  server.on("/timeformat", handleTimeFormat);
  server.on("/brightness", handleBrightness);
  server.on("/timer", handleTimerControl);
  server.on("/stopwatch", handleStopwatchControl);
  server.on("/alarm", handleAlarmControl);

  server.begin();

  Serial.println("Web server started");

  getNTPTime();
  setupDisplay();
  encodeAndPack();

  timer = timerBegin(0, 80, true);
  timerAttachInterrupt(timer, &onClock, true);
  timerAlarmWrite(timer, 500, true);
  timerAlarmEnable(timer);

  lastScrollTime = millis();
  lastColonToggle = millis();
  lastAlarmCheck = millis();
}

// ============================================================
// TEXT SCROLLING
// ============================================================
void updateTextScroll(unsigned long now)
{
  // initial hold (first 6 chars)
  if (firstDisplay)
  {
    if (now - lastScrollTime >= initialPause)
    {
      firstDisplay = false;
      lastScrollTime = now;
    }

    return;
  }

  if (inputString.length() > 6 && now - lastScrollTime >= scrollPeriod)
  {
    lastScrollTime = now;
    scrollPos = (scrollPos + 1) % inputString.length();
    encodeAndPack();
  }
}

void loop()
{
  // =================== Handle Webpage ========================
  server.handleClient();

  unsigned long now = millis();

  // =================== Background services ===================
  updateTimerState();
  updateAlarm();
  updateBuzzer();

  // =================== Colon blink ===========================
  if (now - lastColonToggle >= colonPeriod)
  {
    lastColonToggle = now;
    colonOn = !colonOn;

    if (modeUsesColon())
      encodeAndPack();
  }

  // =================== Update displayed content ==============
  if (settings.mode == MODE_TEXT)
  {
    updateTextScroll(now);
  }
  else
  {
    unsigned long refreshPeriod =
        (settings.mode == MODE_CLOCK) ? 1000UL : 200UL;

    if (now - lastDisplayRefresh >= refreshPeriod)
    {
      lastDisplayRefresh = now;
      refreshModeDisplay(false);
    }
  }

  // ============================================================
  // Handle lost connection
  // ============================================================
  bool connected = (WiFi.status() == WL_CONNECTED);

  // ---- WiFi reconnect logic ----
  if (!connected)
  {
    if (millis() - lastWiFiRetry >= wifiRetryInterval)
    {
      lastWiFiRetry = millis();

      Serial.println("WiFi lost. Reconnecting...");

      WiFi.disconnect();
      WiFi.begin(ssid, password);
    }
  }

  // ---- Detect WiFi restoration ----
  if (connected && !wasConnected)
  {
    Serial.println("WiFi restored.");
    synchronizeClock();
  }

  wasConnected = connected;

  // Yield briefly so the idle/WiFi tasks get CPU time while keeping
  // the web server and timers responsive.
  delay(1);
}
