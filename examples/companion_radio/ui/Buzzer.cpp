#pragma once

#ifdef PIN_BUZZER

#include "Buzzer.h"

#include <NonBlockingRtttl.h>

InkCore::Buzzer::Buzzer() : OSThread("Buzzer")
{
    OSThread::disable(); // Nothing to play yet

    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW); // According to helpers/ui/buzzer.cpp: need to pull low by default to avoid extreme power draw
}

// Get access to (or create) the singleton instance of this class
InkCore::Buzzer *InkCore::Buzzer::getInstance()
{
    // Instantiate the class the first time this method is called
    static Buzzer *const singletonInstance = new Buzzer;

    return singletonInstance;
}

// Thread task
int32_t InkCore::Buzzer::runOnce()
{
    if (!rtttl::done()) {
        rtttl::play(); // Service the library
        return 0;
    }

    // If finished playing
    else {
        powerOff();
        return OSThread::disable();
    }
}

void InkCore::Buzzer::await()
{
    while (!rtttl::done())
        rtttl::play();
    powerOff();
    OSThread::disable();
}

void InkCore::Buzzer::powerOn()
{
#ifdef PIN_BUZZER_EN
    pinMode(PIN_BUZZER_EN, OUTPUT);
    digitalWrite(PIN_BUZZER_EN, HIGH);
#endif
}

void InkCore::Buzzer::powerOff()
{
#ifdef PIN_BUZZER_EN
    pinMode(PIN_BUZZER_EN, OUTPUT);
    digitalWrite(PIN_BUZZER_EN, HIGH);
#endif
}

void InkCore::Buzzer::play(const char *tone)
{
    if (rtttl::isPlaying())
        rtttl::stop();

    powerOn(); // For PIN_BUZZER_EN
    rtttl::begin(PIN_BUZZER, tone);

    // Begin running our thread, to service the RTTTL library's loop
    OSThread::enabled = true;
    OSThread::setIntervalFromNow(0);
}

void InkCore::Buzzer::peep()
{
    play("peep:d=32,o=7,b=240:c");
}

void InkCore::Buzzer::peepHigh()
{
    play("peep:d=32,o=7,b=240:g");
}

void InkCore::Buzzer::ping()
{
    play("ping:d=32,o=7,b=240:c,e,g");
}

void InkCore::Buzzer::sweep()
{
    play("sweep:d=4,o=6,b=200:32e,32g,32b,16c7");
}

void InkCore::Buzzer::kerplop()
{
    play("kerplop:d=16,o=6,b=120:32g#,32c#");
}

void InkCore::Buzzer::hello()
{
    play("hello:d=4,o=5,b=160:16c6,16e6,8g6");
}

void InkCore::Buzzer::farewell()
{
    play("farewell:d=4,o=5,b=100:8g5,16e5,16c5");
}

#endif