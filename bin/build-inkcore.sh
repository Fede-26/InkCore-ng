#!/bin/bash

# =================
# Define parameters
# =================

# Define version
version=1.17.1

# Define devices
E213=("Heltec_E213_companion_radio_ble" "E213" "ESP32")
E290=("Heltec_E290_companion_ble" "E290" "ESP32")
WP=("Heltec_Wireless_Paper_companion_radio_ble" "WirelessPaper")
T3S3=("LilyGo_T3S3_epaper_companion_radio_ble" "T3S3")
TEcho=("LilyGo_T-Echo_companion_radio_ble" "TEcho")
MeshPocket=("Mesh_pocket_companion_radio_ble" "MeshPocket")
M1=("ThinkNode_M1_companion_radio_ble" "ThinkNodeM1")
M5=("ThinkNode_M5_companion_radio_ble" "ThinkNodeM5")
L1=("WioTrackerL1_EInk_companion_radio_ble" "TrackerL1")

ESP32_devices=(E213[@] E290[@] WP[@] T3S3[@] M5[@])
NRF52_devices=(TEcho[@] MeshPocket[@] M1[@] L1[@])

# Define languages
English=("English" "")
German=("Deutsch" "de_")
Esperanto=("Esperanto" "eo_")
Italian=("Italian" "it_")

Languages=(English[@] German[@] Esperanto[@] Italian[@])


# =============================================================
# Functions to run a command for each language and / or device
# =============================================================

# Run command for each ESP32 device, for each language
do_for_esp32() {
    for device in "${ESP32_devices[@]}"
    do
        dev_vals=("${!device}")
        dev_env=${dev_vals[0]}
        dev_label=${dev_vals[1]}
        for language in "${Languages[@]}"
        do
            lang_vals=("${!language}")
            lang_name=${lang_vals[0]}
            lang_prefix=${lang_vals[1]}
            eval $*
        done
    done
}

# Run command for each NRF52 device, for each language
do_for_nrf52() {
    for device in "${NRF52_devices[@]}"
    do
        dev_vals=("${!device}")
        dev_env=${dev_vals[0]}
        dev_label=${dev_vals[1]}
        for language in "${Languages[@]}"
        do
            lang_vals=("${!language}")
            lang_name=${lang_vals[0]}
            lang_prefix=${lang_vals[1]}
            eval $*
        done
    done
}

# Run command for each language
do_for_lang() {
    for language in "${Languages[@]}"
    do
        lang_vals=("${!language}")
        lang_name=${lang_vals[0]}
        lang_prefix=${lang_vals[1]}
        eval $*
    done  
}

# =====
# Build
# =====

do_for_esp32 'platformio run -e ${lang_prefix}${dev_env}'
do_for_esp32 'platformio run -t mergebin -e ${lang_prefix}${dev_env}'

do_for_nrf52 'platformio run -e ${lang_prefix}${dev_env}'
do_for_nrf52 'platformio run -t create_uf2 -e ${lang_prefix}${dev_env}'

# ===================
# Setup Output Folder
# ===================

touch release
rm -rf release
mkdir release

mkdir release/generic
mkdir release/patcher

do_for_lang 'mkdir release/generic/${lang_name}'
do_for_lang 'mkdir release/patcher/${lang_name}'

# ======================
# Grab compiled firmware
# ======================

# Generic files
do_for_esp32 'cp .pio/build/${lang_prefix}${dev_env}/firmware.bin release/generic/${lang_name}/InkCore-v${version}-${dev_label}.bin' # ESP32
do_for_esp32 'cp .pio/build/${lang_prefix}${dev_env}/firmware-merged.bin release/generic/${lang_name}/InkCore-v${version}-${dev_label}-merged.bin' #ESP32 (with erase)
do_for_nrf52 'cp .pio/build/${lang_prefix}${dev_env}/firmware.uf2 release/generic/${lang_name}/InkCore-v${version}-${dev_label}.uf2' # NRF52

# Resources for the patcher
do_for_esp32 'cp .pio/build/${lang_prefix}${dev_env}/firmware.bin release/patcher/${lang_name}/InkCore-v${version}-${dev_label}.bin' # ESP32
do_for_esp32 'cp .pio/build/${lang_prefix}${dev_env}/firmware-merged.bin release/patcher/${lang_name}/InkCore-v${version}-${dev_label}-merged.bin' #ESP32 (with erase)
do_for_nrf52 'cp .pio/build/${lang_prefix}${dev_env}/firmware.elf release/patcher/${lang_name}/InkCore-v${version}-${dev_label}.elf' # NRF52

