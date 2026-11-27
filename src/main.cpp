#include <NanitLib.h>

void setup() {
  pinMode(P3_2, OUTPUT);
}

void loop() {
  digitalWrite(P3_2, HIGH);
  delay(1000);
  digitalWrite(P3_2, LOW);
  delay(1000);
}
