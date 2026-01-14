#include <Arduino.h>

constexpr SerialUSB  &usb_serial = Serial;
constexpr SerialUART &bt1_serial = Serial1;
constexpr SerialUART &bt2_serial = Serial2;

constexpr int pin_switch_mux  = 16;
constexpr int pin_switch_baud = 24;

constexpr int baud_state_1 = 9600;
constexpr int baud_state_2 = 38400;

constexpr int debounce_millis = 100;
constexpr int message_timeout = 50;

bool btn_state_mux  = false;
bool btn_state_baud = false;

bool baud_state = false;

int last_input = millis();

void switch_baud_rate(int baud) {
    bt1_serial.flush();
    bt2_serial.flush();
    delay(50);
    bt1_serial.end();
    bt2_serial.end();
    delay(50);
    bt1_serial.begin(baud);
    bt2_serial.begin(baud);
}

void update_input_states() {
    int current_time = millis();

    if (current_time >= last_input+debounce_millis) {
        bool current_state_mux  = digitalRead(pin_switch_mux);
        bool current_state_baud = digitalRead(pin_switch_baud);

        if (current_state_baud != btn_state_baud) {
            if (current_state_baud == false) {
                baud_state = !baud_state;
                int new_baud_rate = baud_state ? baud_state_2 : baud_state_1;
                switch_baud_rate(new_baud_rate);

                usb_serial.println((String)("Switched baud rate to: ") + new_baud_rate);
            }

            last_input     = current_time;
            btn_state_baud = current_state_baud;
        }

        if (current_state_mux != btn_state_mux) {
            btn_state_mux  = current_state_mux;
            last_input     = current_time;

            usb_serial.println((String)("Switched TX to: ") + (btn_state_mux ? "BT-1" : "BT-2"));
        }
    }
}

String bt1_buffer = "";
String bt2_buffer = "";

int bt1_last_message = millis();
int bt2_last_message = millis();

void update_input_buffers() {
    while (bt1_serial.available() > 0) {
        bt1_buffer = bt1_buffer + (char)bt1_serial.read();
        bt1_last_message = millis();
    }
    while (bt2_serial.available() > 0) {
        bt2_buffer = bt2_buffer + (char)bt2_serial.read();
        bt2_last_message = millis();
    }
}

void try_flush_buffers() {
    int current_time = millis();

    if (bt1_last_message+message_timeout <= current_time && bt1_buffer.length() != 0) {
        usb_serial.print((String)"BT1: " + bt1_buffer);
        bt1_buffer = "";
    }
    if (bt2_last_message+message_timeout <= current_time && bt2_buffer.length() != 0) {
        usb_serial.print((String)"BT2: " + bt2_buffer);
        bt2_buffer = "";
    }
}

void flush_incoming_to_target() {
    SerialUART &TX = btn_state_mux ? bt1_serial : bt2_serial;
    while (usb_serial.available() > 0) {
        TX.write(usb_serial.read());
    }
}

void setup() {
    pinMode(pin_switch_mux,INPUT_PULLUP);
    pinMode(pin_switch_baud,INPUT_PULLUP);

    bt1_serial.setPinout(0,1);
    bt2_serial.setPinout(4,5);

    btn_state_mux  = digitalRead(pin_switch_mux);
    btn_state_baud = digitalRead(pin_switch_baud);

    usb_serial.begin(9600);
    switch_baud_rate(baud_state_1);
}

void loop() {
    update_input_states ();
    update_input_buffers();
    try_flush_buffers   ();

    flush_incoming_to_target();
}