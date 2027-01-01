
// Reads the joystick and sends "x,y,button" to the Mac 100 times a second.
// Wiring: GND->GND, +5V->5V, VRx->A0, VRy->A1, SW->2
 
const int PIN_X = A0;
const int PIN_Y = A1;
const int PIN_BUTTON = 2;
 
void setup() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);  // reads LOW when the stick is pressed
  Serial.begin(115200);
}
 
void loop() {
  Serial.print(analogRead(PIN_X));
  Serial.print(",");
  Serial.print(analogRead(PIN_Y));
  Serial.print(",");
  Serial.println(digitalRead(PIN_BUTTON) == LOW ? 1 : 0);
  delay(10);
}
 