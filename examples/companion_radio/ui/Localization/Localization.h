/*
 *
 *   Unifies all localization files to a single importable header
 *
 */

#pragma once

#if defined(INKCORE_LOCALIZATION_EN)
#include "English.h"
#elif defined(INKCORE_LOCALIZATION_EO)
#include "Esperanto.h"
#elif defined(INKCORE_LOCALIZATION_DE)
#include "German.h"
#else
#include "English.h" // Fallback, so IDE can see the strings during dev
#endif
