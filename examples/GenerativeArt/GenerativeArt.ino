// Generative Art for T-QT Pro
// Left button: Switch art mode
// Right button: Randomize/reset current pattern
// Long press left: Sleep mode

#include <TFT_eSPI.h>
#include <OneButton.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 128

#define PIN_BTN_L     0
#define PIN_BTN_R     47
#define PIN_LCD_BL    10

TFT_eSPI tft = TFT_eSPI();
OneButton btnLeft(PIN_BTN_L, true);
OneButton btnRight(PIN_BTN_R, true);

// Art modes
enum ArtMode {
  MODE_PLASMA,
  MODE_PARTICLES,
  MODE_MATRIX,
  MODE_SPIROGRAPH,
  MODE_WAVES,
  MODE_COUNT
};

ArtMode currentMode = MODE_PLASMA;
uint32_t frameCount = 0;
bool needsReset = true;

// Particle system
#define MAX_PARTICLES 40
struct Particle {
  float x, y;
  float vx, vy;
  uint16_t color;
  uint8_t life;
};
Particle particles[MAX_PARTICLES];

// Matrix rain
#define MATRIX_COLS 16
uint8_t matrixY[MATRIX_COLS];
uint8_t matrixSpeed[MATRIX_COLS];

// Spirograph parameters
float spiroAngle = 0;
float spiroR1, spiroR2, spiroD;
uint16_t spiroColor;

// Wave parameters
float waveOffset = 0;
uint8_t waveHue = 0;

// Color utilities
uint16_t hsvToRgb565(uint8_t h, uint8_t s, uint8_t v) {
  uint8_t r, g, b;
  uint8_t region = h / 43;
  uint8_t remainder = (h - (region * 43)) * 6;
  uint8_t p = (v * (255 - s)) >> 8;
  uint8_t q = (v * (255 - ((s * remainder) >> 8))) >> 8;
  uint8_t t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;

  switch (region) {
    case 0:  r = v; g = t; b = p; break;
    case 1:  r = q; g = v; b = p; break;
    case 2:  r = p; g = v; b = t; break;
    case 3:  r = p; g = q; b = v; break;
    case 4:  r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
  }
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// Fast plasma calculation
uint8_t plasma(int x, int y, uint32_t t) {
  int v = 128 + (sin16((x << 9) + t * 100) >> 9);
  v += 128 + (sin16((y << 9) + t * 120) >> 9);
  v += 128 + (sin16(((x + y) << 8) + t * 80) >> 9);
  v += 128 + (sin16((sqrt(x * x + y * y) * 400) + t * 150) >> 9);
  return v >> 2;
}

// Sin16 returns -32768 to 32767
int16_t sin16(uint16_t theta) {
  static const int16_t sinTable[65] = {
    0, 3212, 6393, 9512, 12539, 15446, 18204, 20787,
    23170, 25329, 27245, 28898, 30273, 31356, 32137, 32609,
    32767, 32609, 32137, 31356, 30273, 28898, 27245, 25329,
    23170, 20787, 18204, 15446, 12539, 9512, 6393, 3212,
    0, -3212, -6393, -9512, -12539, -15446, -18204, -20787,
    -23170, -25329, -27245, -28898, -30273, -31356, -32137, -32609,
    -32767, -32609, -32137, -31356, -30273, -28898, -27245, -25329,
    -23170, -20787, -18204, -15446, -12539, -9512, -6393, -3212, 0
  };
  uint8_t idx = (theta >> 10) & 0x3F;
  return sinTable[idx];
}

// Initialize particles
void initParticles() {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    particles[i].x = SCREEN_WIDTH / 2;
    particles[i].y = SCREEN_HEIGHT / 2;
    float angle = random(360) * PI / 180.0;
    float speed = random(10, 30) / 10.0;
    particles[i].vx = cos(angle) * speed;
    particles[i].vy = sin(angle) * speed;
    particles[i].color = hsvToRgb565(random(256), 255, 255);
    particles[i].life = random(50, 150);
  }
}

// Initialize matrix
void initMatrix() {
  for (int i = 0; i < MATRIX_COLS; i++) {
    matrixY[i] = random(SCREEN_HEIGHT);
    matrixSpeed[i] = random(2, 6);
  }
}

// Initialize spirograph
void initSpirograph() {
  spiroR1 = random(20, 50);
  spiroR2 = random(5, 20);
  spiroD = random(5, 15);
  spiroAngle = 0;
  spiroColor = hsvToRgb565(random(256), 255, 255);
  tft.fillScreen(TFT_BLACK);
}

// Draw plasma
void drawPlasma() {
  for (int y = 0; y < SCREEN_HEIGHT; y += 2) {
    for (int x = 0; x < SCREEN_WIDTH; x += 2) {
      uint8_t p = plasma(x, y, frameCount);
      uint16_t color = hsvToRgb565(p + (frameCount >> 1), 255, 200);
      tft.fillRect(x, y, 2, 2, color);
    }
  }
}

// Draw particles
void drawParticles() {
  tft.fillScreen(TFT_BLACK);

  for (int i = 0; i < MAX_PARTICLES; i++) {
    // Erase old position (already done with fillScreen)

    // Update position
    particles[i].x += particles[i].vx;
    particles[i].y += particles[i].vy;

    // Add gravity and slight attraction to center
    float cx = SCREEN_WIDTH / 2 - particles[i].x;
    float cy = SCREEN_HEIGHT / 2 - particles[i].y;
    float dist = sqrt(cx * cx + cy * cy);
    if (dist > 1) {
      particles[i].vx += cx / dist * 0.05;
      particles[i].vy += cy / dist * 0.05;
    }

    // Boundary bounce
    if (particles[i].x < 0 || particles[i].x >= SCREEN_WIDTH) {
      particles[i].vx *= -0.8;
      particles[i].x = constrain(particles[i].x, 0, SCREEN_WIDTH - 1);
    }
    if (particles[i].y < 0 || particles[i].y >= SCREEN_HEIGHT) {
      particles[i].vy *= -0.8;
      particles[i].y = constrain(particles[i].y, 0, SCREEN_HEIGHT - 1);
    }

    // Update life and color
    particles[i].life--;
    if (particles[i].life == 0) {
      particles[i].x = SCREEN_WIDTH / 2;
      particles[i].y = SCREEN_HEIGHT / 2;
      float angle = random(360) * PI / 180.0;
      float speed = random(15, 35) / 10.0;
      particles[i].vx = cos(angle) * speed;
      particles[i].vy = sin(angle) * speed;
      particles[i].color = hsvToRgb565(random(256), 255, 255);
      particles[i].life = random(50, 150);
    }

    // Draw particle with trail effect
    int size = 2 + (particles[i].life > 100 ? 2 : 0);
    tft.fillCircle((int)particles[i].x, (int)particles[i].y, size, particles[i].color);
  }
}

// Draw matrix rain
void drawMatrix() {
  // Fade effect
  for (int y = 0; y < SCREEN_HEIGHT; y += 4) {
    for (int x = 0; x < SCREEN_WIDTH; x += 4) {
      uint16_t c = tft.readPixel(x, y);
      // Dim the pixel
      uint8_t r = ((c >> 11) & 0x1F) >> 1;
      uint8_t g = ((c >> 5) & 0x3F) >> 1;
      uint8_t b = (c & 0x1F) >> 1;
      tft.fillRect(x, y, 4, 4, (r << 11) | (g << 5) | b);
    }
  }

  // Draw new rain drops
  int colWidth = SCREEN_WIDTH / MATRIX_COLS;
  for (int i = 0; i < MATRIX_COLS; i++) {
    int x = i * colWidth + colWidth / 2;

    // Draw bright head
    tft.fillRect(x - 2, matrixY[i], 4, 4, TFT_WHITE);

    // Draw trail
    for (int t = 1; t < 6; t++) {
      int ty = matrixY[i] - t * 5;
      if (ty >= 0) {
        uint8_t brightness = 255 - t * 40;
        uint16_t trailColor = tft.color565(0, brightness, 0);
        tft.fillRect(x - 1, ty, 2, 4, trailColor);
      }
    }

    // Update position
    matrixY[i] += matrixSpeed[i];
    if (matrixY[i] >= SCREEN_HEIGHT + 30) {
      matrixY[i] = -10;
      matrixSpeed[i] = random(2, 7);
    }
  }
}

// Draw spirograph
void drawSpirograph() {
  float cx = SCREEN_WIDTH / 2;
  float cy = SCREEN_HEIGHT / 2;

  for (int i = 0; i < 50; i++) {
    float t = spiroAngle + i * 0.01;
    float x = cx + (spiroR1 - spiroR2) * cos(t) + spiroD * cos((spiroR1 - spiroR2) / spiroR2 * t);
    float y = cy + (spiroR1 - spiroR2) * sin(t) - spiroD * sin((spiroR1 - spiroR2) / spiroR2 * t);

    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
      uint16_t color = hsvToRgb565((uint8_t)(t * 10) + frameCount, 255, 255);
      tft.drawPixel((int)x, (int)y, color);
    }
  }
  spiroAngle += 0.05;

  // Slowly fade to add trail effect
  if (frameCount % 100 == 0) {
    for (int y = 0; y < SCREEN_HEIGHT; y += 8) {
      for (int x = 0; x < SCREEN_WIDTH; x += 8) {
        uint16_t c = tft.readPixel(x, y);
        uint8_t r = ((c >> 11) & 0x1F);
        uint8_t g = ((c >> 5) & 0x3F);
        uint8_t b = (c & 0x1F);
        if (r > 0) r--;
        if (g > 0) g--;
        if (b > 0) b--;
        tft.fillRect(x, y, 8, 8, (r << 11) | (g << 5) | b);
      }
    }
  }
}

// Draw waves
void drawWaves() {
  for (int x = 0; x < SCREEN_WIDTH; x++) {
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
      float wave1 = sin((x * 0.1) + waveOffset) * 20;
      float wave2 = sin((y * 0.1) + waveOffset * 0.7) * 20;
      float wave3 = sin(((x + y) * 0.05) + waveOffset * 1.3) * 15;

      float combined = wave1 + wave2 + wave3;
      uint8_t hue = waveHue + (uint8_t)(combined + 128);
      uint16_t color = hsvToRgb565(hue, 255, 180 + (uint8_t)(combined * 0.5));

      tft.drawPixel(x, y, color);
    }
  }
  waveOffset += 0.15;
  waveHue += 1;
}

// Button callbacks
void onLeftClick() {
  currentMode = (ArtMode)((currentMode + 1) % MODE_COUNT);
  needsReset = true;

  // Show mode name briefly
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(10, 55);

  switch (currentMode) {
    case MODE_PLASMA:     tft.print("PLASMA"); break;
    case MODE_PARTICLES:  tft.print("PARTICLES"); break;
    case MODE_MATRIX:     tft.print("MATRIX"); break;
    case MODE_SPIROGRAPH: tft.print("SPIROGRAPH"); break;
    case MODE_WAVES:      tft.print("WAVES"); break;
    default: break;
  }
  delay(500);
}

void onRightClick() {
  needsReset = true;
}

void onLeftLongPress() {
  // Go to sleep
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setCursor(30, 55);
  tft.print("SLEEP...");
  delay(500);

  digitalWrite(PIN_LCD_BL, HIGH);
  gpio_hold_en((gpio_num_t)PIN_LCD_BL);

  esp_sleep_enable_ext1_wakeup(1ULL << PIN_BTN_L, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  Serial.println("Generative Art - T-QT Pro");

  gpio_hold_dis((gpio_num_t)PIN_LCD_BL);

  tft.begin();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  // Splash screen
  tft.setTextColor(TFT_CYAN);
  tft.setTextSize(1);
  tft.setCursor(15, 40);
  tft.println("GENERATIVE");
  tft.setCursor(40, 55);
  tft.println("ART");
  tft.setTextColor(TFT_DARKGREY);
  tft.setCursor(5, 80);
  tft.println("L:Mode R:Random");
  tft.setCursor(5, 95);
  tft.println("Hold L: Sleep");
  delay(2000);

  // Setup buttons
  btnLeft.attachClick(onLeftClick);
  btnLeft.attachLongPressStart(onLeftLongPress);
  btnRight.attachClick(onRightClick);

  randomSeed(analogRead(4));
  needsReset = true;
}

void loop() {
  btnLeft.tick();
  btnRight.tick();

  if (needsReset) {
    needsReset = false;
    frameCount = 0;
    tft.fillScreen(TFT_BLACK);

    switch (currentMode) {
      case MODE_PARTICLES:
        initParticles();
        break;
      case MODE_MATRIX:
        initMatrix();
        break;
      case MODE_SPIROGRAPH:
        initSpirograph();
        break;
      default:
        break;
    }
  }

  switch (currentMode) {
    case MODE_PLASMA:
      drawPlasma();
      break;
    case MODE_PARTICLES:
      drawParticles();
      break;
    case MODE_MATRIX:
      drawMatrix();
      break;
    case MODE_SPIROGRAPH:
      drawSpirograph();
      break;
    case MODE_WAVES:
      drawWaves();
      break;
  }

  frameCount++;
  delay(10);
}
