**HIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIIII!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!**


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


# Off PCB wiring

almost everything sits right on the pcb - only the oled, libo, usb-c and power switch connect off-pcb.

## Firmware

Built a cleanly compiled firmware it handles delays between two channels and drives ui with each earphone settings ( using arduino ide)

## BOM

full parts list with prices and links in ['BOM.csv'](BOM.csv)

## What i learnt

way too much about hardware stuff initially i was more into software. learned onshape kicad!!

Thanks!