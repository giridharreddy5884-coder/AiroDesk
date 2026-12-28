# AiroDesk
A clock on the desk, which displays temperature, humidity, time, etc...

## FEATURES
* displays time and works as a clock
* shows teperature and humidity
* shows air quality, estimated CO2 and TVOC
* one button is used to turn off the screen and turn the page
* shows rough battery level

## PARTS
* Seeed XIAO ESP32-C3 with antenna
* 0.96" I2C OLED
* ENS160 + AHT21 sensor module
* Push button and slide switch
* 2 × 220 kΩ resistors, 1 × 100 nF capacitor
* JST PH 2-pin connector and 2-pin header
* 3.7 V protected LiPo (603450)
* 4 × M2 × 20 mm screws

## HOW TO BUILD IT ?
* download the gerber zip and order the PCB from any PCB making company like JLCPCB
* assemble the components by soldering them
* upload the firmware into the ESP 32 C3
* Print the top case and back lid in PLA and assemble them using screws

## FIRMWARE SETUP 
* Install the esp32 board package and select XIAO_ESP32C3.
* Install Adafruit SSD1306, Adafruit GFX and Adafruit AHTX0.
* Add your Wi-Fi name and password, then upload.

## NOTES
* The eco2 is an approximate value and is not precise
* check the polarity of battery before connecting

## REVIEWER NOTE 
* I have forgotten to do frequent commits as this is new to me so these lapse recordings are the proof that I did this on my own
1.https://lapse.hackclub.com/timelapse/keyVW1nqNOJ3
2.https://lapse.hackclub.com/timelapse/twuL1bPlwOuK
3.https://lapse.hackclub.com/timelapse/mZXDKIVqe57M
4.https://lapse.hackclub.com/timelapse/8a9TSArIoEQ8
5.https://lapse.hackclub.com/timelapse/JKENsDzihK87
6.https://lapse.hackclub.com/timelapse/pAbdLRzSJ31K
