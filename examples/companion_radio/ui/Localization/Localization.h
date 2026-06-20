/*
 *
 *   Unifies all localization files to a single importable header
 *
 */

#if defined(INKCORE_LOCALIZATION_EN)
#include "English.h"
#elif defined(INKCORE_LOCALIZATION_EO)
#include "Esperanto.h"
#else
#include "English.h" // Fallback, so IDE can see the strings during dev
#endif
