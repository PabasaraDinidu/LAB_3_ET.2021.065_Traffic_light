#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

volatile uint8_t emergencyFlag = 0;
volatile uint8_t pedestrianFlag = 0;
volatile uint8_t maintenanceFlag = 0;

// LED OFF function
void allLEDsOff()
{
    PORTD &= ~((1 << PD4) | (1 << PD5) | (1 << PD6) | (1 << PD7));
    PORTB &= ~(1 << PB1);
}

// Normal road red phase
void roadRedPhase()
{
    allLEDsOff();

    PORTD |= (1 << PD4);   // Road Red ON
    PORTB |= (1 << PB1);   // Pedestrian Green ON

    _delay_ms(5000);
}

// Normal road green phase
void roadGreenPhase()
{
    allLEDsOff();

    PORTD |= (1 << PD6);   // Road Green ON
    PORTD |= (1 << PD7);   // Pedestrian Red ON

    _delay_ms(5000);
}

// Emergency mode
void emergencyMode()
{
    allLEDsOff();

    PORTD |= (1 << PD6);   // Road Green ON
    PORTD |= (1 << PD7);   // Pedestrian Red ON

    _delay_ms(10000);
}

// Pedestrian crossing mode
void pedestrianMode()
{
    // Yellow ON with current signal
    PORTD |= (1 << PD5);   // Road Yellow ON
    _delay_ms(5000);

    allLEDsOff();

    PORTD |= (1 << PD4);   // Road Red ON
    PORTB |= (1 << PB1);   // Pedestrian Green ON

    _delay_ms(10000);
}

// Maintenance mode
void maintenanceMode()
{
    allLEDsOff();

    for (int i = 0; i < 10; i++)
    {
        PORTD ^= (1 << PD5);   // Blink Yellow LED
        _delay_ms(500);
    }

    PORTD &= ~(1 << PD5);
}

// INT0 ISR - Emergency
ISR(INT0_vect)
{
    emergencyFlag = 1;
}

// INT1 ISR - Pedestrian
ISR(INT1_vect)
{
    pedestrianFlag = 1;
}

// Pin change ISR - Maintenance
ISR(PCINT0_vect)
{
    if (!(PINB & (1 << PB0)))
    {
        maintenanceFlag = 1;
    }
}

int main(void)
{
    // LED pins as output
    DDRD |= (1 << PD4) | (1 << PD5) | (1 << PD6) | (1 << PD7);
    DDRB |= (1 << PB1);

    // Button pins as input
    DDRD &= ~((1 << PD2) | (1 << PD3));
    DDRB &= ~(1 << PB0);

    // Enable internal pull-up resistors
    PORTD |= (1 << PD2) | (1 << PD3);
    PORTB |= (1 << PB0);

    // INT0 and INT1 falling edge configuration
    EICRA |= (1 << ISC01);
    EICRA &= ~(1 << ISC00);

    EICRA |= (1 << ISC11);
    EICRA &= ~(1 << ISC10);

    // Enable INT0 and INT1
    EIMSK |= (1 << INT0) | (1 << INT1);

    // Enable pin change interrupt for PB0
    PCICR |= (1 << PCIE0);
    PCMSK0 |= (1 << PCINT0);

    // Enable global interrupts
    sei();

    while (1)
    {
        if (emergencyFlag)
        {
            emergencyFlag = 0;
            emergencyMode();
        }
        else if (pedestrianFlag)
        {
            pedestrianFlag = 0;
            pedestrianMode();
        }
        else if (maintenanceFlag)
        {
            maintenanceFlag = 0;
            maintenanceMode();
        }
        else
        {
            roadRedPhase();
            roadGreenPhase();
        }
    }
}