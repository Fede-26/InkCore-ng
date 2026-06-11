/*

    Lists most recent adverts

*/

#pragma once

#include "Applet.h"

#include <vector>

namespace InkCore
{

class AdvertApplet : public Applet
{
  public:
    void onRender() override;
    void onAdvert(ContactInfo &contact) override;

  private:
    struct AdvertObservation {
        std::string name = "";
        uint32_t timestamp = 0;
    };
    std::vector<AdvertObservation> records;
};

} // namespace InkCore