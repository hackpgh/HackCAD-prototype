// What a sketch gets of Arduino's own header, as far as pin_header_test.cpp needs it: names that a name of a pin must not take
// away. The values are those of no board.
#pragma once

#define HIGH 0x1
#define LOW 0x0
#define INPUT 0x01
#define OUTPUT 0x03
#define INPUT_PULLUP 0x05
#define LED_BUILTIN 13
#define PI 3.1415926535897932384626433832795

static const unsigned char A0 = 14;
static const unsigned char A1 = 15;
static const unsigned char SDA = 18;
static const unsigned char SCL = 19;

void pinMode(int pin, int mode);
void digitalWrite(int pin, int value);
