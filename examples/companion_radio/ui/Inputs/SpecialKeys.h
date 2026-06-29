/*
 *
 *  Contains cross-input definition for non-printable keys on a keyboard
 *
 */

#pragma once

#include <Arduino.h>

namespace InkCore::Inputs
{

enum class SpecialKey {
    ESCAPE,
    BACKSPACE,
    TAB,
    ENTER,
    LEFT,
    RIGHT,
    UP,
    DOWN,
};

}