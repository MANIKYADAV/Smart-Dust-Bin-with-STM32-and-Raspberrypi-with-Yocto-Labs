#include "mbed.h"

// ---------------- UART to Raspberry Pi ----------------
UnbufferedSerial uart(PA_2, PA_3, 115200);   // TX, RX

// ---------------- LCD PINS (HD44780 4-bit) ----------------
DigitalOut lcd_rs(PA_8);   // D7
DigitalOut lcd_en(PA_9);   // D8
DigitalOut lcd_d4(PC_7);   // D9
DigitalOut lcd_d5(PB_6);   // D10
DigitalOut lcd_d6(PA_7);   // D11
DigitalOut lcd_d7(PA_6);   // D12

// ---------------- Ultrasonic Sensor 1 (BIN) ----------------
DigitalOut trig1(PA_10);   // D2
DigitalIn  echo1(PB_3);    // D3

// ---------------- Ultrasonic Sensor 2 (LID CONTROL) ----------------
DigitalOut trig2(PB_5);    // D4
DigitalIn  echo2(PB_4);    // D5

// ---------------- Servo ----------------
PwmOut servo(PA_5);        // D6

// ---------------- Buzzer ----------------
DigitalOut buzzer(PB_10);  // Safe GPIO

Timer timer;

// ---------------- LCD FUNCTIONS ----------------
void lcd_pulse() {
    lcd_en = 1;
    wait_us(1);
    lcd_en = 0;
    wait_us(50);
}

void lcd_write4(int value) {
    lcd_d4 = (value >> 0) & 1;
    lcd_d5 = (value >> 1) & 1;
    lcd_d6 = (value >> 2) & 1;
    lcd_d7 = (value >> 3) & 1;
    lcd_pulse();
}

void lcd_cmd(int cmd) {
    lcd_rs = 0;
    lcd_write4(cmd >> 4);
    lcd_write4(cmd & 0x0F);
    wait_us(40);
}

void lcd_data(int data) {
    lcd_rs = 1;
    lcd_write4(data >> 4);
    lcd_write4(data & 0x0F);
    wait_us(40);
}

void lcd_init() {
    wait_us(50000);
    lcd_rs = 0;
    lcd_en = 0;

    lcd_write4(0x03);
    wait_us(4500);
    lcd_write4(0x03);
    wait_us(4500);
    lcd_write4(0x03);
    wait_us(150);
    lcd_write4(0x02);

    lcd_cmd(0x28);
    lcd_cmd(0x0C);
    lcd_cmd(0x06);
    lcd_cmd(0x01);
    wait_us(2000);
}

void lcd_set(int col, int row) {
    int offsets[] = {0x00, 0x40};
    lcd_cmd(0x80 | (col + offsets[row]));
}

void lcd_print(const char *s) {
    while (*s) lcd_data(*s++);
}

// ---------------- ULTRASONIC FUNCTION ----------------
float getDistance(DigitalOut &trig, DigitalIn &echo) {
    trig = 0;
    wait_us(2);
    trig = 1;
    wait_us(10);
    trig = 0;

    timer.reset();
    while (!echo.read());
    timer.start();
    while (echo.read());
    timer.stop();

    int duration = timer.read_us();
    if (duration <= 0) return -1;

    return (duration * 0.0343f) / 2.0f;
}

// ---------------- MAIN ----------------
int main() {
    lcd_init();
    lcd_set(0, 0);
    lcd_print("System Ready");
    wait_us(1500000);
    lcd_cmd(0x01);

    servo.period_ms(20);   // 50Hz

    while (true) {
        float d1 = getDistance(trig1, echo1);
        float d2 = getDistance(trig2, echo2);

        const char *binStatus;
        const char *lidStatus;

        // ---------------- BIN STATUS ----------------
        if (d1 > 0 && d1 < 10) {
            binStatus = "Filled";
            lcd_set(0, 0);
            lcd_print("Bin: Filled     ");

            buzzer = 1;
            wait_us(200000);
            buzzer = 0;
        } else {
            binStatus = "Empty";
            lcd_set(0, 0);
            lcd_print("Bin: Empty      ");
            buzzer = 0;
        }

        // ---------------- LID CONTROL ----------------
        if (d2 > 0 && d2 < 10) {
            servo.pulsewidth_us(1500);  // 90°
            lidStatus = "Lid Open";
            lcd_set(0, 1);
            lcd_print("Lid: Open       ");
        } else {
            servo.pulsewidth_us(500);   // 0°
            lidStatus = "Lid Closed";
            lcd_set(0, 1);
            lcd_print("Lid: Closed     ");
        }

        // ---------------- SEND TO RASPBERRY PI ----------------
        char msg[64];
        sprintf(msg, "%s,%s\n", binStatus, lidStatus);
        uart.write(msg, strlen(msg));

        wait_us(300000);
    }
}
