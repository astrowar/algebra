/* Hello world basico p/ XIAO ESP32-S3: Serial0 (UART0, console do emulador).
 * Build: arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 \
 *          --build-path build-arduino-hello/work --output-dir build-arduino-hello \
 *          esp32/hello_world_arduino
 * Saida: build-arduino-hello/hello_world_arduino.ino.merged.bin (ESP-EMU). */
void setup() {
    Serial0.begin(115200);
    delay(1000);

    Serial0.println("XIAO ESP32-S3");
    Serial0.println("ARDUINO SETUP OK");
}

void loop() {
    Serial0.println("ARDUINO LOOP OK");
    delay(1000);
}
