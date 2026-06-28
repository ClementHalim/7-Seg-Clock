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
// ============== CLOCK IMPLEMENTATION ================
#include <WiFi.h>
#include "time.h"


// ======================= PINS =======================
int clkPin = 18;
int sdiPin = 19;
int lePin = 21;
int oePin = 22;
int buzzerPin = 23;

// ======================= TIMER =======================
hw_timer_t *timer = NULL;

// ======================= DISPLAY DATA =======================
volatile uint16_t dataWords[3] = {
    0b1101100110000101,
    0b1111010101011111,
    0b1111010011010110};

volatile int currentByte = 0;
volatile int currentBit = 15;

volatile bool clkState = false;
volatile bool bit = 1;

// ======================= SCROLL SYSTEM =======================
String inputString = "CLAAAY";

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
// PACK 6 CHARS → 3x 16-bit WORDS
// ============================================================
void encodeAndPack()
{
  int len = inputString.length();

  for (int i = 0; i < 6; i++)
  {
    char c = inputString[(scrollPos + i) % len];
    displayChars[i] = encodeChar(c, i);
  }

  uint16_t w0 = (displayChars[0] | displayChars[1]);
  uint16_t w1 = (displayChars[2] | displayChars[3]);
  uint16_t w2 = (displayChars[4] | displayChars[5]);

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
// ---------------- SETUP ----------------
void setup()
{

  pinMode(clkPin, OUTPUT);
  pinMode(sdiPin, OUTPUT);
  pinMode(lePin, OUTPUT);
  pinMode(oePin, OUTPUT);

  digitalWrite(clkPin, LOW);
  digitalWrite(sdiPin, LOW);
  digitalWrite(lePin, LOW);

  const int pwmChannel = 0;
  const int pwmFreq = 240;
  const int pwmResolution = 8;

  ledcSetup(pwmChannel, pwmFreq, pwmResolution);
  ledcAttachPin(oePin, pwmChannel);
  ledcWrite(pwmChannel, 128);

  timer = timerBegin(0, 80, true);
  timerAttachInterrupt(timer, &onClock, true);
  timerAlarmWrite(timer, 500, true);
  timerAlarmEnable(timer);
  encodeAndPack();
  lastScrollTime = millis();
}

// ============================================================
// LOOP (SCROLL ENGINE)
// ============================================================
void loop()
{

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
}