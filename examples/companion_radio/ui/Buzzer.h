/*

    Singleton class
    Controls PWM buzzer
    Tones are those used by the original MeshCore UI, for familiarity

*/

#pragma once

#ifdef PIN_BUZZER

#include <Arduino.h>
#include <Concurrency/OSThread.h>

namespace InkCore
{

class Buzzer : public OSThread
{
  public:
    static Buzzer *getInstance(); // Create or get the singleton instance
    void await();                 // Block while tone plays

    // Tones

    void peep();
    void peepHigh();
    void ping(); // Something of ours went out onto the air
    void sweep();
    void kerplop();
    void hello();
    void farewell();

  private:
    Buzzer(); // Constructor made private: force use of getInstance
    int32_t runOnce() override;

    void play(const char *tone);
    void powerOn();  // Enable PIN_BUZZER_EN
    void powerOff(); // Disable PIN_BUZZER_EN
};

} // namespace InkCore

#endif