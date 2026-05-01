/* main.c */

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdbool.h>
#include <stdio.h>

#define IR_SENSOR    PB0
#define SERVO        PB1    // OC1A used for fast PWM.
#define EMRGENCY_BZR PB3    // OCR2 in CTC mode.
#define LCD_E        PB7

#define DELAY_CTRL   PC0    // ADC0 reading analog voltage.
#define LCD_D4       PC1
#define LCD_D5       PC2
#define LCD_D6       PC3
#define LCD_D7       PC4
#define LCD_RS       PC5

#define EMRGENCY_BTN PD2    // INT0  handelling hardware interrupt.
#define EMRGENCY_LED PD4    // it's T0 but timer one never used

// Custom includes
#include <utils.c>


volatile uint8_t error_flag = 0;

int main()
{
    // IO
    DDRB   &= ~(1 << IR_SENSOR);
    DDRB   |=  (1 << EMRGENCY_BZR);   // timer speaker output.
    DDRD   &= ~(1 << EMRGENCY_BTN);   // Input INT0
    DDRD   |=  (1 << EMRGENCY_LED);

    DDRC   &= ~(1 << DELAY_CTRL);
    DDRC   |=  (1 << LCD_D4);
    DDRC   |=  (1 << LCD_D5);
    DDRC   |=  (1 << LCD_D6);
    DDRC   |=  (1 << LCD_D7);

    PORTD  |=  (1 << EMRGENCY_BTN);   // enable pull-ups for them.

    InitLCD();
    DisplayText("Embedded Systems", 1);
    DisplayText("    Project     ", 0);

    turn_speaker_on();
    for (int i = 0; i < 3; i++) {
        OCR2 = 50 + (50*i);
        _delay_ms(180);
    } TCCR2 = 0;             // turn it back off.

    // intilization
    init_timer1();
    init_uart();
    init_pin_interrupt();
    init_adc();
    sei();


    bool gate_state      = false;
    int counter          = 0;
    uint16_t open_delay  = 500;

    _delay_ms(1500);
    ClearDisplay();

    // infinite loop
    while (true)
    {
        bool pin_low = !(PINB & (1 << IR_SENSOR));


        if (!pin_low && gate_state) {
            delay_for(open_delay);
        }

        // updates
        if (pin_low && !gate_state) {
            set_servo(true);               // Open the gate.
            counter++;
            send_string("Open gate\n");    // user massage
            send_string("Delay: ");
            send_int(open_delay);
            send_string("ms\n");
            gate_state = true;
        } else if (!pin_low && gate_state) {
            set_servo(false);              // close the gate
            send_string("Close gate\n");   // user massage
            gate_state = false;
        }


        char display_buf1[16];
        snprintf(display_buf1, sizeof(display_buf1), "Count: %d", counter);
        DisplayText(display_buf1, 1);


        char display_buf0[16];
        snprintf(display_buf0, sizeof(display_buf0), "delay: %dms      ", open_delay);
        DisplayText(display_buf0, 0);

        ADCSRA |= (1 << ADSC);

        while (!(ADCSRA & (1 << ADIF)));
        ADCSRA |= (1 << ADIF);   // clear flag

        // To map the value from 0 to 5000ms
        open_delay = (ADC >= 1000) ? 5000 : ADC * 5;

        if (error_flag) {
            cli();
            turn_speaker_on();
            set_servo(false);

            // blink error LED.
            while (1)
            {
                PORTD ^= (1 << EMRGENCY_LED);
                send_string("error\n");

                for (int i = 0; i < 100; i++) 
                {
                    OCR2 = 100 + i;
                    _delay_ms(1);
                }
                for (int i = 100; i > 0; i--) 
                {
                    OCR2 = 100 + i;
                    _delay_ms(1);
                }
            }
        }
    }
}



ISR(INT0_vect)
{
    // error happens
    error_flag = 1;
}


ISR(USART_RXC_vect)
{
    char data = UDR;

    send_byte(data);   // echo or process
    if (data == 'O' || data == 'o') {
        set_servo(true);
        send_string("pened\n");
    }
    if (data == 'C' || data == 'c') {
        set_servo(false);
        send_string("losed\n");
    }
}

