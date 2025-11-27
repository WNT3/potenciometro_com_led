#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// === Pinos ===
#define POT_PIN A0
#define BUTTON_MODE 2
#define BUTTON_SELECT 3
#define LED_RED 9
#define LED_YELLOW 10

// === Controle ===
int mode = 1;
int selectedLED = 1; // 1 = vermelho, 2 = amarelo, 3 = ambos
unsigned long lastDebounceTime1 = 0;
unsigned long lastDebounceTime2 = 0;
const unsigned long debounceDelay = 200;
bool lastButtonState1 = HIGH;
bool lastButtonState2 = HIGH;

int graphData[SCREEN_WIDTH];
float voltage = 0.0;

void setup() {
  pinMode(BUTTON_MODE, INPUT_PULLUP);
  pinMode(BUTTON_SELECT, INPUT_PULLUP);
  pinMode(POT_PIN, INPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;);
  }

  display.clearDisplay();
  display.display();

  for (int i = 0; i < SCREEN_WIDTH; i++) {
    graphData[i] = SCREEN_HEIGHT / 2;
  }
}

void loop() {
  // === Botão 1 (muda modo) ===
  bool buttonState1 = digitalRead(BUTTON_MODE);
  if (buttonState1 == LOW && lastButtonState1 == HIGH && (millis() - lastDebounceTime1) > debounceDelay) {
    mode++;
    if (mode > 3) mode = 1;
    lastDebounceTime1 = millis();
  }
  lastButtonState1 = buttonState1;

  // === Botão 2 (muda LED selecionado) ===
  bool buttonState2 = digitalRead(BUTTON_SELECT);
  if (buttonState2 == LOW && lastButtonState2 == HIGH && (millis() - lastDebounceTime2) > debounceDelay) {
    selectedLED++;
    if (selectedLED > 3) selectedLED = 1;
    lastDebounceTime2 = millis();
  }
  lastButtonState2 = buttonState2;

  // === Leitura do potenciômetro ===
  int potValue = analogRead(POT_PIN);
  voltage = potValue * (5.0 / 1023.0);

  // === Controle de LEDs ===
  int ledValue = map(potValue, 0, 1023, 0, 255);

  if (selectedLED == 1) {          // 🔴 Vermelho
    analogWrite(LED_RED, ledValue);
    analogWrite(LED_YELLOW, 0);
  } else if (selectedLED == 2) {   // 🟡 Amarelo
    analogWrite(LED_RED, 0);
    analogWrite(LED_YELLOW, ledValue);
  } else {                         // 🔴+🟡 Ambos
    analogWrite(LED_RED, ledValue);
    analogWrite(LED_YELLOW, ledValue);
  }

  // === Atualiza o display ===
  display.clearDisplay();

  // === Cabeçalho com LED ativo ===
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("LED: ");
  if (selectedLED == 1) display.print("Vermelho");
  else if (selectedLED == 2) display.print("Amarelo");
  else display.print("Ambos");

  // ======== MODO 1: Valor numérico ========
  if (mode == 1) {
    display.setTextSize(2);
    display.setCursor(5, 15);
    display.print("Val:");
    display.println(potValue);
  }

  // ======== MODO 2: Barra ========
  else if (mode == 2) {
    display.setTextSize(1);
    display.setCursor(0, 15);
    display.print("Nivel de brilho:");
    int barLength = map(potValue, 0, 1023, 0, 120);
    display.drawRect(4, 30, 120, 15, SSD1306_WHITE);
    display.fillRect(4, 30, barLength, 15, SSD1306_WHITE);
  }

  // ======== MODO 3: Gráfico ========
  else if (mode == 3) {
    int newY = map(potValue, 0, 1023, 63, 0);

    // Desloca o gráfico
    for (int i = 0; i < SCREEN_WIDTH - 1; i++) {
      graphData[i] = graphData[i + 1];
    }
    graphData[SCREEN_WIDTH - 1] = newY;

    // Linhas horizontais (escala)
    for (int v = 0; v <= 5; v++) {
      int y = map(v, 0, 5, 63, 0);
      display.drawFastHLine(20, y, SCREEN_WIDTH - 20, SSD1306_WHITE);
      display.setCursor(0, y - 3);
      display.print(v);
    }

    // Linhas verticais
    for (int x = 20; x <= SCREEN_WIDTH; x += 32) {
      display.drawFastVLine(x, 0, SCREEN_HEIGHT, SSD1306_WHITE);
    }

    // Gráfico
    for (int x = 21; x < SCREEN_WIDTH - 1; x++) {
      display.drawLine(x, graphData[x - 20], x + 1, graphData[x - 19], SSD1306_WHITE);
    }
  }

  display.display();
  delay(50);
}
