// util.c
#include <avr/io.h>
#include <string.h>
#include <util/delay.h>
#include <avr/interrupt.h>


void init_timer1()
{
    // set OC1A as an output which is on pin PB1
    DDRB   |= 1 << PB1;

    TCCR1A = (0 << COM1A0) |     // COM1 >> 0010 >> Non-inverting PWM
             (1 << COM1A1) |
             (0 << WGM10 ) |     // WGM1 >> 0010 >> ICR1 fast PWM mode 
             (1 << WGM11 ) ;

    TCCR1B = (1 << WGM12 ) |     // Continue selecting ICR1 fast PWM mode
             (1 << WGM13 ) |
             (0 << CS10  ) |     // Prescaler: 1/8
             (1 << CS11  ) |
             (0 << CS12  ) ;

    // top value of the timer    // this will take 2500us so 40Hz
    ICR1   = 25000 - 1;          // minus one because of reset cycle.

    // Now we can set the pulse width in us.
    // OCR1A  = 1000;               // 1.0ms
    // but we have gradient now.
}



void init_uart() 
{
    // uart asynchronus 8N1
    // if boud_rate 2400 then UBRR = 207
    UBRRL = 207;                  // f_clk / (16 * baud-rate) -1
    UBRRH = 0;

    UCSRC = 0x86;                           // For 8N1 we get 10000110 which is 0x86
    UCSRB = 0x18;                           // Almost always  
    
    UCSRB |= (1 << RXCIE);
}



void send_byte(unsigned char byte)
{
    while (((UCSRA & (1<<UDRE)) == 0));   // wait until UDR is empty
    UDR = byte;                           // send byte.
}


void send_string(const char* str)
{
    uint8_t str_len = strlen(str);
    for (uint8_t i = 0; i < str_len; i++)
    {
        send_byte(str[i]);
    }
}


void send_int(int value)
{
    char thousans = value / 1000;
    value %= 1000;

    char handreds = value / 100;
    value %= 100;

    char tens = value / 10;
    value %= 10;

    if (thousans > 0) {
        send_byte(thousans + '0');
        send_byte(handreds + '0');
        send_byte(tens + '0');
        send_byte(value + '0');
    } 
    else if (handreds > 0) {
        send_byte(handreds + '0');
        send_byte(tens + '0');
        send_byte(value + '0');
    } 
    else if (tens > 0) {
        send_byte(tens + '0');
        send_byte(value + '0');
    } 
    else {
        send_byte(value + '0');
    }
}



void init_pin_interrupt()
{
    // enable the pin intterupt on INT0 and INT1
    GICR   |= (1 << INT0) | (1 << INT1);
    MCUCR  |= (1 << ISC01) | (1 << ISC11);      // on falling edge
}


void turn_speaker_on()
{
    DDRB |= (1 << PB3); 

    TCCR2 =  (1 << WGM21) | (1 << COM20); // CTC and OCR
    TCCR2 |= (1 << CS21);                 // pre-scaller = 8

    // TIMSK |= (1 << TOIE2);                // Enable Timer0 overflow interrupt.
}



void init_adc()
{
    // DDRC &= ~(1 << PC0);  // it's done already.

    ADMUX   = 0x00;      // ADC0, r-just, AREF
    ADCSRA  = 0xC7;      // 0b11000111
}


void delay_for(int time_ms)
{
    for (int i = 0; i < time_ms; i++)
        _delay_ms(1);
}



void ClearDisplay(void);

void epulse(void)
{
    PORTB |=  (1 << LCD_E);
    _delay_ms(1);
    PORTB &= ~(1 << LCD_E);
    _delay_ms(1);
}

void SendChar(char D)
{
    uint8_t portc;

    // High nibble
    portc = PORTC & ~((1<<LCD_D4)|(1<<LCD_D5)|(1<<LCD_D6)|(1<<LCD_D7));
    if ((uint8_t)D & 0x80) portc |= (1 << LCD_D7);
    if ((uint8_t)D & 0x40) portc |= (1 << LCD_D6);
    if ((uint8_t)D & 0x20) portc |= (1 << LCD_D5);
    if ((uint8_t)D & 0x10) portc |= (1 << LCD_D4);
    PORTC = portc;
    epulse();

    // Low nibble
    portc = PORTC & ~((1<<LCD_D4)|(1<<LCD_D5)|(1<<LCD_D6)|(1<<LCD_D7));
    if ((uint8_t)D & 0x08) portc |= (1 << LCD_D7);
    if ((uint8_t)D & 0x04) portc |= (1 << LCD_D6);
    if ((uint8_t)D & 0x02) portc |= (1 << LCD_D5);
    if ((uint8_t)D & 0x01) portc |= (1 << LCD_D4);
    PORTC = portc;
    epulse();
}

void ResetLCD(void)
{
    
    PORTC &= ~(1 << LCD_RS);
    PORTB &= ~(1 << LCD_E);

    PORTC = (PORTC & ~((1<<LCD_D4)|(1<<LCD_D5)|(1<<LCD_D6)|(1<<LCD_D7)))
           | (1<<LCD_D5) | (1<<LCD_D4);
    epulse(); _delay_ms(1);
    epulse(); _delay_ms(1);
    epulse(); _delay_ms(1);

    PORTC = (PORTC & ~((1<<LCD_D4)|(1<<LCD_D5)|(1<<LCD_D6)|(1<<LCD_D7)))
           | (1<<LCD_D5);
    epulse();
    _delay_us(1);
}

void InitLCD(void)
{
    DDRB |=  (1 << LCD_E);
    DDRC |=  (1<<LCD_D4)|(1<<LCD_D5)|(1<<LCD_D6)|(1<<LCD_D7)|(1<<LCD_RS);

    _delay_ms(5);
    ResetLCD();

    PORTC &= ~(1 << LCD_RS);

    SendChar(0x28);  _delay_us(50);
    SendChar(0x0C);  _delay_us(50);
    SendChar(0x06);  _delay_us(50);
    ClearDisplay();
}

void ClearDisplay(void)
{
    PORTC &= ~(1 << LCD_RS);
    SendChar(0x01);
    _delay_ms(2);
}

void DisplayText(const char *string, uint8_t LineNo)
{
    PORTC &= ~(1 << LCD_RS);
    SendChar(LineNo == 1 ? 0x80 : 0xC0);
    PORTC |= (1 << LCD_RS);

    uint8_t len = strlen(string);
    for (uint8_t i = 0; i < len; i++)
        SendChar(string[i]);
}

void TestLCD(void)
{
    InitLCD();
    DisplayText("Gate System", 1);
    DisplayText("Ready", 2);
}


void set_servo(bool open)
{
    static uint16_t current = 1000;   // keep track of last position
    uint16_t target;

    if (open) {
        target = 2000;   // open position
    } else {
        target = 1000;   // closed position
    }

    if (current < target) {
        // sweep forward
        for (uint16_t pos = current; pos <= target; pos += 5) {
            OCR1A = pos;
            _delay_ms(1);
        }
    } else {
        // sweep backward
        for (uint16_t pos = current; pos >= target; pos -= 5) {
            OCR1A = pos;
            _delay_ms(1);
        }
    }

    current = target;
}
