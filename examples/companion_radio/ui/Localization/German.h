#define STR_DAYSAGO_1 "Vor"   // Initial part of label for past times
#define STR_DAYSAGO_2 "Tagen" // Final part of label for past times e.g "3 days ago"
#define STR_YESTERDAY "Gestern"
#define STR_PM "PM"              // Part of 12-hour times. E.g. 11PM, 2AM
#define STR_AM "AM"              // Part of 12-hour times. E.g. 11PM, 2AM
#define STR_MILES_ABRV "mi"      // Miles, unit of distance
#define STR_FEET_ABRV "fuß"      // Feet, unit of distance
#define STR_KILOMETERS_ABRV "km" // Kilometers
#define STR_METERS_ABRV "m"      // Meters

#define STR_NOPATH_1 "Hier werden"          // Multipart
#define STR_NOPATH_2 "die Pfade angezeigt." // Multipart

#define STR_HELLOWORLD "Hallo Welt!"

#define STR_UPDATE "Aktualisierung" // Display Update

#define STR_VOLTS_ABRV "V" // Symbol for Voltage (unit)
#define STR_BAT_ABRV "Bat"
#define STR_NEARBY_ABRV "Nähe" // Nearby Repeaters

#define STR_BLUETOOTH "Bluetooth"
#define STR_BLUETOOTH_ENTERCODE "Code"
#define STR_NAME "Name" // Device name

#define STR_UTC "UTC"
#define STR_SETTIMEZONE "Zeitzone"

#define STR_NOMSG "Keine Nachricht"

#define STR_NOCHMSG_1 "Keine Nachricht" // Multipart
#define STR_NOCHMSG_2 "im Kanal"        // Multipart

#define STR_SHUTTINGDOWN "Wird heruntergefahren"
#define STR_REBOOTING "Wird neu gestartet"
#define STR_FORMATTING_1 "Formatierung läuft."
#define STR_FORMATTING_2 "Dauert einige Minuten."

#define STR_NEXTTILE "Nächste Kachel"          // When layout shows multiple applets side-by-side
#define STR_ADVERT "Advert"                    // Announce our device to mesh
#define STR_SYSTEM "System"                    // Options which affect device hardware
#define STR_DISPLAY "Anzeige"                  // Options which affet the UI
#define STR_SHUTDOWN "Herunterfahren"          // Power off the device
#define STR_EXIT "Beenden"                     // Close the menu
#define STR_FRONTLIGHT "Beleuchtung"           // Light which illuminates the display
#define STR_FRONTLIGHT_BRIGHTNESS "Helligkeit" // Brightness of the light which illuminates the display
#define STR_WIFI "WiFi"                        // WiFi, WLAN
#define STR_GNSS_ABRV "GPS"
#define STR_MSGTONE_ABRV "Nachrichtenton" // Noise from buzzer when message is received
#define STR_KEYTONE_ABRV "Tastenton"      // Noise from buzzer when hardware button is pressed
#define STR_TIMEZONE "Zeitzone"
#define STR_APPLETS "Seiten"               // Page of display information, which user can enable / disable
#define STR_AUTOSHOW "Popup"               // An applet in automatically shown when it has new data
#define STR_LAYOUT "Layout"                // Arrangement of applets. (One only, two side-by-side etc)
#define STR_ROTATE "Drehen"                // Rotate the display image by 90 degrees
#define STR_ROTATE_INPUT "Joystick drehen" // Rotate direction of joystick (or other input)
#define STR_BATICON "Batterie"             // Small battery-level indicator, in top right of display
#define STR_INVERTCOLOR "Farbe umkehren"
#define STR_24HCLOCK_ABRV "24h Mode" // 23:00 rather than 11:00PM
#define STR_METRIC_UNITS "Metrisch"  // Meters and km rather than feet and miles

#define STR_AUXBUTTON "Zusatztaste" // Menu: settings for the aux ("function") button
#define STR_AUXHOLD "Halten"        // Menu: how long the aux button must be held, for a long press
#define STR_AUXACT_NONE "Keine"     // Aux button action: do nothing
#define STR_AUXACT_LIGHT "Licht"    // Aux button action: display light on, while button held
#define STR_AUXACT_LOCK "Dauer"     // Aux button action: display light on / off, permanently
#define STR_AUXACT_BACK "Zurück"    // Aux button action: show previous applet
#define STR_AUXACT_TILE "Fokus"     // Aux button action: change which tile is focused
#define STR_AUXACT_MENU "Menü"      // Aux button action: open the menu
#define STR_AUXACT_ADVERT "Advert"  // Aux button action: announce our device to mesh

#define STR_BEACON "Bake"                    // Menu: periodic advert carrying our GPS position
#define STR_BEACON_ACTIVE "Aktiv"            // Menu: whether the beacon is currently running
#define STR_BEACON_DISTANCE "Distanz"        // Menu: how far we must move, before adverting again
#define STR_BEACON_MOVING "In Bewegung"      // Menu: shortest gap between adverts, while we are moving
#define STR_BEACON_STILL "Stillstand"        // Menu: longest gap between adverts, while we are stationary
#define STR_BEACON_DURATION "Dauer"          // Menu: how long the beacon runs, before switching itself off
#define STR_BEACON_NOGPS "GPS ist aus"       // Menu: why the beacon can't be switched on
#define STR_BEACON_NOSHARE "Advert-Ort: aus" // Menu: why the beacon can't be switched on. App isn't sharing our position
#define STR_NEVER "Nie"                      // A gap between adverts so long that it never comes
#define STR_MINUTES_ABRV "Min"               // Minutes, unit of time
#define STR_HOURS_ABRV "Std"                 // Hours, unit of time

#define STR_RECENTADVERTS "Ankündigungen"

#define STR_UNKNOWNCHANNEL "Unbekannter Kanal" // MeshCore group channel

#define STR_NOCONTACTMSG_1 "Keine Nachricht" // Multipart
#define STR_NOCONTACTMSG_2 "von Kontakten"   // Multipart

#define STR_GNSSINFO "GPS-Info"           // Name of applet which displays info about GNSS hardware
#define STR_POWER "Aktiv"                 // Whether GNSS Hardware is on or off
#define STR_STATE "Status"                // Status of the GNSS hardware
#define STR_SATELLITES_ABRV "Sat"         // How many satellites the GNSS hardware can see
#define STR_LATITUDE_ABRV "Breite"        // Latitude
#define STR_LONGITUDE_ABRV "Länge"        // Longitude
#define STR_ALTITUDE_ABRV "Höhe"          // Altitude
#define STR_GNSSON "Ja"                   // When hardware has power
#define STR_GNSSOFF "Nein"                // When hardware does not have power
#define STR_GNSSOFFINAPP "Nein (bei App)" // When GNSS hardware is powered off by a connected app (rather than a hardware switch)
#define STR_GNSSERROR "Fehler"            // State of GNSS hardware: not functioning correctly (no hardware installed?)
#define STR_GNSSNOFIX "Suche"             // State of GNSS hardware: searching for position
#define STR_GNSSFIX "GPS-Fix"             // State of GNSS hardware: position known
#define STR_GNSSEXTINFO "GPS Extra"   // Name of applet which displays info derived from the GNSS position
#define STR_PLUSCODE "Plus-Code"          // Open Location Code, a.k.a. Plus Code
#define STR_MAIDENHEAD "Locator"         // Maidenhead locator, as used by amateur radio

#define STR_NEARBYREPEATERS "Repeater in der Nähe" // Title of applet. Shows names of repeaters which have a direct connection to
#define STR_NEARBYREPEATERS_ABRV "In der Nähe"     // Shorter version of STR_NEARBYREPEATERS, if screen is small

#define STR_NOISEFLOOR "Grundrauschen"
#define STR_DBM_ABRV "dBm" // Unit for decibel meters
#define STR_MAX_ABRV "Max" // Maximum
#define STR_MIN_ABRV "Min" // Minimum

#define STR_GROUPCHANNEL "Kanal" // MeshCore's Group Channel
#define STR_UNKNOWN "Unbekannt"
#define STR_ME "Mir" // Sender field shown for messages that we ourselves send

#define STR_COMPOSEMESSAGE "Nachricht verfassen"  // When typing a message to send
#define STR_SELECTRECIPIENT "Empfänger auswählen" // Choose destination for message

#define STR_WIFIINFO "WLan-Info"        // Title of WiFi Info applet
#define STR_WIFISSID "SSID"             // Name of WiFi network
#define STR_WIFIIP "IP"                 // Local IP address of our device
#define STR_WIFICONNECTED "Verbunden"   // State of WiFi: connected
#define STR_WIFIDISCONNECTED "Getrennt" // State of Wifi: not connected
#define STR_WIFIDISABLED "Deaktiviert"  // State of WiFi: hardware disabled by user

#define STR_CLOCK_UNSET "Die Uhr ist nicht gestellt." // Displayed on fullscreen clock applet when time is unknown

#define STR_APPLET_CONTACTMSG "Aus Kontakten"              // Applet menu label. Displays messages from contacts
#define STR_APPLET_CHANNELMSG "Im Kanal"                   // Applet menu label. Displays messages from group channel
#define STR_APPLET_MESSAGES "Nachrichten"                  // Applet menu label. Displays all messages
#define STR_APPLET_ADVERTS "Adverts"                       // Applet menu label. Displays list of adverts received via mesh
#define STR_APPLET_NEARBY "Nähe"                           // Applet menu label. Displays list of nearby repeaters
#define STR_APPLET_PATHPLOT "Pfade"                        // Applet menu label. Displays path of received packet on a map
#define STR_APPLET_GPSINFO "GPS-Info"                      // Applet menu label. Display info about GNSS hardware
#define STR_APPLET_GPSEXTINFO "GPS Extra"           // Applet menu label. Display info derived from the GNSS position
#define STR_APPLET_NOISEFLOOR "Grundrauschen"              // Applet menu label. Displays info about noise floor level
#define STR_APPLET_SENDERLOCATION "Standort des Absenders" // Applet menu label. Displays position of message sender
#define STR_APPLET_BATTERYPERCENT "Akku"                   // Applet menu label. Displays SOC of battery
#define STR_APPLET_WIFIINFO "WLan-Info"                    // Applet menu label. Displays info about WiFi
#define STR_APPLET_CLOCK "Uhr"                             // Applet menu label. Displays current time