/*
 * Smart Blind Stick - ATmega32 firmware
 * -------------------------------------
 * Author : Mohamed Saied Ismail
 * MCU    : ATmega32 @ 1 MHz (internal RC oscillator, factory default fuses)
 * Sensor : HC-SR04 ultrasonic rangefinder
 * Output : passive buzzer on PD2 (2 kHz tone)
 *
 * Description: measures the distance to the nearest obstacle and beeps with a
 * shorter period (and a longer beep) as the obstacle gets closer, so the user
 * can judge distance by ear alone.
 *
 * Zones: 51-100 cm  -> short beep, long gap
 *        21-50  cm  -> short beep, medium gap
 *         1-20  cm  -> long beep, short gap
 *        >100 cm / no echo -> silent
 *
 * License: MIT (see LICENSE)
 */

#define F_CPU 1000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#define TRIG   PD0
#define ECHO   PD1
#define BUZZER PD2

/* Read distance from HC-SR04 in centimeters.
 * Returns 0 when no valid echo came back (timeout). */
uint16_t read_distance(void)
{
    uint16_t duration;

    /* Generate a 10 us trigger pulse */
    PORTD &= ~(1 << TRIG);
    _delay_us(2);

    PORTD |= (1 << TRIG);
    _delay_us(10);
    PORTD &= ~(1 << TRIG);

    /* Timer1: 1 tick = 1 us at 1 MHz, prescaler = 1 */
    TCCR1A = 0;
    TCCR1B = (1 << CS10);

    /* Wait for Echo to become HIGH */
    TCNT1 = 0;

    while (!(PIND & (1 << ECHO)))
    {
        if (TCNT1 >= 30000)
        {
            TCCR1B = 0;
            return 0;
        }
    }

    /* Measure Echo HIGH duration */
    TCNT1 = 0;

    while (PIND & (1 << ECHO))
    {
        if (TCNT1 >= 30000)
        {
            TCCR1B = 0;
            return 0;
        }
    }

    duration = TCNT1;
    TCCR1B = 0;

    /* Distance in cm = echo duration in us / 58 */
    return duration / 58;
}

/* Generate a 2 kHz tone for the passive buzzer.
 * 250 us high + 250 us low = 500 us period = 2 kHz. */
void buzzer_beep(uint16_t duration_ms)
{
    uint16_t i;
    uint16_t cycles = duration_ms * 2;

    for (i = 0; i < cycles; i++)
    {
        PORTD |= (1 << BUZZER);
        _delay_us(250);

        PORTD &= ~(1 << BUZZER);
        _delay_us(250);
    }
}

int main(void)
{
    uint16_t distance;

    /* PD0 and PD2 are outputs, PD1 is the echo input */
    DDRD |= (1 << TRIG) | (1 << BUZZER);
    DDRD &= ~(1 << ECHO);

    PORTD &= ~((1 << TRIG) | (1 << BUZZER));

    while (1)
    {
        distance = read_distance();

        if (distance == 0 || distance > 100)
        {
            /* No nearby obstacle */
            PORTD &= ~(1 << BUZZER);
            _delay_ms(100);
        }
        else if (distance > 50)
        {
            /* Obstacle between 51 and 100 cm */
            buzzer_beep(50);
            _delay_ms(500);
        }
        else if (distance > 20)
        {
            /* Obstacle between 21 and 50 cm */
            buzzer_beep(50);
            _delay_ms(200);
        }
        else
        {
            /* Obstacle between 1 and 20 cm */
            buzzer_beep(100);
            _delay_ms(50);
        }
    }
}
