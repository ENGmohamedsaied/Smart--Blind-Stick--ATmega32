# Wiring reference

Everything runs from a single 5 V supply. The HC-SR04 echo output is 5 V,
which is the same logic level as the ATmega32 running at 5 V, so no level
shifter is needed.

Pin numbers below are for the **ATmega32 in a 40-pin DIP package**.

## ATmega32 <-> HC-SR04 ultrasonic sensor

| HC-SR04 pin | ATmega32 pin | DIP pin # | Function |
| --- | --- | --- | --- |
| VCC | VCC (5 V) | 10 | 5 V supply |
| GND | GND | 11 / 31 | Common ground |
| TRIG | PD0 | 14 | 10 us trigger pulse (output) |
| ECHO | PD1 | 15 | Echo pulse width, 1 us per tick (input) |

## ATmega32 <-> passive buzzer

| Buzzer pin | ATmega32 pin | DIP pin # | Function |
| --- | --- | --- | --- |
| + | PD2 | 16 | 2 kHz square wave (output) |
| - | GND | 11 / 31 | Common ground |

The firmware toggles PD2 in software, so a **passive** buzzer is required. A
passive buzzer needs a current-limiting resistor in series (220 R - 1 k) if
the buzzer has no built-in driver stage.

## ATmega32 <-> USBasp programmer (ISP)

| ATmega32 pin | DIP pin # | USBasp 10-pin header |
| --- | --- | --- |
| PB5 (MOSI) | 6 | pin 1 (MOSI) |
| VCC (target) | 10 | pin 2 (VCC) |
| RESET | 9 | pin 5 (RST) |
| PB7 (SCK) | 8 | pin 7 (SCK) |
| PB6 (MISO) | 7 | pin 9 (MISO) |
| GND | 11 / 31 | pin 4 / 6 / 8 / 10 (GND) |

> The USBasp header layout above is the standard one, but **check the labels
> printed on your own programmer before plugging it in**, because some clones
> print a different order. If the chip is not detected, a swapped MOSI/MISO
> pair is the usual reason.

## Power

| Rail | Source | Notes |
| --- | --- | --- |
| 5 V | USBasp VCC (while flashing) or a 5 V USB power bank (while running) | Keep the programmer and the battery supply on the same ground |
| GND | Common ground for ATmega32, HC-SR04, buzzer, programmer | All grounds must be tied together |

Do not power the board from the power bank while the USBasp is also feeding
5 V into the same rail unless the programmer is designed for it. Disconnect
the battery while flashing.
