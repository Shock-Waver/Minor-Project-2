
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const byte BTN_START = 2, BTN_REACT = 3, BTN_RESET = 4;
const byte LED_R = 9, LED_G = 10, LED_B = 11;

const unsigned long DEBOUNCE_MS  = 30;
const unsigned long MIN_HUMAN_MS = 100;   
const unsigned long TIMEOUT_MS   = 3000;

enum State { READY, WAITING, REACTION, RESULT };
State state = READY;

struct Button {
  byte pin;
  bool down;
  unsigned long changedAt;

  bool pressed() {
    bool now = digitalRead(pin) == LOW;
    if (now == down || millis() - changedAt < DEBOUNCE_MS) return false;
    down = now;
    changedAt = millis();
    return down;
  }
};

Button startBtn = {BTN_START, false, 0};
Button reactBtn = {BTN_REACT, false, 0};
Button resetBtn = {BTN_RESET, false, 0};

unsigned long waitStart, waitTime, goTime;
unsigned long best = 0, total = 0;   
int rounds = 0, valid = 0, score = 0;

void setColor(bool r, bool g, bool b) {
  digitalWrite(LED_R, r);
  digitalWrite(LED_G, g);
  digitalWrite(LED_B, b);
}

void show(const String &line1, const String &line2) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(line1);
  lcd.setCursor(0, 1); lcd.print(line2);
}

void goReady() {
  state = READY;
  setColor(0, 0, 1);                             
  show("Press START", best ? "Best: " + String(best) + " ms" : String("Best: ---"));
}

void startRound() {
  state = WAITING;
  rounds++;
  setColor(1, 0, 0);                             
  show("Round " + String(rounds), "Wait for GREEN");
  waitTime = random(2000, 6000);
  waitStart = millis();
}

void falseStart() {
  state = RESULT;
  setColor(1, 0, 1);                         
  show("FALSE START!", "START: next");
  Serial.println("Round " + String(rounds) + ": false start");
}

void finishRound(unsigned long rt) {
  state = RESULT;
  valid++;
  total += rt;
  int points = rt < 1000 ? 1000 - rt : 0;
  score += points;
  bool record = best == 0 || rt < best;
  if (record) best = rt;
  setColor(0, 1, 1);                           
  show("Time: " + String(rt) + " ms",
       (record ? "NEW BEST  +" : "Points    +") + String(points));
  Serial.println("Round " + String(rounds) + ": " + String(rt) + " ms, best " +
                 String(best) + " ms, avg " + String(total / valid) +
                 " ms, score " + String(score));
}

void setup() {
  Serial.begin(9600);
  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BTN_REACT, INPUT_PULLUP);
  pinMode(BTN_RESET, INPUT_PULLUP);
  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);
  lcd.init();
  lcd.backlight();
  show("REACTION TIMER", "GAME");
  delay(1500);
  goReady();
}

void loop() {
  bool start = startBtn.pressed();
  bool react = reactBtn.pressed();
  bool reset = resetBtn.pressed();

  if (reset) {
    best = total = 0;
    rounds = valid = score = 0;
    goReady();
    return;
  }

  switch (state) {
    case READY:
      if (start) {
        randomSeed(micros());                      
        startRound();
      }
      break;

    case WAITING:
      if (react || reactBtn.down) {
        falseStart();
      } else if (millis() - waitStart >= waitTime) {
        state = REACTION;
        show("PRESS NOW!", "");
        setColor(0, 1, 0);                         
        goTime = millis();
      }
      break;

    case REACTION: {
      unsigned long rt = millis() - goTime;
      if (react) {
        if (rt < MIN_HUMAN_MS) falseStart();
        else finishRound(rt);
      } else if (rt >= TIMEOUT_MS) {
        state = RESULT;
        setColor(1, 1, 0);                       
        show("TOO SLOW!", "START: next");
        Serial.println("Round " + String(rounds) + ": timeout");
      }
      break;
    }

    case RESULT:
      if (start) startRound();
      else if (react) goReady();                
      break;
  }
}
