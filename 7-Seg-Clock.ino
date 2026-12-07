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
<meta charset="UTF-8">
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

input[type=text]
{
    width: 100%;
    padding: 10px;

    margin-top: 8px;
    margin-bottom: 8px;

    box-sizing: border-box;
}

input[type=range]
{
    width: 100%;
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
<b>Format:</b> %FORMAT%<br>
<b>Brightness:</b> %BRIGHTNESS%<br>
<b>IP:</b> %IP%

</div>

</div>

<div class="card">

<h2>Display Controls</h2>

<a href="/mode">
<button>
Toggle Clock / Text Mode
</button>
</a>

<a href="/timeformat">
<button>
Toggle 12 / 24 Hour
</button>
</a>

</div>

<div class="card">

<h2>Brightness</h2>

<form action="/brightness">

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

<h2>Text Message</h2>

<form action="/setText">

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
const unsigned long colonPeriod = 500; // 500 ms on, 500 ms off\

bool colonOn = true;

// =====================SETTINGS======================
enum DisplayMode
{
  MODE_TEXT = 0,
  MODE_CLOCK = 1,
  MODE_COUNTDOWN = 2
};

struct Settings
{
  int mode = MODE_CLOCK;

  bool twelveHour = true;

  uint8_t brightness = 128;

  String text = "HELLO WORLD";
};

Settings settings;

// ======================= COUNTDOWN =======================

struct Countdown
{
  bool running = false;
  bool paused = false;

  unsigned long duration = 0;
  unsigned long endTime = 0;
  unsigned long remaining = 0;
};

Countdown countdown;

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
int buzzerPin = 23;

// ======================= Brightness =======================
const int pwmChannel = 0;
const int pwmFreq = 240;
const int pwmResolution = 8;

// ======================= TIMER =======================
hw_timer_t *timer = NULL;

// ======================= DISPLAY DATA =======================
String inputString = "000000";

volatile uint16_t dataWords[3] = {
    0b1101100110000101,
    0b1111010101011111,
    0b1111010011010110};

volatile uint16_t w0;
volatile uint16_t w1;
volatile uint16_t w2;

volatile int currentByte = 0;
volatile int currentBit = 15;

volatile bool clkState = false;
volatile bool bit = 1;

// ======================= SCROLL SYSTEM =======================

int scrollPos = 0;
unsigned long lastScrollTime = 0;

const unsigned long initialPause = 2000;
const unsigned long scrollPeriod = 1000;

bool firstDisplay = true;

uint16_t displayChars[6];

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
// Initially set the display string
// ============================================================
void setupDisplay()
{
  if (settings.mode == MODE_TEXT)
  {
    inputString = settings.text;
    return;
  }

  struct tm timeinfo;

  if (!getLocalTime(&timeinfo) && settings.mode == MODE_CLOCK)
  {
    Serial.println("getLocalTime failed");
    inputString = "000000";
    return;
  }

  else
  {
    char buf[7];
    if (settings.twelveHour)
    {
      int hour = timeinfo.tm_hour % 12;
      if (hour == 0)
        hour = 12;
      sprintf(buf, "%02d%02d%02d",
              hour,
              timeinfo.tm_min,
              timeinfo.tm_sec);
    }
    else
    {
      sprintf(buf, "%02d%02d%02d",
              timeinfo.tm_hour,
              timeinfo.tm_min,
              timeinfo.tm_sec);
    }

    inputString = buf;

    Serial.println(inputString);
  }
}

// ============================================================
// Countdown Mode
// ============================================================
void startCountdown(unsigned long duration)
{
  countdown.duration = duration;
  countdown.remaining = duration;
  countdown.endTime = millis() + duration;

  countdown.running = true;
  countdown.paused = false;

  Serial.println("Countdown started.");
}

unsigned long getCountdownRemaining()
{
  if (countdown.paused)
    return countdown.remaining;

  if (!countdown.running)
    return countdown.remaining;

  unsigned long now = millis();

  if (now >= countdown.endTime)
  {
    countdown.remaining = 0;
    countdown.running = false;
    countdown.paused = false;

    Serial.println("Countdown finished.");

    return 0;
  }

  countdown.remaining = countdown.endTime - now;

  return countdown.remaining;
}

String getCountdownString()
{
  unsigned long remaining = getCountdownRemaining();

  unsigned long totalSeconds = remaining / 1000;

  int hours = totalSeconds / 3600;
  int minutes = (totalSeconds % 3600) / 60;
  int seconds = totalSeconds % 60;

  char buf[9];

  sprintf(buf, "%02d%02d%02d",
          hours,
          minutes,
          seconds);

  return String(buf);
}

void pauseCountdown()
{
  if (!countdown.running)
    return;

  unsigned long now = millis();

  if (now >= countdown.endTime)
  {
    countdown.remaining = 0;
    countdown.running = false;
    countdown.paused = false;

    Serial.println("Countdown finished.");
    return;
  }

  countdown.remaining = countdown.endTime - now;

  countdown.running = false;
  countdown.paused = true;

  Serial.println("Countdown paused.");
}

void resumeCountdown()
{
  if (!countdown.paused)
    return;

  countdown.endTime = millis() + countdown.remaining;

  countdown.running = true;
  countdown.paused = false;

  Serial.println("Countdown resumed.");
}

void resetCountdown()
{
  countdown.running = false;
  countdown.paused = false;

  countdown.remaining = countdown.duration;

  Serial.println("Countdown reset.");
}

// ============================================================
// PACK 6 CHARS → 3x 16-bit WORDS
// ============================================================
void encodeAndPack()
{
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
  // Only blink the colon in clock or countdown mode
  if ((settings.mode == MODE_CLOCK || settings.mode == MODE_COUNTDOWN) && !colonOn)
  {
    w0 ^= colonMask;
    w1 ^= colonMask;
    w2 ^= colonMask;
  }

  dataWords[0] = w0;
  dataWords[1] = w1;
  dataWords[2] = w2;
}

// ---------------- ISR: FULL SHIFT ENGINE ----------------
void IRAM_ATTR onClock()
{

  clkState = !clkState;
  if (clkState == LOW)
  {
    digitalWrite(clkPin, LOW);
    // ---- DATA STABLE PHASE (CLOCK LOW) ----
    if (currentByte < 3)
    {
      // compute NEXT bit early (stable window)
      uint8_t bit = (dataWords[currentByte] >> currentBit) & 0x01;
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

void handleRoot()
{
  String html = webpage;

  html.replace("%MODE%", settings.mode == MODE_CLOCK ? "CLOCK" : "TEXT");

  html.replace("%FORMAT%", settings.twelveHour ? "12 Hour" : "24 Hour");

  html.replace("%BRIGHTNESS%", String((settings.brightness * 100) / 255) + "%");

  html.replace("%TEXT%", settings.text);

  html.replace("%IP%", WiFi.localIP().toString());

  html.replace("%BRIGHTNESS_VALUE%", String(settings.brightness));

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
    encodeAndPack();

    Serial.print("New text: ");
    Serial.println(settings.text);
  }

  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

void handleMode()
{
  if (settings.mode == MODE_CLOCK)
  {
    settings.mode = MODE_TEXT;
    inputString = settings.text;
    encodeAndPack();
  }
  else
  {
    settings.mode = MODE_CLOCK;
  }

  Serial.print("Mode: ");
  Serial.println(settings.mode);

  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

void handleTimeFormat()
{
  settings.twelveHour = !settings.twelveHour;

  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

void handleBrightness()
{
  if (server.hasArg("value"))
  {
    settings.brightness =
        constrain(server.arg("value").toInt(), 0, 255);

    ledcWrite(pwmChannel, 255 - settings.brightness);
  }

  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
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

  ledcSetup(pwmChannel, pwmFreq, pwmResolution);
  ledcAttachPin(oePin, pwmChannel);
  ledcWrite(pwmChannel, settings.brightness);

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

  startCountdown(10UL * 1000UL);
  settings.mode = MODE_COUNTDOWN;
}

void loop()
{
  // =================== Handle Webpage ========================
  server.handleClient();

  // ============================================================
  // LOOP (SCROLL ENGINE)
  // ============================================================
  unsigned long now = millis();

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

  // scroll
  if (now - lastScrollTime >= scrollPeriod && inputString.length() > 6)
  {
    lastScrollTime = now;
    scrollPos = (scrollPos + 1) % inputString.length();
    encodeAndPack();
  }

  // ============================================================
  // Colon blink
  // ============================================================
  if ((settings.mode == MODE_CLOCK || settings.mode == MODE_COUNTDOWN) && millis() - lastColonToggle >= colonPeriod)
  {
    lastColonToggle = millis();
    colonOn = !colonOn;

    encodeAndPack();
  }

  // ============================================================
  // Update the clock time
  // ============================================================
  struct tm timeinfo;
  if (settings.mode == MODE_CLOCK)
  {
    if (getLocalTime(&timeinfo))
    {
      char buf[7];

      if (settings.twelveHour)
      {
        int hour = timeinfo.tm_hour % 12;
        if (hour == 0)
          hour = 12;
        sprintf(buf, "%02d%02d%02d",
                hour,
                timeinfo.tm_min,
                timeinfo.tm_sec);
      }
      else
      {
        sprintf(buf, "%02d%02d%02d",
                timeinfo.tm_hour,
                timeinfo.tm_min,
                timeinfo.tm_sec);
      }

      inputString = String(buf);

      encodeAndPack();

      Serial.printf("Time: %02d:%02d:%02d\n",
                    timeinfo.tm_hour,
                    timeinfo.tm_min,
                    timeinfo.tm_sec);
    }
    delay(1000);
  }

  if (settings.mode == MODE_COUNTDOWN)
  {
    inputString = getCountdownString();
    encodeAndPack();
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
}