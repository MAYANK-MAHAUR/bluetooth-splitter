<div align="center">

**HIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIII!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!**

![Bluetooth Splitter PCB](<photos/Screenshot 2026-12-20 223847.png>)

</div>

# bluetooth-splitter

Okay so first question should be why i wanted to make this or how i got this idea let me answer.... So for wired earphones there is always a splitter so with one phone u can plug it in and listen in two wired earphones but there was nothing like that for bluetooth earphones!! So i wanted to fill that gap and built this(Would love to build and use this in real life)

one phone/laptop in, two separate earphones. pocket sizzed dual bt audio splitter i built it from scratch(pcb, case, firmware)


# Plan
The plan was simple: esp32 grabs audio over a2dp, splits it into two pcm5102a dacs and sends it out to two kcx_bt emitter. also there is a 0.96" oled with 4 buttons and a battery so its easy to use..


# Designing the PCB

I did the schematic and pcb in kicad. it took very long time ngl fried my brain

![Schematic](photos/Schematic.png)
![pcb layout](photos/pcblayout.png)
* wiring and solving drc errors took me ages
![pcb 3D](photos/pcb3d.png)

## Designing the Case 

made a 2 part case in onshape with m3 standoffs.

![closed case](<photos/Screenshot 2026-12-20 101909.png>)
![opened case](<photos/Screenshot 2026-12-20 164553.png>)


Here is my [Onshape Model](https://cad.onshape.com/documents/706ae986598f1b1af0d973d4/w/f82db2ffb539777013817328/e/a99b35e24c0587a8bbaa4c65?renderMode=0&uiState=6b2806bbffe9cc8ee200dd10)

## How to use

flip the side power switch (`SW5`) on pair your phone to `BT-Splitter V2`, and hit play. press `SEL` to open the oled menu, go to `Pair CH1` and `Pair CH2`, and pick both earbuds from the scan list so they play together on the home screen `UP`/`DOWN` skip tracks, `BACK` toggles play/pause, and `SEL` opens settings where you can change each bud's volume or tweak the sync/video delay if one side lags behind

# Off PCB wiring

almost everything sits right on the pcb - only the oled, libo, usb-c and power switch connect off-pcb.
![Off-PCB wiring 1](photos/offpcb-1.png)
![Off-PCB wiring 2](photos/offpcb-2.png)
![Off-PCB wiring 3](photos/offpcb-3.png)
![Off-PCB wiring 4](photos/offpcb-4.png)

## Firmware

Built a cleanly compiled firmware it handles delays between two channels and drives ui with each earphone settings ( using arduino ide)

## BOM

full parts list with prices and links in ['BOM.csv'](BOM.csv)

## BOM

full breakdown with designators and INR prices is in [`BOM.csv`](BOM.csv).

| Part | Qty | Link | Price (USD) |
| :--- | :---: | :--- | :---: |
| 30-Pin ESP32 Dev Board (CH9102X Type-C) | 1 | [Robu.in](https://robu.in/product/30pin-ch9102x-esp-32-wifibluetooth-development-board-with-type-c-usb-interface/) | $4.85 |
| GY-PCM5102A I2S DAC Module | 2 | [Robu.in](https://robu.in/product/gy-pcm5102-i2s-player-module/) | $5.82 |
| KCX_BT_EMITTER Bluetooth Audio TX Module | 2 | [GTech Audios](https://www.gtechaudios.com/index.php?route=product/product&product_id=159) | $6.71 |
| 0.96" SSD1306 I2C OLED (4-Pin White) | 1 | [Robu.in](https://robu.in/product/0-96-inch-i2c-iic-oled-lcd-module-4pin-with-vcc-gnd-white/) | $2.26 |
| 3.7V 2000mAh 1S LiPo Battery (103450 JST) | 1 | [Robu.in](https://robu.in/product/nova-103450-2000mah-3-7v-lipo-battery-pack/) | $3.56 |
| MH-CD42 5V 2A LiPo Charger & Boost | 1 | [iFuture Tech](https://ifuturetech.org/product/mh-cd42-lithium-battery-charge-discharge-protection-module-5v-2a/) | $0.49 |
| USB Type-C Breakout Board | 1 | [Robu.in](https://robu.in/product/usb-type-c-breakout-board-downstream-connection/) | $1.07 |
| 100uF 25V Electrolytic Capacitor | 2 | [Robu.in](https://robu.in/product/100uf-25v-electrolytic-capacitor-pack-of-10/) | $0.09 |
| 100nF 50V Ceramic Disc Capacitor | 3 | [Robu.in](https://robu.in/product/100nf-50v-disc-capacitor/) | $0.03 |
| 3mm Red DIP LED | 2 | [Robu.in](https://robu.in/product/3mm-red-dip-led-pack-of-50/) | $0.02 |
| 4.7k Ohm 1/4W Resistor | 4 | [Robu.in](https://robu.in/product/4-7k-ohm-0-25w-metal-film-resistor-pack-of-100/) | $0.01 |
| 330 Ohm 1/4W Resistor | 2 | [Robu.in](https://robu.in/product/330-ohm-0-25w-metal-film-resistor-pack-of-100/) | $0.01 |
| 10k Ohm 1/4W Resistor | 4 | [Robu.in](https://robu.in/product/10k-ohm-0-25w-metal-film-resistor-pack-of-100/) | $0.01 |
| 100k Ohm 1/4W Resistor | 2 | [Robu.in](https://robu.in/product/100k-ohm-0-25w-metal-film-resistor-pack-of-100/) | $0.01 |
| 6x6x5mm Tactile Push Button (Pack of 10) | 1 | [Robu.in](https://robu.in/product/6x6x5-tactile-push-button-switch/) | $0.21 |
| SS-12D00 3-Pin SPDT Slide Switch | 1 | [Robu.in](https://robu.in/product/1-month-warranty-255/) | $0.02 |
| 2.54mm 1x40 Female Pin Header Strip | 3 | [Robu.in](https://robu.in/product/2-54mm-1x40-pin-female-single-row-header-strip-pack-of-10/) | $0.39 |
| 2.54mm 1x40 Male Pin Header Strip | 1 | [Robu.in](https://robu.in/product/2-54mm-1x40-pin-male-single-row-straight-long-header-strip-pack-of-3/) | $0.15 |
| 10cm F-F DuPont Jumper Wires (40 Pcs) | 1 | [Robu.in](https://robu.in/product/10cm-female-female-breadboard-jumper-dupont-2-54mm-1p-1p-cable-40-pcs/) | $0.51 |
| M3x8mm Nylon Screws (Pack of 50) | 1 | [Robu.in](https://robu.in/product/m38mm-nylon-screw-50-pcs/) | $0.76 |
| JST PH 2.0mm 2-Pin Vertical Header | 1 | - | $TBD |
| Custom 2-Layer PCB (5 Pcs, incl. GST/shipping) | 1 | [WHYPCB](https://www.whypcb.com/) | $16.24 |
| 3D-Printed 2-Part Case (PLA) | 1 | [Robu 3D Print](https://robu.in/product/3d-printing-service1/) | $TBD |
| Store Shipping (GTech + iFuture) | 1 | - | $TBD |
| **Total (excl. TBD)** | | | **$43.22** |

## What i learnt

way too much about hardware stuff initially i was more into software. learned onshape kicad!!

Thanks!