#define FAN1_PWM_PIN  33
#define FAN1_TACH_PIN 20

#define FAN2_PWM_PIN  18
#define FAN2_TACH_PIN 19

int current_speed = 75;
volatile uint32_t tach1_pulses = 0;
volatile uint32_t tach2_pulses = 0;
void IRAM_ATTR tach1_isr() { tach1_pulses++; }
void IRAM_ATTR tach2_isr() { tach2_pulses++; }

struct FanRPMs {
    uint32_t fan1;
    uint32_t fan2;
};

FanRPMs get_fan_rpms();

void setup() {
    Serial.begin(115200);
    ledcAttach(FAN1_PWM_PIN, 25000, 8);  // pin, 25kHz, 8-bit
    ledcAttach(FAN2_PWM_PIN, 25000, 8);  // pin, 25kHz, 8-bit

    pinMode(FAN1_TACH_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(FAN1_TACH_PIN), tach1_isr, FALLING);

    pinMode(FAN2_TACH_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(FAN2_TACH_PIN), tach2_isr, FALLING);
    fans_set_speed(current_speed);

}

void fans_set_speed(int speed) {
    // fan needs 20%-ish to start reliably, rounding up to 25
    int actual = (speed == 0) ? 0 : constrain(speed, 25, 100);
    ledcWrite(FAN1_PWM_PIN, map(actual, 0, 100, 0, 255));
    ledcWrite(FAN2_PWM_PIN, map(actual, 0, 100, 0, 255));
}


FanRPMs get_fan_rpms() {
    FanRPMs results;

    portDISABLE_INTERRUPTS();
    uint32_t p1 = tach1_pulses;
    tach1_pulses = 0;
    uint32_t p2 = tach2_pulses;
    tach2_pulses = 0;
    portENABLE_INTERRUPTS();
    results.fan1 = (p1 * 60) / 2;
    results.fan2 = (p2 * 60) / 2;

    return results;
}



void loop() {
    if (Serial.available()) {
        int speed_new_setpoint = Serial.parseInt();
	      while(Serial.available()) { Serial.read(); }
        fans_set_speed(speed_new_setpoint);
        current_speed = speed_new_setpoint;
    }
    FanRPMs current_rpms = get_fan_rpms();
    Serial.printf("Set Speed: %d, Fan1 RPM: %lu, Fan2 RPM: %lu\n", current_speed, current_rpms.fan1, current_rpms.fan2);
    delay(1000);
