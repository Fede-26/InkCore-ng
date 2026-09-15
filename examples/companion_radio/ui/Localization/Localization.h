/*
 *
 *   Unifies all localization files to a single importable header
 *
 */

#pragma once

// Temporarily assign values to possible strings we might receive from the InkCore builder too
#define EN 0
#define EO 1
#define DE 2
#define IT 3

#if INKCORE_LOCALIZATION == EN
#include "English.h"
#elif INKCORE_LOCALIZATION == EO
#include "Esperanto.h"
#elif INKCORE_LOCALIZATION == DE
#include "German.h"
#elif INKCORE_LOCALIZATION == IT
#include "Italian.h"
#else
#include "English.h" // Fallback, so IDE can see the strings during dev
#endif

// Remove the temporary values so they don't accidentally interfere with some other part of the code
#undef EN
#undef EO
#undef DE
#undef IT