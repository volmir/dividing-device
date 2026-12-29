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
void screen(const char *a, const char *b) {
    render();
    char row[17];
    snprintf(row, sizeof(row), "%-16.16s", a);
    assert(strcmp(previousRow[0], row) == 0);
    snprintf(row, sizeof(row), "%-16.16s", b);
    assert(strcmp(previousRow[1], row) == 0);
}
bool driverEnabled() {
    return mockPins[ENABLE_PIN] == (ENABLE_ACTIVE_HIGH ? HIGH : LOW);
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
    screen("INDEX N=17 CW", "SEL: HOLD ZERO");
    onKey(SELECT_KEY); settle();
    assert(mode==IDLE && indexSession && !indexAborted && indexPosition==0);
    assert(driverEnabled() && mockPulses==origin);
    screen("INDEX 0/17", "HOLD SEL:NEXT");
    // Navigation while holding opens confirmation; cancel retains torque and origin.
    onKey(NEXT);
    assert(indexEndRequested && page==INDEX_PAGE && driverEnabled());
    screen("RELEASE HOLD?", "SEL:YES LEFT:NO");
    onKey(PREV); onKey(PLUS);
    assert(indexEndRequested && indexPosition==0 && parts==17 && driverEnabled());
    onKey(MINUS);
    assert(!indexEndRequested && indexSession && driverEnabled());
    assert(mockPulses==origin);
    for (uint16_t i=0;i<parts;i++) {
        onKey(SELECT_KEY);
        assert(mode == INDEX && driverEnabled());
        if (i==0) screen("INDEX 1/17", "MOVING SEL:STOP");
        onKey(NEXT); onKey(PLUS); assert(page==INDEX_PAGE && parts==17 && mode==INDEX);
        drainIndex();
        assert(indexPosition == i+1 && driverEnabled());
        assert(mockPulses-origin == motion::target(MOTOR_STEPS,parts,i+1));
    }
    assert(mockPulses-origin == MOTOR_STEPS && indexSession && driverEnabled());
    screen("INDEX 17/17", "DONE SEL:END");
    onKey(SELECT_KEY); assert(indexEndRequested && driverEnabled());
    onKey(MINUS); assert(!indexEndRequested && driverEnabled());
    screen("INDEX 17/17", "DONE SEL:END");
    onKey(SELECT_KEY); onKey(SELECT_KEY);
    assert(!indexSession && indexPosition==0 && !driverEnabled());

    // Abort mid-motion: stop the pulse train, keep hold commanded, prohibit resuming.
    onKey(SELECT_KEY); onKey(SELECT_KEY);
    assert(mode==INDEX);
    for (unsigned i=0;i<100 && mockPulses==origin+MOTOR_STEPS;i++) tick();
    assert(mockPulses>origin+MOTOR_STEPS && mode==INDEX);
    onKey(SELECT_KEY);
    assert(mode==IDLE && indexSession && indexAborted && pending==0 && driverEnabled());
    uint64_t stopped=mockPulses; settle();
    assert(!stepHigh && mockPulses==stopped && driverEnabled());
    screen("INDEX ABORTED", "HOLD SEL:END");
    onKey(SELECT_KEY); assert(indexEndRequested && driverEnabled());
    onKey(MINUS); assert(indexAborted && !indexEndRequested && driverEnabled());
    onKey(NEXT); assert(indexEndRequested && page==INDEX_PAGE && driverEnabled());
    onKey(SELECT_KEY);
    assert(page==JOG_PAGE && !indexSession && !driverEnabled() && !indexAborted);
    assert(mockPulses==stopped);

    // Check LCD text for the largest supported values without motion.
    onKey(PREV); assert(page==INDEX_PAGE);
    parts=360; screen("INDEX N=360 CW", "SEL: HOLD ZERO");
    onKey(SELECT_KEY); assert(indexSession && indexPosition==0);
    indexPosition=360; screen("INDEX 360/360", "DONE SEL:END");
    onKey(NEXT); onKey(SELECT_KEY);
    assert(page == JOG_PAGE && !driverEnabled());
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
