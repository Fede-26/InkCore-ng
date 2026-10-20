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
        std::string timeString = getTimeString(ao.timestamp);
        if (!timeString.empty()) {
            text += getTimeString(ao.timestamp);
            text += ": ";
        }
        text += ao.name;
        printAt(0, cursorY, text);

        // Move the cursor down
        cursorY += getLineHeight();

        // If cursor is below bottom of screen, stop looping
        if (cursorY > height())
            break;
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

    // Need to prune list here
    // Previously we were pruning in onRender, which would consume more and more memory if the applet wasn't rendered

    setFont(fontMedium); // So that we can get line height. A bit silly to call outside render..
    uint16_t lineHeight = getLineHeight();
    uint16_t displayHeight = ui->height(); // Keep enough records to fill display height. We don't know applet height until render
    uint32_t maxLines = displayHeight / lineHeight;

    if (records.size() > maxLines)
        records.resize(maxLines); // (+1 because i is an index and resize takes a count)
}