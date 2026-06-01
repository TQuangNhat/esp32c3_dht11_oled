/*
 * ============================================================
 *  ESP32-C3 Mini + DHT11 + OLED 0.96" I2C (SSD1306)
 *  Giao dien dep: icon nhiet ke + giot nuoc, so lon, animation
 * ------------------------------------------------------------
 *  Board   : ESP32-C3-MINI-1 (USB Type-C)
 *  Sensor  : DHT11 (module 3 chan: VCC - DATA - GND)
 *  Display : OLED 0.96" 128x64 I2C, SSD1306, 1 mau
 *
 *  Thu vien (Library Manager):
 *    - "DHT sensor library" by Adafruit
 *    - "Adafruit Unified Sensor"
 *    - "Adafruit SSD1306"
 *    - "Adafruit GFX Library"
 *
 *  Board: "ESP32C3 Dev Module"
 *  Dau noi: OLED SDA=GPIO8, SCL=GPIO9 | DHT11 DATA=GPIO4 | 3.3V chung
 * ============================================================
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// ---------------- CAU HINH CHAN ----------------
#define I2C_SDA      8
#define I2C_SCL      9
#define DHT_PIN      4
#define DHT_TYPE     DHT11

// ---------------- DEN RGB (WS2812) tren bo ----------------
// ESP32-C3 SuperMini co 1 den RGB WS2812. Mac dinh sang khi cap nguon.
// Muon TAT: gui lenh "0,0,0" toi den. Chan RGB thuong la GPIO8 hoac GPIO10
// tuy phien ban bo. Neu RGB_PIN trung I2C_SDA(8) thi doi sang 10 va thu lai.
#define RGB_PIN      10     // doi thanh 8 neu bo cua ban dat RGB o GPIO8
#define RGB_OFF_ENABLE  1   // 1 = tat den RGB | 0 = giu nguyen

// ---------------- CAU HINH OLED ----------------
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define OLED_ADDR      0x3C    // module ghi 0x78 = 0x3C dang 7-bit

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHT_PIN, DHT_TYPE);

// ============================================================
//  ICON BITMAP (24x24 px) - ve bang drawBitmap, mau trang
// ============================================================

// Icon NHIET KE (thermometer) 24x24
const unsigned char icon_thermo[] PROGMEM = {
  0x00, 0x30, 0x00, 0x00, 0x78, 0x00, 0x00, 0xCC, 0x00, 0x00, 0x84, 0x00,
  0x00, 0xB4, 0x00, 0x00, 0x84, 0x00, 0x00, 0xB4, 0x00, 0x00, 0x84, 0x00,
  0x00, 0xB4, 0x00, 0x00, 0x84, 0x00, 0x00, 0xB4, 0x00, 0x00, 0x84, 0x00,
  0x00, 0xB4, 0x00, 0x01, 0xCE, 0x00, 0x03, 0xDF, 0x00, 0x07, 0xBF, 0x80,
  0x07, 0xFF, 0x80, 0x0F, 0xFF, 0xC0, 0x0F, 0xFF, 0xC0, 0x0F, 0xFF, 0xC0,
  0x07, 0xFF, 0x80, 0x07, 0xFF, 0x80, 0x03, 0xFF, 0x00, 0x00, 0xFC, 0x00
};

// Icon GIOT NUOC (humidity drop) 24x24
const unsigned char icon_drop[] PROGMEM = {
  0x00, 0x18, 0x00, 0x00, 0x18, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x3C, 0x00,
  0x00, 0x7E, 0x00, 0x00, 0x7E, 0x00, 0x00, 0xFF, 0x00, 0x00, 0xFF, 0x00,
  0x01, 0xFF, 0x80, 0x01, 0xFF, 0x80, 0x03, 0xFF, 0xC0, 0x03, 0xEF, 0xC0,
  0x07, 0xCF, 0xE0, 0x07, 0xC7, 0xE0, 0x07, 0xC7, 0xE0, 0x0F, 0xC7, 0xF0,
  0x0F, 0xC7, 0xF0, 0x0F, 0xCF, 0xF0, 0x07, 0xDF, 0xE0, 0x07, 0xFF, 0xE0,
  0x03, 0xFF, 0xC0, 0x01, 0xFF, 0x80, 0x00, 0xFE, 0x00, 0x00, 0x7C, 0x00
};

// ---------------- BIEN TOAN CUC ----------------
unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 2000;
float temperature = NAN;
float humidity    = NAN;
uint8_t spinner = 0;   // animation cho thanh trang thai

// ============================================================
//  Man hinh khoi dong (splash)
// ============================================================
void drawSplash() {
  display.clearDisplay();
  display.drawBitmap(20, 18, icon_thermo, 24, 24, SSD1306_WHITE);
  display.drawBitmap(84, 18, icon_drop, 24, 24, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(14, 52);
  display.print(F("Khoi dong he thong"));
  display.display();
}

// ============================================================
//  Ve mot khoi do (icon + label + gia tri lon)
//  x0: goc trai khoi | icon | label | giatri | donvi
// ============================================================
void drawBlock(int x0, const unsigned char *icon,
               const char *value, const char *unit) {
  // Icon ben trai
  display.drawBitmap(x0 + 2, 14, icon, 24, 24, SSD1306_WHITE);

  // Gia tri (chu co 2) ngay duoi icon, can giua khoi
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  int len = strlen(value);
  int tw  = len * 12;                 // moi ky tu size2 ~ 12px
  int tx  = x0 + (60 - tw) / 2;       // can giua trong khoi rong 60px
  if (tx < x0) tx = x0;
  display.setCursor(tx, 42);
  display.print(value);

  // Don vi (chu nho) ben canh
  display.setTextSize(1);
  display.setCursor(tx + tw + 1, 49);
  display.print(unit);
}

// ============================================================
//  Man hinh chinh
// ============================================================
void drawMain(float t, float h, bool valid) {
  display.clearDisplay();

  // ----- Thanh tieu de -----
  display.fillRect(0, 0, 128, 11, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK);   // chu den tren nen trang
  display.setCursor(20, 2);
  display.print(F("NHIET DO - DO AM"));

  // spinner nho goc phai (bao dang chay)
  display.setCursor(120, 2);
  const char sp[4] = {'|', '/', '-', '\\'};
  display.print(sp[spinner & 0x03]);

  display.setTextColor(SSD1306_WHITE);

  if (!valid) {
    display.drawBitmap(52, 22, icon_thermo, 24, 24, SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(10, 52);
    display.print(F("Loi doc cam bien DHT11"));
    display.display();
    return;
  }

  // ----- Hai khoi: nhiet do (trai) | do am (phai) -----
  char buf_t[8], buf_h[8];
  dtostrf(t, 0, 1, buf_t);   // 1 so le, vd "28.5"
  dtostrf(h, 0, 0, buf_h);   // khong so le, vd "65"

  drawBlock(0,  icon_thermo, buf_t, "C");
  drawBlock(66, icon_drop,   buf_h, "%");

  // Duong ke doc phan cach 2 khoi
  display.drawLine(63, 14, 63, 63, SSD1306_WHITE);

  display.display();
}

// ============================================================
//  Setup
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n[ESP32-C3] DHT11 + OLED (giao dien icon)"));

  // --- Tat den RGB tren bo (neu bat) ---
#if RGB_OFF_ENABLE
  // WS2812 tat = gui xung reset roi keo chan ve LOW.
  // Cach don gian nhat ma khong can thu vien: keo chan xuong LOW.
  // Neu van sang, cai thu vien "Adafruit NeoPixel" va dung doan ben duoi.
  pinMode(RGB_PIN, OUTPUT);
  digitalWrite(RGB_PIN, LOW);
#endif

  Wire.begin(I2C_SDA, I2C_SCL);
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("Khong tim thay OLED! Kiem tra dia chi/day I2C."));
    while (true) { delay(1000); }
  }

  drawSplash();
  delay(1800);
}

// ============================================================
//  Loop
// ============================================================
void loop() {
  unsigned long now = millis();

  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;
    spinner++;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      Serial.println(F("Loi doc DHT11."));
      drawMain(0, 0, false);
    } else {
      temperature = t;
      humidity = h;
      Serial.printf("Nhiet do: %.1f C | Do am: %.0f %%\n", t, h);
      drawMain(t, h, true);
    }
  }
}
