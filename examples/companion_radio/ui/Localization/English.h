#define STR_DAYSAGO_1 ""         // No leading portion of string
#define STR_DAYSAGO_2 "days ago" // Part of label for past times e.g "3 days ago"
#define STR_YESTERDAY "Yesterday"
#define STR_PM "PM"              // Part of 12-hour times. E.g. 11PM, 2AM
#define STR_AM "AM"              // Part of 12-hour times. E.g. 11PM, 2AM
#define STR_MILES_ABRV "mi"      // Miles, unit of distance
#define STR_FEET_ABRV "ft"       // Feet, unit of distance
#define STR_KILOMETERS_ABRV "km" // Kilometers
#define STR_METERS_ABRV "m"      // Meters

#define STR_NOPATH_1 "Paths will"  // Multipart
#define STR_NOPATH_2 "appear here" // Multipart

#define STR_HELLOWORLD "Hello, World!"

#define STR_UPDATE "Update" // Display Update

#define STR_VOLTS_ABRV "V" // Symbol for Voltage (unit)
#define STR_BAT_ABRV "Bat"
#define STR_NEARBY_ABRV "Near" // Nearby Repeaters

#define STR_BLUETOOTH "Bluetooth"
#define STR_BLUETOOTH_ENTERCODE "Enter this code"
#define STR_NAME "Name" // Device name

#define STR_UTC "UTC"
#define STR_SETTIMEZONE "Set Time Zone"

#define STR_NOMSG "No Message"

#define STR_NOCHMSG_1 "No message"  // Multipart
#define STR_NOCHMSG_2 "in channels" // Multipart

#define STR_SHUTTINGDOWN "Shutting Down"
#define STR_REBOOTING "Rebooting"
#define STR_FORMATTING_1 "Formatting, please wait."
#define STR_FORMATTING_2 "May take several minutes."

#define STR_NEXTTILE "Next Tile"               // When layout shows multiple applets side-by-side
#define STR_ADVERT "Advert"                    // Announce our device to mesh
#define STR_SYSTEM "System"                    // Options which affect device hardware
#define STR_DISPLAY "Display"                  // Options which affet the UI
#define STR_SHUTDOWN "Shut Down"               // Power off the device
#define STR_EXIT "Exit"                        // Close the menu
#define STR_FRONTLIGHT "Front Light"           // Light which illuminates the display
#define STR_FRONTLIGHT_BRIGHTNESS "Brightness" // Brightness of the light which illuminates the display
#define STR_WIFI "WiFi"                        // WiFi, WLAN
#define STR_GNSS_ABRV "GPS"
#define STR_MSGTONE_ABRV "Msg Tone" // Noise from buzzer when message is received
#define STR_KEYTONE_ABRV "Key Tone" // Noise from buzzer when hardware button is pressed
#define STR_TIMEZONE "Time Zone"
#define STR_APPLETS "Applets"              // Page of display information, which user can enable / disable
#define STR_AUTOSHOW "Auto-show"           // An applet in automatically shown when it has new data
#define STR_LAYOUT "Layout"                // Arrangement of applets. (One only, two side-by-side etc)
#define STR_ROTATE "Rotate"                // Rotate the display image by 90 degrees
#define STR_ROTATE_INPUT "Rotate Joystick" // Rotate direction of joystick (or other input)
#define STR_BATICON "Battery Icon"         // Small battery-level indicator, in top right of display
#define STR_INVERTCOLOR "Invert Color"
#define STR_24HCLOCK_ABRV "24H Clock" // 23:00 rather than 11:00PM
#define STR_METRIC_UNITS "Metric"     // Meters and km rather than feet and miles

#define STR_AUXBUTTON "Aux Button" // Menu: settings for the aux ("function") button
#define STR_AUXHOLD "Hold"         // Menu: how long the aux button must be held, for a long press
#define STR_AUXACT_NONE "None"     // Aux button action: do nothing
#define STR_AUXACT_LIGHT "Light"   // Aux button action: display light on, while button held
#define STR_AUXACT_LOCK "Lock"     // Aux button action: display light on / off, permanently
#define STR_AUXACT_BACK "Back"     // Aux button action: show previous applet
#define STR_AUXACT_TILE "Focus"    // Aux button action: change which tile is focused
#define STR_AUXACT_MENU "Menu"     // Aux button action: open the menu
#define STR_AUXACT_ADVERT "Advert" // Aux button action: announce our device to mesh

#define STR_BEACON "Beacon"                  // Menu: periodic advert carrying our GPS position
#define STR_BEACON_ACTIVE "Active"           // Menu: whether the beacon is currently running
#define STR_BEACON_DISTANCE "Distance"       // Menu: how far we must move, before adverting again
#define STR_BEACON_MOVING "Moving"           // Menu: shortest gap between adverts, while we are moving
#define STR_BEACON_STILL "Still"             // Menu: longest gap between adverts, while we are stationary
#define STR_BEACON_DURATION "Duration"       // Menu: how long the beacon runs, before switching itself off
#define STR_BEACON_NOGPS "GPS is off"        // Menu: why the beacon can't be switched on
#define STR_BEACON_NOSHARE "Advert loc: off" // Menu: why the beacon can't be switched on. App isn't sharing our position
#define STR_NEVER "Never"                    // A gap between adverts so long that it never comes
#define STR_MINUTES_ABRV "min"               // Minutes, unit of time
#define STR_HOURS_ABRV "h"                   // Hours, unit of time

#define STR_RECENTADVERTS "Recent Adverts"

#define STR_UNKNOWNCHANNEL "Unknown Channel" // MeshCore group channel

#define STR_NOCONTACTMSG_1 "No message"    // Multipart
#define STR_NOCONTACTMSG_2 "from contacts" // Multipart

#define STR_GNSSINFO "GPS Info"      // Name of applet which displays info about GNSS hardware
#define STR_POWER "Power"            // Whether GNSS Hardware is on or off
#define STR_STATE "State"            // Status of the GNSS hardware
#define STR_SATELLITES_ABRV "Sats"   // How many satellites the GNSS hardware can see
#define STR_LATITUDE_ABRV "Lat"      // Latitude
#define STR_LONGITUDE_ABRV "Long"    // Longitude
#define STR_ALTITUDE_ABRV "Alt"      // Altitude
#define STR_GNSSON "On"              // When hardware has power
#define STR_GNSSOFF "Off"            // When hardware does not have power
#define STR_GNSSOFFINAPP "Off (App)" // When GNSS hardware is powered off by a connected app (rather than a hardware switch)
#define STR_GNSSERROR "Failure"      // State of GNSS hardware: not functioning correctly (no hardware installed?)
#define STR_GNSSNOFIX "No Fix"       // State of GNSS hardware: searching for position
#define STR_GNSSFIX "Fix"            // State of GNSS hardware: position known
#define STR_GNSSEXTINFO "GPS Extra"   // Name of applet which displays info derived from the GNSS position
#define STR_PLUSCODE "Plus Code"          // Open Location Code, a.k.a. Plus Code
#define STR_MAIDENHEAD "Locator"         // Maidenhead locator, as used by amateur radio


#define STR_NEARBYREPEATERS "Nearby Repeaters" // Title of applet. Shows names of repeaters which have a direct connection to
#define STR_NEARBYREPEATERS_ABRV "Nearby"      // Shorter version of STR_NEARBYREPEATERS, if screen is small

#define STR_NOISEFLOOR "Noise Floor"
#define STR_DBM_ABRV "dBm" // Unit for decibel meters
#define STR_MAX_ABRV "Max" // Maximum
#define STR_MIN_ABRV "Min" // Minimum

#define STR_GROUPCHANNEL "Channel" // MeshCore's Group Channel
#define STR_UNKNOWN "Unknown"
#define STR_ME "Me" // Sender field shown for messages that we ourselves send

#define STR_COMPOSEMESSAGE "Compose Message"   // When typing a message to send
#define STR_SELECTRECIPIENT "Select Recipient" // Choose destination for message

#define STR_WIFIINFO "WiFi Info"            // Title of WiFi Info applet
#define STR_WIFISSID "SSID"                 // Name of WiFi network
#define STR_WIFICONNECTED "Connected"       // State of WiFi: connected
#define STR_WIFIDISCONNECTED "Disconnected" // State of Wifi: not connected
#define STR_WIFIDISABLED "Disabled"         // State of WiFi: hardware disabled by user
#define STR_WIFIIP "IP"                     // Local IP address of our device

#define STR_CLOCK_UNSET "Clock not set" // Displayed on fullscreen clock applet when time is unknown

#define STR_APPLET_CONTACTMSG "Contact Msg"         // Applet menu label. Displays messages from contacts
#define STR_APPLET_CHANNELMSG "Channel Msg"         // Applet menu label. Displays messages from group channel
#define STR_APPLET_MESSAGES "Messages"              // Applet menu label. Displays all messages
#define STR_APPLET_ADVERTS "Adverts"                // Applet menu label. Displays list of adverts received via mesh
#define STR_APPLET_NEARBY "Nearby"                  // Applet menu label. Displays list of nearby repeaters
#define STR_APPLET_PATHPLOT "Path Plot"             // Applet menu label. Displays path of received packet on a map
#define STR_APPLET_GPSINFO "GPS Info"               // Applet menu label. Display info about GNSS hardware
#define STR_APPLET_GPSEXTINFO "GPS Extra"           // Applet menu label. Display info derived from the GNSS position
#define STR_APPLET_NOISEFLOOR "Noise Floor"         // Applet menu label. Displays info about noise floor level
#define STR_APPLET_SENDERLOCATION "Sender Location" // Applet menu label. Displays position of message sender
#define STR_APPLET_BATTERYPERCENT "Battery %"       // Applet menu label. Displays SOC of battery
#define STR_APPLET_WIFIINFO "WiFi Info"             // Applet menu label. Displays info about WiFi
#define STR_APPLET_CLOCK "Clock"                    // Applet menu label. Displays current time