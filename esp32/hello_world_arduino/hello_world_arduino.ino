/* Hello world Arduino para XIAO ESP32-S3 (Seeed Studio).
 * Build: arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 \
 *          --build-path build-arduino-hello --output-dir build-arduino-hello \
 *          esp32/hello_world_arduino
 * Saida: build-arduino-hello/hello_world_arduino.ino.merged.bin (ESP-EMU). */
void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("XIAO ESP32-S3");
    Serial.println("ARDUINO SETUP OK");
}

void loop() {
    Serial.println("ARDUINO LOOP OK");
    delay(1000);
}
