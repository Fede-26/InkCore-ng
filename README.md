# InkCore-ng

This is a fork of [InkCore](https://codeberg.org/todd-herbert/InkCore), a MeshCore-based, BLE-companion firmware for small E-Ink devices. This fork exists to develop new features with the help of AI tools, under full human supervision of every change (see [AI Policy](#ai-policy) below).

<p float="left">
  <img src="docs/m1.png" width="30%" />
  <img src="docs/m5.png" width="30%" />
</p>

## Features
* Configurable selection of applets
* Emoji
* Font support for many languages https://fonts.google.com/noto/specimen/Noto+Sans/glyphs
* Display Rotation
* Periodic full-refresh (keeps E-Ink display clean)

## Supported Devices

As of v1.16.2:

* Elecrow ThinkNode M1
* Elecrow ThinkNode M5
* LilyGo T-Echo
* LilyGo T3S3 EPaper
* Heltec MeshPocket
* Heltec VisionMaster E290
* Heltec VisionMaster E213
* Heltec Wireless Paper
* Seeed Wio Tracker L1 EInk

## Installation

Download the *InkCore Customization Tool* to generate firmware for your device. Alternatively, use one of the ready-to-go generic firmware files.

### NRF52 Devices

Connect to computer, double press your device's reset button, then drag the `.uf2` file into the removable drive which appears.


### ESP32 Devices

Place the device into firmware download mode: 
* Connect to computer
* Hold the `BOOT` / `PRG` button
* Press and release the reset button
* Release the `BOOT` / `PRG` button

Then visit <a href="https://flasher.meshcore.io/">https://flasher.meshcore.io/</a>, select "Custom Firmware", and upload the `.bin` file.

## Planned Features
* DIY builds (ProMicro or T114 + WeAct)
* UI translation to other languages (PRs open!)
* Inverted "light-on-dark" color mode

## License
InkCore firmware components are released under the GNU General Public License v3.0. Different licenses may apply to some components / dependencies.

## AI Policy
This fork is developed with the help of AI tools, but every change is written and reviewed under human supervision — nothing is committed without review. Note that upstream InkCore has the opposite policy ("Strictly no AI tools used in the creation of InkCore"), which is why this work happens in a separate fork rather than being proposed back upstream.
