# Smart Blind Stick (ATmega32)

An ultrasonic smart cane for blind and visually impaired users: an ATmega32
measures the distance to the nearest obstacle with an HC-SR04 sensor and drives
a buzzer that beeps faster, with a longer beep, the closer the obstacle gets.

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Language: C](https://img.shields.io/badge/language-C-blue.svg)](#)

![Smart blind stick in use](images/blind-stick-in-use.jpg)

*The prototype mounted on a white cane: buzzer near the handle, ATmega32 board
in the middle, HC-SR04 sensor at the tip.*

---

## How it works

A white cane only tells the user that something is there after the cane has
already touched it. This project adds an early warning: the HC-SR04 fires a
40 kHz ultrasonic burst forward, the ATmega32 measures how long the echo takes
to come back, and converts that time into a distance in centimetres. The
distance is then sorted into one of three proximity zones, and each zone has
its own beep pattern. The closer the obstacle, the longer the beep and the
shorter the silence between beeps, so the user hears the distance instead of
reading a number.

Everything is one bare ATmega32 running a single `while(1)` loop: trigger the
sensor, measure the echo with Timer1, decide the zone, beep, repeat.

## Hardware

| Component | Part | Role |
| --- | --- | --- |
| Microcontroller | ATmega32 (40-pin DIP) | Runs the firmware, measures the echo |
| Ultrasonic sensor | HC-SR04 | Sends the 40 kHz burst, returns the echo pulse |
| Buzzer | Passive buzzer | 2 kHz audible feedback (driven in software) |
| Programmer | USBasp + ProgISP | Flashes the compiled `.hex` over ISP |
| Breadboard | Half-size breadboard, taped to the cane | Carries the circuit |
| Frame | White cane | The mechanical base of the prototype |
| Power | 5 V (USB power bank during use, USBasp while flashing) | Single 5 V rail |

## Pinout

| ATmega32 pin | DIP pin # | Connected to | Function |
| --- | --- | --- | --- |
| PD0 | 14 | HC-SR04 TRIG | Output: 10 us trigger pulse |
| PD1 | 15 | HC-SR04 ECHO | Input: echo pulse, measured with Timer1 |
| PD2 | 16 | Passive buzzer (+) | Output: software-generated 2 kHz tone |
| VCC | 10 | 5 V rail | Supply |
| GND | 11, 31 | Common ground | Ground |
| PB5 / PB6 / PB7 | 6 / 7 / 8 | USBasp MOSI / MISO / SCK | ISP programming |
| RESET | 9 | USBasp RST | ISP programming |

The full wiring reference, including the USBasp header and power notes, is in
[docs/wiring.md](docs/wiring.md).

## Proximity zones

| Distance | Meaning | Beep | Gap after the beep |
| --- | --- | --- | --- |
| more than 100 cm, or no echo | Path is clear | silent | - |
| 51 - 100 cm | Obstacle ahead, keep going | 50 ms | 500 ms |
| 21 - 50 cm | Obstacle close, slow down | 50 ms | 200 ms |
| 1 - 20 cm | Obstacle very close, stop | 100 ms | 50 ms |

A reading of `0` means the echo never came back inside the 30 ms timeout, which
is treated as "nothing in range" rather than "obstacle at zero".

## Core of the code

The whole measurement is these lines, from [`src/main.c`](src/main.c):

```c
/* Timer1: 1 tick = 1 us at 1 MHz, prescaler = 1 */
TCCR1A = 0;
TCCR1B = (1 << CS10);

/* Wait for Echo to become HIGH, then measure how long it stays HIGH */
while (!(PIND & (1 << ECHO)))
{
    if (TCNT1 >= 30000) { TCCR1B = 0; return 0; }   /* timeout, 30 ms */
}

TCNT1 = 0;

while (PIND & (1 << ECHO))
{
    if (TCNT1 >= 30000) { TCCR1B = 0; return 0; }   /* timeout, 30 ms */
}

/* Distance in cm = echo duration in us / 58 */
return TCNT1 / 58;
```

Why `/ 58`: sound travels about 343 m/s, so the round trip of one centimetre
takes roughly 58 us. At `F_CPU = 1 MHz` with prescaler 1, one Timer1 tick is
exactly 1 us, so the tick count divided by 58 is the distance in centimetres.
The 30000-tick timeout caps the measurable range at about 5 metres, which is
far more than the HC-SR04 can hear anyway.

The 2 kHz tone comes from toggling PD2 every 250 us (500 us period):

```c
for (i = 0; i < duration_ms * 2; i++)
{
    PORTD |=  (1 << BUZZER);  _delay_us(250);
    PORTD &= ~(1 << BUZZER);  _delay_us(250);
}
```

## Repository structure

```
Smart-Blind-Stick-ATmega32/
├── README.md
├── LICENSE
├── .gitignore
├── src/
│   └── main.c                 # firmware source
├── hex/
│   └── Ultrasonic_Buzzer.hex  # prebuilt hex, ready to flash
├── images/
│   ├── blind-stick-in-use.jpg
│   └── breadboard-wiring.jpg
└── docs/
    └── wiring.md              # pin-by-pin wiring reference
```

## Build and flash

### 1. Build with avr-gcc (optional, the hex is already included)

```bash
avr-gcc -mmcu=atmega32 -Os -std=gnu99 -Wall -o build/main.elf src/main.c
avr-objcopy -O ihex -R .eeprom build/main.elf build/main.hex
```

`F_CPU` is defined at the top of `src/main.c` as `1000000UL`, so it is not
passed on the command line. If you change the clock, change it there as well.

### 2. Flash with USBasp and ProgISP (Windows)

1. Connect the USBasp to the PC and to the ATmega32 ISP header (see
   [docs/wiring.md](docs/wiring.md)).
2. Open ProgISP, choose **ATmega32** as the chip.
3. Load `hex/Ultrasonic_Buzzer.hex` with **Load Flash**.
4. Press **Auto Prog** (or **Write Flash**).
5. Disconnect the programmer and power the board from the 5 V supply.

### Fuses

The firmware is compiled for **1 MHz**, which is the ATmega32 factory default
(internal RC oscillator, 1 MHz). A fresh chip needs **no fuse change**. Only if
you move to an external crystal do you have to change the `CKSEL` fuses and
update `F_CPU` to match, or every timing in the code (including the echo
measurement and the 2 kHz tone) will be wrong by the same factor.

## Status

Working prototype, built as a university microcontroller course project.

- The circuit is assembled on a breadboard taped to a white cane, with the
  buzzer near the handle and the sensor at the tip (see the photos above and
  in `images/`).
- The `.hex` in `hex/` is the compiled build of `src/main.c` that was flashed
  to the ATmega32 with USBasp + ProgISP.
- No calibrated measurements were taken; the zone thresholds are the ones the
  prototype was tuned to by hand.

## Future work

- Average several readings to remove the occasional outlier echo.
- Replace the blocking `_delay_ms()` gaps with a Timer0/Timer2 based pattern so
  the sensor keeps measuring while the buzzer is waiting.
- Add a vibration motor for noisy streets and for users who prefer touch.
- Add a second sensor aimed lower, to catch steps and kerbs.
- Move from the breadboard to a soldered board or a custom PCB.
- Battery management: charge level and a low-battery beep.
- Optional: a sensitivity button to change the zone thresholds in the field.

## Author

**Mohamed Saied Ismail**
Higher Technological Institute, Department of Communications and Electronics
Engineering, 2026.


## Download the firmware

A prebuilt .hex is available in [Releases](../../releases). Flash it with ProgISP and USBasp, or build it yourself from src/main.c (see above).



## License

MIT, see [LICENSE](LICENSE).
