#pragma once
#include <stdint.h>

// ── Pin assignments ──────────────────────────────────────────────────────────
static constexpr uint8_t kPinPwmOut   = 6;
static constexpr uint8_t kPinPwmAux   = 13;
static constexpr uint8_t kPinLedR     = 9;
static constexpr uint8_t kPinLedG     = 5;
static constexpr uint8_t kPinLedB     = 10;
static constexpr uint8_t kPinButton   = 7;

// Arduino Leonardo: A0=14, A1=15, A2=16, A3=17
static constexpr uint8_t kPinFreq     = 14;  // A0 – frequency pot
static constexpr uint8_t kPinDepth    = 15;  // A1 – depth pot
static constexpr uint8_t kPinMode     = 16;  // A2 – mode pot
static constexpr uint8_t kPinEnvelope = 17;  // A3 – guitar envelope input

// ── Tremolo parameters ───────────────────────────────────────────────────────
static constexpr float   kFreqMin     = 1.0f;
static constexpr float   kFreqMax     = 25.0f;

// ── Timing / UI ──────────────────────────────────────────────────────────────
static constexpr uint32_t kLongPressDuration_us = 1500000UL;

// ── Pattern mode ─────────────────────────────────────────────────────────────
static constexpr uint16_t kPatternCapacity          = 300U;
static constexpr uint32_t kPatternSampleInterval_us = 50000UL;  // 50 ms → 15 s max, 20 Hz
static constexpr uint16_t kArmingWindow_ms          = 1000U;
static constexpr uint8_t  kArmingTapCount           = 4U;
