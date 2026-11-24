#include "led.h"
#include <Adafruit_NeoPixel.h>

// Raw ESP-IDF register/interrupt headers - deliberately NOT using Arduino's
// timerBegin()/timerAttachInterrupt()/timerAlarm() wrappers here, see below.
#include "driver/periph_ctrl.h"   // periph_module_enable()
#include "esp_intr_alloc.h"       // esp_intr_alloc()
#include "soc/timer_group_struct.h" // TIMERG0 register struct
#include "soc/interrupts.h"       // ETS_TG0_T0_LEVEL_INTR_SOURCE

namespace {

// Onboard addressable RGB LED - this is the common pin on ESP32-S3-DevKitC-1
// boards, but double-check against your board's schematic/silkscreen if it
// doesn't light up (some revisions use GPIO38 instead).
const int kLedPin = 48;
const int kLedCount = 1;

Adafruit_NeoPixel pixel(kLedCount, kLedPin, NEO_GRB + NEO_KHZ800);

// =====================================================================
// SISÄINEN LOHKO: Timer Group (TIMG0) - rekisteriohjaus + keskeytyspalvelu
// =====================================================================
// Everything below drives the LED blink cadence from hardware Timer
// Group 0 / Timer 0, configured by writing straight into its
// memory-mapped registers (the TIMERG0 struct from
// soc/timer_group_struct.h) instead of calling Arduino's
// timerBegin()/timerAlarm() helpers. The timer's alarm raises a genuine
// hardware interrupt, attached with the low-level esp_intr_alloc() API
// (not attachInterrupt()) - this is interrupt service #2 in this
// project; the maintenance switch's GPIO interrupt (see maintenance.cpp)
// is #1.
//
// The ISR itself is deliberately tiny (ack the interrupt, re-arm the
// alarm, set a flag) - it does NOT touch the NeoPixel: pixel.show()
// bit-bangs/uses RMT and is not safe to call from interrupt context, so
// the actual colour change happens in Update(), back in the normal
// loop() flow, once it sees the flag.

const uint32_t kTimerTickHz = 1000000;                     // timer counts in microseconds
const uint32_t kApbClkHz = 80000000;                       // ESP32-S3 APB_CLK feeding Timer Group
const uint32_t kTimerDivider = kApbClkHz / kTimerTickHz;    // = 80 -> 1 tick = 1us

volatile bool blinkTimerFired = false; // set by the ISR, consumed by Led::Update()
intr_handle_t blinkTimerIntrHandle = nullptr;

// --- INTERRUPT SERVICE: Timer Group alarm ISR ---
// Fires every time TIMERG0 timer 0's counter reaches its alarm value.
void IRAM_ATTR OnBlinkTimerAlarm(void* /*arg*/) {
    TIMERG0.int_clr_timers.val = (1u << 0);        // t0_int_clr - acknowledge this timer's interrupt
    TIMERG0.hw_timer[0].config.tn_alarm_en = 1;    // re-arm for the next period (self-clears on fire)
    blinkTimerFired = true;                        // hand off to Update() - no NeoPixel calls here
}

// --- DIRECT REGISTER CONTROL: reprogram the alarm period ---
// Pauses the timer, writes a new compare value straight into its alarm
// registers, reloads the live counter back to 0, then restarts it.
void ProgramBlinkTimerPeriod(unsigned long intervalMs) {
    TIMERG0.hw_timer[0].config.tn_en = 0; // pause while we reprogram it

    uint64_t ticks = (uint64_t)intervalMs * (kTimerTickHz / 1000UL);
    TIMERG0.hw_timer[0].alarmlo.tn_alarm_lo = (uint32_t)(ticks & 0xFFFFFFFFu);
    TIMERG0.hw_timer[0].alarmhi.tn_alarm_hi = (uint32_t)(ticks >> 32);

    TIMERG0.hw_timer[0].loadlo.tn_load_lo = 0;
    TIMERG0.hw_timer[0].loadhi.tn_load_hi = 0;
    TIMERG0.hw_timer[0].load.val = 1; // write-any-value: commits loadlo/loadhi into the live counter

    TIMERG0.hw_timer[0].config.tn_alarm_en = 1;
    TIMERG0.hw_timer[0].config.tn_en = 1; // resume
}

// --- DIRECT REGISTER CONTROL: one-time Timer Group bring-up ---
// periph_module_enable() is just the peripheral's clock gate - the
// actual counter/alarm/interrupt configuration below is all direct
// TIMERG0 register writes.
void SetupBlinkTimer() {
    periph_module_enable(PERIPH_TIMG0_MODULE);

    TIMERG0.hw_timer[0].config.tn_en = 0;
    TIMERG0.hw_timer[0].config.tn_use_xtal = 0;       // clock source = APB_CLK (80MHz)
    TIMERG0.hw_timer[0].config.tn_divider = kTimerDivider;
    TIMERG0.hw_timer[0].config.tn_increase = 1;       // count up
    TIMERG0.hw_timer[0].config.tn_autoreload = 1;     // reload to 0 on every alarm

    esp_intr_alloc(ETS_TG0_T0_LEVEL_INTR_SOURCE, ESP_INTR_FLAG_LEVEL1,
                   &OnBlinkTimerAlarm, nullptr, &blinkTimerIntrHandle);
    TIMERG0.int_ena_timers.val |= (1u << 0); // t0_int_ena

    ProgramBlinkTimerPeriod(300); // overwritten by SetBlinking() in practice
}

} // namespace

Led::Led() : mode(Mode::kOff), color{0, 0, 0}, blinkOn(false) {
}

void Led::Setup() {
    pixel.begin();
    pixel.setBrightness(40); // keep it comfortable to look at directly
    SetupBlinkTimer();
    Off();
}

void Led::ApplyColor(LedColor c) {
    pixel.setPixelColor(0, pixel.Color(c.r, c.g, c.b));
    pixel.show();
}

void Led::SetSolid(LedColor c) {
    mode = Mode::kSolid;
    color = c;
    ApplyColor(color);
}

void Led::SetBlinking(LedColor c, unsigned long interval) {
    mode = Mode::kBlinking;
    color = c;
    blinkOn = true;
    ProgramBlinkTimerPeriod(interval); // direct-register reconfigure, see above
    blinkTimerFired = false;
    ApplyColor(color);
}

void Led::Off() {
    mode = Mode::kOff;
    ApplyColor(LedColor{0, 0, 0});
}

void Led::Update() {
    if (mode != Mode::kBlinking) return;
    if (!blinkTimerFired) return; // hardware timer interrupt hasn't fired since last check

    blinkTimerFired = false;
    blinkOn = !blinkOn;
    ApplyColor(blinkOn ? color : LedColor{0, 0, 0});
}
