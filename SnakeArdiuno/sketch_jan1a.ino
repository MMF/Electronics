// لعبة الثعبان: Arduino UNO + MAX7219 8x8 + Joystick
// لا يحتاج أي مكتبة إضافية

// ---------- التوصيل ----------
const byte PIN_DIN = 12;
const byte PIN_CS  = 10;
const byte PIN_CLK = 11;
const byte PIN_VRX = A0;
const byte PIN_VRY = A1;
const byte PIN_SW  = 2;
// يغذي العصا بـ 5V عند التوصيل بدون لوحة تجارب
// للعصا فقط، لا توصل عليه المصفوفة
const byte PIN_JOY_POWER = 3;

// ---------- إعدادات تقدر تغيرها ----------
// الإضاءة من 0 إلى 15
const byte BRIGHTNESS = 2;
// زمن الخطوة بالملي ثانية: الأصغر أسرع
const int START_DELAY = 400;
const int MIN_DELAY   = 150;
const int SPEED_UP    = 10;

// ---------- حالة اللعبة ----------
struct Cell {
  int8_t x;
  int8_t y;
};

const byte MAX_LEN = 64;
// snake[0] هو الرأس
Cell snake[MAX_LEN];
byte snakeLen;
Cell food;
int8_t dirX, dirY;
int8_t nextX, nextY;
int stepDelay;
unsigned long lastStep;
bool gameOver;
byte screen[8];

// ---------- معايرة العصا (تلقائية) ----------
const int PUSH_LEVEL = 200;
int centerX, centerY;
// هل محور اللعبة الأفقي موصل على VRy؟
bool swapAxes;
int8_t signX, signY;

// ---------- المصفوفة ----------
void sendCommand(byte reg, byte value) {
  digitalWrite(PIN_CS, LOW);
  shiftOut(PIN_DIN, PIN_CLK, MSBFIRST, reg);
  shiftOut(PIN_DIN, PIN_CLK, MSBFIRST, value);
  digitalWrite(PIN_CS, HIGH);
}

void showScreen() {
  for (byte y = 0; y < 8; y++) sendCommand(y + 1, screen[y]);
}

void fillScreen(byte value) {
  for (byte y = 0; y < 8; y++) screen[y] = value;
  showScreen();
}

void setDot(int8_t x, int8_t y) {
  screen[y] |= (0x80 >> x);
}

void setupMatrix() {
  pinMode(PIN_DIN, OUTPUT);
  pinMode(PIN_CS, OUTPUT);
  pinMode(PIN_CLK, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  sendCommand(0x0F, 0);           // إيقاف وضع الاختبار
  sendCommand(0x09, 0);           // بدون فك ترميز
  sendCommand(0x0B, 7);           // تشغيل 8 صفوف
  sendCommand(0x0A, BRIGHTNESS);
  fillScreen(0);
  sendCommand(0x0C, 1);           // تشغيل الشاشة
}

// ---------- منطق اللعبة ----------
// هل الخلية ضمن أول count جزء من الثعبان؟
bool onSnake(int8_t x, int8_t y, byte count) {
  for (byte i = 0; i < count; i++) {
    if (snake[i].x == x && snake[i].y == y) return true;
  }
  return false;
}

void placeFood() {
  do {
    food.x = random(8);
    food.y = random(8);
  } while (onSnake(food.x, food.y, snakeLen));
}

void startGame() {
  snakeLen = 3;
  for (byte i = 0; i < snakeLen; i++) {
    snake[i].x = 3 - i;
    snake[i].y = 4;
  }
  dirX = nextX = 1;
  dirY = nextY = 0;
  stepDelay = START_DELAY;
  gameOver = false;
  placeFood();
  lastStep = millis();
}

// السهم لأعلى، وإذا كان right = true يرسم لليمين
void drawArrow(bool right) {
  const byte up[8] = {0x18, 0x3C, 0x7E, 0xDB, 0x18, 0x18, 0x18, 0x18};
  for (byte y = 0; y < 8; y++) screen[y] = 0;
  for (byte y = 0; y < 8; y++) {
    for (byte x = 0; x < 8; x++) {
      if (up[y] & (0x80 >> x)) {
        if (right) setDot(7 - y, x);
        else       setDot(x, y);
      }
    }
  }
  showScreen();
}

// ينتظر دفع العصا باتجاه السهم ثم رجوعها للمنتصف
void waitPush(bool right, bool &onVry, int8_t &sign) {
  drawArrow(right);
  byte steady = 0;
  byte ticks = 0;
  int dx = 0, dy = 0;
  while (steady < 8) {
    dx = analogRead(PIN_VRX) - centerX;
    dy = analogRead(PIN_VRY) - centerY;
    if (abs(dx) > PUSH_LEVEL || abs(dy) > PUSH_LEVEL) steady++;
    else steady = 0;
    // القراءات تظهر في Serial Monitor للفحص
    if (++ticks >= 15) {
      ticks = 0;
      Serial.print("VRx=");
      Serial.print(dx + centerX);
      Serial.print(" VRy=");
      Serial.println(dy + centerY);
    }
    delay(20);
  }
  onVry = abs(dy) > abs(dx);
  sign = ((onVry ? dy : dx) > 0) ? 1 : -1;

  fillScreen(0);
  do {
    delay(20);
    dx = analogRead(PIN_VRX) - centerX;
    dy = analogRead(PIN_VRY) - centerY;
  } while (abs(dx) > 100 || abs(dy) > 100);
  delay(200);
}

void calibrateJoystick() {
  // لا تلمس العصا هنا: نقيس قراءة المنتصف
  long sumX = 0, sumY = 0;
  for (byte i = 0; i < 16; i++) {
    sumX += analogRead(PIN_VRX);
    sumY += analogRead(PIN_VRY);
    delay(5);
  }
  centerX = sumX / 16;
  centerY = sumY / 16;

  bool upOnVry, rightOnVry;
  int8_t upSign, rightSign;
  // نعيد إذا دُفعت العصا على نفس المحور مرتين
  do {
    waitPush(false, upOnVry, upSign);
    waitPush(true, rightOnVry, rightSign);
  } while (upOnVry == rightOnVry);

  swapAxes = rightOnVry;
  signX = rightSign;
  // فوق تعني y أصغر
  signY = -upSign;
}

void readJoystick() {
  int rawX = analogRead(PIN_VRX) - centerX;
  int rawY = analogRead(PIN_VRY) - centerY;
  int x = (swapAxes ? rawY : rawX) * signX;
  int y = (swapAxes ? rawX : rawY) * signY;

  // تجاهل الحركة البسيطة حول المنتصف
  if (abs(x) < PUSH_LEVEL && abs(y) < PUSH_LEVEL) return;

  int8_t newX = 0, newY = 0;
  if (abs(x) > abs(y)) newX = (x > 0) ? 1 : -1;
  else                 newY = (y > 0) ? 1 : -1;

  // ممنوع الرجوع للخلف مباشرة
  if (newX == -dirX && newY == -dirY) return;
  nextX = newX;
  nextY = newY;
}

void endGame() {
  gameOver = true;
  Serial.print("Score: ");
  Serial.println(snakeLen - 3);
  for (byte i = 0; i < 3; i++) {
    fillScreen(0xFF);
    delay(200);
    fillScreen(0);
    delay(200);
  }
  // وجه حزين
  const byte face[8] = {0x3C, 0x42, 0xA5, 0x81, 0x99, 0xA5, 0x42, 0x3C};
  for (byte y = 0; y < 8; y++) screen[y] = face[y];
  showScreen();
}

void moveSnake() {
  dirX = nextX;
  dirY = nextY;
  int8_t x = snake[0].x + dirX;
  int8_t y = snake[0].y + dirY;

  bool hitWall = (x < 0 || x > 7 || y < 0 || y > 7);
  bool ate = (x == food.x && y == food.y);
  // الذيل سيتحرك من مكانه إلا إذا أكل الثعبان
  byte bodyToCheck = ate ? snakeLen : snakeLen - 1;
  if (hitWall || onSnake(x, y, bodyToCheck)) {
    endGame();
    return;
  }

  if (ate) snakeLen++;
  for (byte i = snakeLen - 1; i > 0; i--) snake[i] = snake[i - 1];
  snake[0].x = x;
  snake[0].y = y;

  if (ate) {
    if (snakeLen == MAX_LEN) {
      endGame();
      return;
    }
    placeFood();
    stepDelay = max(MIN_DELAY, stepDelay - SPEED_UP);
  }
}

void drawGame() {
  for (byte y = 0; y < 8; y++) screen[y] = 0;
  for (byte i = 0; i < snakeLen; i++) setDot(snake[i].x, snake[i].y);
  // الطعام يومض لتمييزه عن الثعبان
  if ((millis() / 120) % 2 == 0) setDot(food.x, food.y);
  showScreen();
}

// ---------- البرنامج الرئيسي ----------
void setup() {
  Serial.begin(9600);
  pinMode(PIN_JOY_POWER, OUTPUT);
  digitalWrite(PIN_JOY_POWER, HIGH);
  pinMode(PIN_SW, INPUT_PULLUP);
  // A5 غير موصل، نستخدم ضوضاءه للعشوائية
  randomSeed(analogRead(A5));
  setupMatrix();

  // اختبار: كل اللمبات تضيء ثانية واحدة
  fillScreen(0xFF);
  delay(1000);
  calibrateJoystick();
  startGame();
}

void loop() {
  if (gameOver) {
    if (digitalRead(PIN_SW) == LOW) {
      delay(200);
      startGame();
    }
    return;
  }

  readJoystick();
  if (millis() - lastStep >= (unsigned long)stepDelay) {
    lastStep = millis();
    moveSnake();
  }
  if (!gameOver) drawGame();
  delay(10);
}