#include "./PlaceholderApplet.h"

void InkCore::PlaceholderApplet::onRender()
{
    // This placeholder applet fills its area with sparse diagonal lines
    hatchRegion(0, 0, width(), height(), 8, BLACK);
}
