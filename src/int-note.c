//> .\avrdude.exe -c arduino -p m8 -P COM15 -b 38400 -U flash:w:firmware.hex
//> buad rate: 38400
//> port     : COM15

// -------------------------------

// Seting-up PWM for the servo
// For fast PWM mode
// WGM00 -> 1
// WGM01 -> 1

// For servo motor we want 40Hz 1ms to 2ms pulses
// the duty cycle is 0.04% to0.08%

// Prescaller    = f_clk / (256 * F_oc1A) = 781.25 => 1024
// actual f_oc1A = 30.52Hz       // We need more resolotion

// We can use the 16 bit timer.
// Non-inverting, ICR1 fast PWM
// 


// This Project contains a gate controled by a motor (servo) that open when the sennsor detect car (or any object)
// -> servo signal 25 ms and pulse width from 1ms to 2ms
// -> We will use a photo-transistor and IR-LED as a sensor.  BPX 38 || 50 mA

// Atmega8 timers.
// We have 3 timers:
// - timer0, timer2    8  bits.
// - timer1            16 bits.

//> TCCRx   use to set up the clock source.
//> TCNTx   the actual counter value.
//          The counter counts upwords and overflows to zero.
//> TIFR    interruput flag rigester.
//         - bit0    TOV0    Set when Timer0 overflows
//         - bit2    TOV1    Set when Timer1 overflows
//         - bit7    OCF2    Set when a compare match occurs between TCNT2 and OCR2.

// Normal Mode -> the timer counts from 0 to max value.  || here we are waiting for overflow.
// When Over flow it sets TOVx and it can triger an interrupt optionally.
// TCCR0 = 0x00;  // Normal mode      :>  bit0 to bit2 are for sellecting the Prescallser.
// TCCR0 |= 0x03;                     // select the Prescaller.
// TCNT0 = 0;                         // Start from 0
// while (!(TIFR & (1 << TOV0)));     // Wait until overflow occurs
// TIFR  |=  (1 << TOV0);             // Clear overflow flag
// TIMSK |=  (1 << TOIE0);            // Enable Timer0 overflow interrupt
// sei();                             // Enable global interrupts
// ISR(TIMER0_OVF_vect) {}            // ISR mask.

// CTC Mode  -> Clear Timer on Compare Match
// it counts to predefiner value then resets.
// No manual timer reset.
// On TCCRx, set WGM01 = 1, WGM00 = 0 to select CTC mode.
// OCR0 = 250;                        // Example value
// TCCR0 |= (1 << CS02);              // Prescaler = 256
// while (!(TIFR & (1 << OCF0)));     // Wait for match
// TIFR |= (1 << OCF0);               // Clear flag
// TIMSK |= (1 << OCIE0);             // Enable compare interrupt
// sei();                             // global interrupt.
// ISR(TIMER0_COMP_vect) {}           // handel the interrupt
// f_timer = f_CPU / prescaler
// T = (OCR0 + 1) / f_timer




// ADC pre-scaler => 64




// INT0 
// tiemr0 - CTC mode 
// timer1 - fast PWM mode
// ADC