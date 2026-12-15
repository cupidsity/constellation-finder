#include <Wire.h>

#define PIN_SDA 11
#define PIN_SCL 10
#define BNO_RST 12

void setup() {
  Serial.begin(115200);
  delay(1500);  
  pinMode(BNO_RST, OUTPUT);
  digitalWrite(BNO_RST, LOW);
  delay(10);
  digitalWrite(BNO_RST, HIGH);
  delay(300);
  Wire.begin(PIN_SDA, PIN_SCL);
  Serial.println("\nI2C scan on SDA=11, SCL=10 (BNO085 RST=12 held high)");
}

void loop() {
  int found = 0;
  bool sawBno = false;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      bool bno = (addr == 0x4A || addr == 0x4B);
      if (bno) sawBno = true;
      Serial.printf("  found 0x%02X%s\n", addr, bno ? "  <- BNO085" : "");
      found++;
    }
  }
  Serial.printf("%d device(s)%s\n\n", found, sawBno ? "" : "  [no BNO085]");
  delay(3000);
}
