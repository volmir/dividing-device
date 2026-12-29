#include <cassert>
#include <iostream>
#include "../dividing_device/dividing_device.ino"
uint32_t mockMillis=0;
uint64_t mockPulses=0;
uint8_t mockPins[70]={0};
int mockKey=1023;
uint8_t mockStepPin=STEP_PIN;
static uint32_t ticks=0;
void tick() {
    TIMER1_COMPA_vect();
    if (++ticks % 10 == 0) ++mockMillis;
}
void settle() { for (int i=0;i<100;i++) tick(); }
void drainIndex() {
    uint32_t limit=1000000;
    while (mode == INDEX && limit--) tick();
    assert(mode == IDLE && !stepHigh && indexDone);
    loop();
}
int main() {
    setup();
    assert(mockPins[ENABLE_PIN] == (ENABLE_ACTIVE_HIGH ? LOW : HIGH));
    onKey(SELECT_KEY); settle();
    assert(mode == GEAR);
    for (uint32_t i=0;i<ENCODER_PULSES*teeth;i++) {
        encoderTick();
        for (int t=0;t<20;t++) tick();
    }
    assert(mockPulses == MOTOR_STEPS && !pending);
    assert(mode == GEAR);
    onKey(NEXT); assert(page == GEAR_PAGE);
    onKey(SELECT_KEY); assert(mode == IDLE);
    settle();

    onKey(NEXT); assert(page == INDEX_PAGE);
    parts=17; uint64_t origin=mockPulses;
    for (uint16_t i=0;i<parts;i++) {
        onKey(SELECT_KEY);
        assert(mode == INDEX);
        drainIndex();
        assert(indexPosition == i+1);
        assert(mockPulses-origin == motion::target(MOTOR_STEPS,parts,i+1));
    }
    assert(mockPulses-origin == MOTOR_STEPS && indexSession);
    assert(mockPins[ENABLE_PIN] == (ENABLE_ACTIVE_HIGH ? HIGH : LOW));
    onKey(SELECT_KEY); assert(!indexSession && indexPosition==0);
    onKey(SELECT_KEY); tick(); onKey(SELECT_KEY);
    assert(mode == IDLE && !indexSession && pending == 0);
    settle();

    onKey(NEXT); assert(page == JOG_PAGE);
    onKey(PLUS); assert(!clockwise);
    onKey(SELECT_KEY); assert(mode == JOG);
    settle();
    uint64_t before=mockPulses;
    for (int t=0;t<1000;t++) tick();
    assert(mockPulses>before);
    onKey(PLUS); assert(!clockwise);
    onKey(SELECT_KEY); settle(); assert(mode == IDLE && !stepHigh);
    before=mockPulses; settle(); assert(mockPulses==before);

    onKey(PREV); onKey(PREV); assert(page == GEAR_PAGE);
    onKey(SELECT_KEY);
    for (int i=0;i<10000 && mode==GEAR;i++) encoderTick();
    assert(mode == FAULT && pending==0);
    before=mockPulses; settle(); loop();
    assert(mockPulses==before);
    assert(mockPins[ENABLE_PIN] == (ENABLE_ACTIVE_HIGH ? LOW : HIGH));
    onKey(SELECT_KEY); assert(mode==IDLE);

    // Set K with keys on the dedicated parameter page; SELECT must not move.
    onKey(NEXT); onKey(NEXT); onKey(NEXT); assert(page == HOB_STARTS_PAGE);
    assert(hobStarts == 1); onKey(PLUS); onKey(PLUS); assert(hobStarts==3);
    onKey(SELECT_KEY); assert(mode==IDLE);
    onKey(PREV); onKey(PREV); onKey(PREV); assert(page==GEAR_PAGE);
    onKey(SELECT_KEY); settle();
    assert(mode==GEAR && hobStarts==3);
    onKey(PLUS); assert(hobStarts==3 && teeth==24);
    before=mockPulses;
    for (uint32_t i=0;i<ENCODER_PULSES*teeth;i++) {
        encoderTick();
        for (int t=0;t<20;t++) tick();
    }
    assert(mockPulses-before == uint64_t(MOTOR_STEPS)*3 && pending==0);
    onKey(SELECT_KEY); settle(); assert(mode==IDLE);
    onKey(NEXT); onKey(NEXT); onKey(NEXT);
    for (unsigned i=0;i<20;i++) onKey(PLUS);
    assert(hobStarts == MAX_HOB_STARTS);
    for (unsigned i=0;i<20;i++) onKey(MINUS);
    assert(hobStarts == MIN_HOB_STARTS);

    mockKey=700; assert(pollKey(mockMillis)==NONE);
    mockMillis+=31; assert(pollKey(mockMillis)==SELECT_KEY);
    mockMillis+=1000; assert(pollKey(mockMillis)==NONE);
    mockKey=1023; pollKey(mockMillis); mockMillis+=31; assert(pollKey(mockMillis)==NONE);
    std::cout << "PASS: firmware state/pulse simulation (STEP pin " << int(STEP_PIN) << ")\n";
}
