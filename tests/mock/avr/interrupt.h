#pragma once
#include <stdint.h>
#define ISR(vector) void vector()
#define _BV(bit) (1u << (bit))
constexpr int OCF1A=1, OCIE1A=1, WGM12=3, CS11=1;
static uint8_t TCCR1A, TCCR1B, TIFR1, TIMSK1;
static uint16_t TCNT1, OCR1A;
