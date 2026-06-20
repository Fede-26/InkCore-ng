#include "./AdvertApplet.h"

#include "MyMesh.h"

void InkCore::AdvertApplet::onRender()
{
    // Bar at top of applet
    drawHeader(STR_RECENTADVERTS);

    const int16_t headerHeight = getHeaderHeight();
    int16_t cursorY = headerHeight; // This will increase as we loop over the observations

    // For each advert we've heard
    for (int32_t i = 0; i < records.size(); i++) {
        // Print the advert
        AdvertObservation ao = records.at(i);
        std::string text;
        text += getTimeString(ao.timestamp);
        text += ": ";
        text += ao.name;
        printAt(0, cursorY, text);

        // Move the cursor down
        cursorY += getLineHeight();

        // If cursor is below bottom of screen, stop looping and prune the list
        if (cursorY > height()) {
            records.resize(i + 1); // (+1 because i is an index and resize takes a count)
            break;
        }
    }
}

void InkCore::AdvertApplet::onAdvert(ContactInfo &contact)
{
    // Store info about this advert, to be drawn in onRender
    AdvertObservation ao;
    ao.name = contact.name;
    ao.timestamp = the_mesh.getRTCClock()->getCurrentTime();
    records.insert(records.begin(), ao);

    // Want to update display, if applet is foreground
    requestUpdate();

    // Suggest that our applet becomes foreground, if permitted
    requestAutoshow();

    // We will prune the list in onRender
}