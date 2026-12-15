#define STR_DAYSAGO_1 ""          // No leading portion of string
#define STR_DAYSAGO_2 "giorni fa" // Part of label for past times e.g "3 days ago"
#define STR_YESTERDAY "Ieri"
#define STR_PM "PM"              // Part of 12-hour times. E.g. 11PM, 2AM
#define STR_AM "AM"              // Part of 12-hour times. E.g. 11PM, 2AM
#define STR_MILES_ABRV "mi"      // Miles, unit of distance
#define STR_FEET_ABRV "ft"       // Feet, unit of distance
#define STR_KILOMETERS_ABRV "km" // Kilometers
#define STR_METERS_ABRV "m"      // Meters

#define STR_NOPATH_1 "Il percorso"  // Multipart
#define STR_NOPATH_2 "apparirà qui" // Multipart

#define STR_HELLOWORLD "Hello, World!"

#define STR_UPDATE "Aggiorna" // Display Update

#define STR_VOLTS_ABRV "V" // Symbol for Voltage (unit)
#define STR_BAT_ABRV "Bat"
#define STR_NEARBY_ABRV "Vicino" // Nearby Repeaters

#define STR_BLUETOOTH "Bluetooth"
#define STR_BLUETOOTH_ENTERCODE "Inserisci questo codice"
#define STR_NAME "Nome" // Device name

#define STR_UTC "UTC"
#define STR_SETTIMEZONE "Imposta fuso orario"

#define STR_NOMSG "Nessun messaggio"

#define STR_NOCHMSG_1 "Nessun messaggio" // Multipart
#define STR_NOCHMSG_2 "nei canali"       // Multipart

#define STR_SHUTTINGDOWN "Spegnimento"
#define STR_REBOOTING "Riavvio"
#define STR_FORMATTING_1 "Formattazione, attendere."
#define STR_FORMATTING_2 "Può richiedere diversi minuti."

#define STR_NEXTTILE "Prossima scheda"         // When layout shows multiple applets side-by-side
#define STR_ADVERT "Advert"                    // Announce our device to mesh
#define STR_SYSTEM "Sistema"                   // Options which affect device hardware
#define STR_DISPLAY "Display"                  // Options which affet the UI
#define STR_SHUTDOWN "Spegni"                  // Power off the device
#define STR_EXIT "Esci"                        // Close the menu
#define STR_FRONTLIGHT "Illuminazione"         // Light which illuminates the display
#define STR_FRONTLIGHT_BRIGHTNESS "Luminosità" // Brightness of the light which illuminates the display
#define STR_WIFI "WiFi"                        // WiFi, WLAN
#define STR_GNSS_ABRV "GPS"
#define STR_MSGTONE_ABRV "Tono Msg"   // Noise from buzzer when message is received
#define STR_KEYTONE_ABRV "Tono Tasto" // Noise from buzzer when hardware button is pressed
#define STR_TIMEZONE "Fuso Orario"
#define STR_APPLETS "Applets"             // Page of display information, which user can enable / disable
#define STR_AUTOSHOW "Auto-show"          // An applet in automatically shown when it has new data
#define STR_LAYOUT "Layout"               // Arrangement of applets. (One only, two side-by-side etc)
#define STR_ROTATE "Ruota"                // Rotate the display image by 90 degrees
#define STR_ROTATE_INPUT "Ruota Joystick" // Rotate direction of joystick (or other input)
#define STR_BATICON "Icona Batteria"      // Small battery-level indicator, in top right of display
#define STR_INVERTCOLOR "Inverti Colori"
#define STR_24HCLOCK_ABRV "Ora 24H" // 23:00 rather than 11:00PM
#define STR_METRIC_UNITS "Metrico"  // Meters and km rather than feet and miles

#define STR_AUXBUTTON "Tasto Funzione" // Menu: settings for the aux ("function") button
#define STR_AUXHOLD "Attesa"           // Menu: how long the aux button must be held, for a long press
#define STR_AUXACT_NONE "Niente"       // Aux button action: do nothing
#define STR_AUXACT_LIGHT "Luce"        // Aux button action: display light on, while button held
#define STR_AUXACT_LOCK "Fissa"        // Aux button action: display light on / off, permanently
#define STR_AUXACT_BACK "Indietro"     // Aux button action: show previous applet
#define STR_AUXACT_TILE "Focus"        // Aux button action: change which tile is focused
#define STR_AUXACT_MENU "Menu"         // Aux button action: open the menu
#define STR_AUXACT_ADVERT "Advert"     // Aux button action: announce our device to mesh

#define STR_BEACON "Beacon"                   // Menu: periodic advert carrying our GPS position
#define STR_BEACON_ACTIVE "Attivo"            // Menu: whether the beacon is currently running
#define STR_BEACON_DISTANCE "Distanza"        // Menu: how far we must move, before adverting again
#define STR_BEACON_MOVING "In moto"           // Menu: shortest gap between adverts, while we are moving
#define STR_BEACON_STILL "Fermo"              // Menu: longest gap between adverts, while we are stationary
#define STR_BEACON_DURATION "Durata"          // Menu: how long the beacon runs, before switching itself off
#define STR_BEACON_NOGPS "GPS spento"         // Menu: why the beacon can't be switched on
#define STR_BEACON_NOSHARE "Pos. advert: off" // Menu: why the beacon can't be switched on. App isn't sharing our position
#define STR_NEVER "Mai"                       // A gap between adverts so long that it never comes
#define STR_MINUTES_ABRV "min"                // Minutes, unit of time
#define STR_HOURS_ABRV "h"                    // Hours, unit of time

#define STR_RECENTADVERTS "Adverts Recenti"

#define STR_UNKNOWNCHANNEL "Canale Sconosciuto" // MeshCore group channel

#define STR_NOCONTACTMSG_1 "Nessun messaggio" // Multipart
#define STR_NOCONTACTMSG_2 "dai contatti"     // Multipart

#define STR_GNSSINFO "Info GPS"      // Name of applet which displays info about GNSS hardware
#define STR_POWER "Alimentazione"    // Whether GNSS Hardware is on or off
#define STR_STATE "Stato"            // Status of the GNSS hardware
#define STR_SATELLITES_ABRV "Sats"   // How many satellites the GNSS hardware can see
#define STR_LATITUDE_ABRV "Lat"      // Latitude
#define STR_LONGITUDE_ABRV "Long"    // Longitude
#define STR_ALTITUDE_ABRV "Alt"      // Altitude
#define STR_GNSSON "On"              // When hardware has power
#define STR_GNSSOFF "Off"            // When hardware does not have power
#define STR_GNSSOFFINAPP "Off (App)" // When GNSS hardware is powered off by a connected app (rather than a hardware switch)
#define STR_GNSSERROR "Fallito"      // State of GNSS hardware: not functioning correctly (no hardware installed?)
#define STR_GNSSNOFIX "No Fix"       // State of GNSS hardware: searching for position
#define STR_GNSSFIX "Fix"            // State of GNSS hardware: position known
#define STR_GNSSEXTINFO "GPS Extra"   // Name of applet which displays info derived from the GNSS position
#define STR_PLUSCODE "Plus code"           // Open Location Code, a.k.a. Plus Code
#define STR_MAIDENHEAD "Locator"         // Maidenhead locator, as used by amateur radio

#define STR_NEARBYREPEATERS "Repeater Vicini" // Title of applet. Shows names of repeaters which have a direct connection to
#define STR_NEARBYREPEATERS_ABRV "Vicini"     // Shorter version of STR_NEARBYREPEATERS, if screen is small

#define STR_NOISEFLOOR "Rumore di fondo"
#define STR_DBM_ABRV "dBm" // Unit for decibel meters
#define STR_MAX_ABRV "Max" // Maximum
#define STR_MIN_ABRV "Min" // Minimum

#define STR_GROUPCHANNEL "Canale" // MeshCore's Group Channel
#define STR_UNKNOWN "Sconosciuto"
#define STR_ME "Me" // Sender field shown for messages that we ourselves send

#define STR_COMPOSEMESSAGE "Scrivi Messaggio"        // When typing a message to send
#define STR_SELECTRECIPIENT "Seleziona Destinatario" // Choose destination for message

#define STR_WIFIINFO "Wi-Fi"               // Title of WiFi Info applet
#define STR_WIFISSID "SSID"                // Name of WiFi network
#define STR_WIFIIP "IP"                    // Local IP address of our device
#define STR_WIFICONNECTED "Connesso"       // State of WiFi: connected
#define STR_WIFIDISCONNECTED "Disconnesso" // State of Wifi: not connected
#define STR_WIFIDISABLED "Disattivato"     // State of WiFi: hardware disabled by user

#define STR_CLOCK_UNSET "L'orologio non è impostato" // Displayed on fullscreen clock applet when time is unknown

#define STR_APPLET_CONTACTMSG "Msg Contatti"           // Applet menu label. Displays messages from contacts
#define STR_APPLET_CHANNELMSG "Msg Canale"             // Applet menu label. Displays messages from group channel
#define STR_APPLET_MESSAGES "Messaggi"                 // Applet menu label. Displays all messages
#define STR_APPLET_ADVERTS "Adverts"                   // Applet menu label. Displays list of adverts received via mesh
#define STR_APPLET_NEARBY "Vicini"                     // Applet menu label. Displays list of nearby repeaters
#define STR_APPLET_PATHPLOT "Mappa Percorsi"           // Applet menu label. Displays path of received packet on a map
#define STR_APPLET_GPSINFO "Info GPS"                  // Applet menu label. Display info about GNSS hardware
#define STR_APPLET_GPSEXTINFO "GPS Extra"           // Applet menu label. Display info derived from the GNSS position
#define STR_APPLET_NOISEFLOOR "Rumore di Fondo"        // Applet menu label. Displays info about noise floor level
#define STR_APPLET_SENDERLOCATION "Posizione Mittente" // Applet menu label. Displays position of message sender
#define STR_APPLET_BATTERYPERCENT "Batteria"           // Applet menu label. Displays SOC of battery
#define STR_APPLET_WIFIINFO "Info Wi-Fi"               // Applet menu label. Displays info about WiFi
#define STR_APPLET_CLOCK "Orologio"                    // Applet menu label. Displays current time