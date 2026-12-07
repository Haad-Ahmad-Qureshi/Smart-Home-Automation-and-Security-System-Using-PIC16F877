/* Smart Home Automation and Security - PIC16F877A
 * MPLAB X / XC8, 20 MHz crystal, regulated 5 V
 * MQ-2 changed from analog AO/AN2 to digital DO on RC3 (pin 18).
 * MQ-2 module was tested as active LOW:
 *   RC3 = 1 (about 4.5 V): normal air
 *   RC3 = 0 (about 0 V): gas threshold detected
 * Other sensor pins and project functions remain unchanged.
 * UART is optional physically: pull RC7/pin 26 to +5V with 10k when unused.
 * Classroom demonstration, not a certified gas safety controller.
 */
#include <xc.h>
#include <string.h>

#define _XTAL_FREQ 20000000UL

#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config BOREN = ON
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF
#pragma config DEBUG = OFF

/* Adjust these after testing the real sensors. */
#define TEMP_ON 35
#define TEMP_OFF 32
#define LIGHT_ON_ADC 700
#define LIGHT_OFF_ADC 600
#define MOTION_TICKS 100 /* 100 x 50 ms = about 5 seconds */
#define CMD_SIZE 20

/* Port B output shadow: RB1=RS, RB2=E, RB3=green,
 * RB4=yellow, RB5=red. */
static unsigned char portb_out = 0;
static unsigned int temperature_c, raw_light;
static unsigned char dark_room, gas_alert, high_temp;
static unsigned char light_on, fan_on, lcd_page;
static unsigned char light_mode, fan_mode; /* 0 auto, 1 on, 2 off */

volatile unsigned char sample_due = 1, report_due = 1;
volatile unsigned char motion_ticks = 0;
volatile unsigned int intrusion_count = 0;
volatile unsigned char command_ready = 0, command_length = 0;
volatile unsigned char discard_line = 0;
volatile char command_buffer[CMD_SIZE];

/* Timer1: Fosc/4 = 5 MHz; 1:8 prescaler -> 625 kHz.
 * 50 ms requires 31250 counts. Preload 65536-31250=0x85EE. */
void __interrupt() ISR(void)
{
    static unsigned char ticks = 0, reports = 0;
    unsigned char c;

    if (PIE1bits.TMR1IE && PIR1bits.TMR1IF) {
        TMR1H = 0x85;
        TMR1L = 0xEE;
        PIR1bits.TMR1IF = 0;

        if (motion_ticks) motion_ticks--;

        if (++ticks >= 10) {
            ticks = 0;
            sample_due = 1;

            if (++reports >= 4) {
                reports = 0;
                report_due = 1;
            }
        }
    }

    if (INTCONbits.INTE && INTCONbits.INTF) {
        INTCONbits.INTF = 0;
        if (intrusion_count < 65535u) intrusion_count++;
        motion_ticks = MOTION_TICKS;
    }

    if (PIE1bits.RCIE && PIR1bits.RCIF) {
        if (RCSTAbits.OERR) {
            RCSTAbits.CREN = 0;
            RCSTAbits.CREN = 1;
            command_length = 0;
            discard_line = 1;
        }

        while (PIR1bits.RCIF) {
            if (RCSTAbits.FERR) {
                c = RCREG;
                command_length = 0;
                discard_line = 1;
                continue;
            }

            c = RCREG;

            if (c == '\r' || c == '\n') {
                if (!command_ready && !discard_line && command_length) {
                    command_buffer[command_length] = '\0';
                    command_ready = 1;
                }
                command_length = 0;
                discard_line = 0;
            } else if (command_ready || discard_line) {
                discard_line = 1;
            } else if (c == 8 || c == 127) {
                if (command_length) command_length--;
            } else if (c >= 32 && c <= 126 && command_length < CMD_SIZE-1) {
                if (c >= 'a' && c <= 'z') c -= 32;
                command_buffer[command_length++] = (char)c;
            } else {
                command_length = 0;
                discard_line = 1;
            }
        }
    }
}

/* LCD: RS=RB1, E=RB2, D4-D7=RD4-RD7, RW=GND. */
static void lcd_nibble(unsigned char n)
{
    PORTD = (unsigned char)((n & 0x0F) << 4);
    portb_out |= 0x04;
    PORTB = portb_out;
    __delay_us(4);
    portb_out &= 0xFB;
    PORTB = portb_out;
    __delay_us(60);
}

static void lcd_write(unsigned char rs, unsigned char v)
{
    if (rs) portb_out |= 0x02;
    else portb_out &= 0xFD;

    PORTB = portb_out;
    lcd_nibble(v >> 4);
    lcd_nibble(v);

    if (!rs && (v == 1 || v == 2)) __delay_ms(2);
}

static void lcd_cmd(unsigned char c) { lcd_write(0, c); }

static void lcd_text(const char *s)
{
    while (*s) lcd_write(1, (unsigned char)*s++);
}

static void lcd_uint(unsigned int n)
{
    char d[5];
    unsigned char i = 0;

    do {
        d[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n && i < 5);

    while (i) lcd_write(1, (unsigned char)d[--i]);
}

static void lcd_init(void)
{
    __delay_ms(40);
    lcd_nibble(3); __delay_ms(5);
    lcd_nibble(3); __delay_ms(2);
    lcd_nibble(3); __delay_ms(2);
    lcd_nibble(2);
    lcd_cmd(0x28); /* 4 bit, 2 lines */
    lcd_cmd(0x0C); /* display ON */
    lcd_cmd(0x06); /* increment cursor */
    lcd_cmd(0x01);
}

/* Hardware UART: 9600 baud at 20 MHz, BRGH=1. */
static void uart_init(void)
{
    SPBRG = 129;
    TXSTA = 0x24;
    RCSTA = 0x90;
}

static void uart_chr(char c)
{
    while (!PIR1bits.TXIF) { }
    TXREG = c;
}

static void uart_text(const char *s)
{
    while (*s) uart_chr(*s++);
}

static void uart_uint(unsigned int n)
{
    char d[5];
    unsigned char i = 0;

    do {
        d[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n && i < 5);

    while (i) uart_chr(d[--i]);
}

/* ADC: Fosc/32, right justified, Vref = VDD and VSS.
 * Only AN0 (LM35) and AN1 (LDR) are sampled. */
static unsigned int adc_read(unsigned char channel)
{
    ADCON0 = (ADCON0 & 0xC7) | ((channel & 7) << 3);
    __delay_us(50);
    ADCON0 |= 0x04;
    while (ADCON0 & 0x04) { }
    return ((unsigned int)ADRESH << 8) | ADRESL;
}

static void sample_sensors(void)
{
    unsigned int raw_temp = adc_read(0);

    raw_light = adc_read(1);

    /* MQ-2 digital output on RC3:
     * Active LOW: 0 = gas threshold detected, 1 = normal.
     * The module DO output measured about 4.5 V in normal air
     * and about 0 V when its gas threshold was crossed. */
    gas_alert = (PORTCbits.RC3 == 0) ? 1 : 0;

    temperature_c =
        (unsigned int)(((unsigned long)raw_temp * 500UL + 511UL) / 1023UL);

    if (raw_light >= LIGHT_ON_ADC) dark_room = 1;
    else if (raw_light <= LIGHT_OFF_ADC) dark_room = 0;

    if (temperature_c >= TEMP_ON) high_temp = 1;
    else if (temperature_c <= TEMP_OFF) high_temp = 0;
}

static void apply_outputs(void)
{
    unsigned char alarm = gas_alert || motion_ticks;

    light_on = light_mode ? (light_mode == 1) : dark_room;
    fan_on = fan_mode ? (fan_mode == 1) : high_temp;

    if (gas_alert) fan_on = 1;

    /* RC0 fan, RC1 lamp, RC2 buzzer. RC3 is configured as input.
     * USART uses RC6/RC7. */
    PORTC = (fan_on ? 0x01 : 0) |
            (light_on ? 0x02 : 0) |
            (alarm ? 0x04 : 0);

    portb_out &= 0xC7;
    if (alarm) portb_out |= 0x20;       /* red */
    if (high_temp) portb_out |= 0x10;   /* yellow */
    if (!alarm && !high_temp) portb_out |= 0x08; /* green */
    PORTB = portb_out;
}

static unsigned int get_intrusions(void)
{
    unsigned int n;

    INTCONbits.GIE = 0;
    n = intrusion_count;
    INTCONbits.GIE = 1;

    return n;
}

static void update_lcd(void)
{
    lcd_cmd(0x01);

    if (lcd_page == 0) {
        lcd_text("Temp:");
        lcd_uint(temperature_c);
        lcd_text("C Gas:");
        lcd_text(gas_alert ? "YES" : "NO");

        lcd_cmd(0xC0);
        lcd_text("Light:");
        lcd_text(light_on ? "ON" : "OFF");
        lcd_text(" F:");
        lcd_text(fan_on ? "ON" : "OFF");
    } else {
        lcd_text("Motion:");
        lcd_text(motion_ticks ? "DETECTED" : "CLEAR");

        lcd_cmd(0xC0);
        lcd_text("Intrusions:");
        lcd_uint(get_intrusions());
    }

    lcd_page ^= 1;
}

static void report_status(void)
{
    uart_text("Temp:");
    uart_uint(temperature_c);
    uart_text("C");

    uart_text(" | Motion:");
    uart_text(motion_ticks ? "Detected" : "Clear");

    uart_text(" | Gas:");
    uart_text(gas_alert ? "ALERT" : "Normal");

    uart_text(" | Light:");
    uart_text(light_on ? "ON" : "OFF");

    uart_text(" | Fan:");
    uart_text(fan_on ? "ON" : "OFF");

    uart_text(" | Intrusions:");
    uart_uint(get_intrusions());

    uart_text(" | LDR ADC:");
    uart_uint(raw_light);

    uart_text(" | MQ2 DO:");
    uart_text(gas_alert ? "LOW/GAS" : "HIGH/NORMAL");

    uart_text("\r\n");
}

static void execute_command(const char *cmd)
{
    if (!strcmp(cmd, "LIGHT ON")) light_mode = 1;
    else if (!strcmp(cmd, "LIGHT OFF")) light_mode = 2;
    else if (!strcmp(cmd, "LIGHT AUTO")) light_mode = 0;
    else if (!strcmp(cmd, "FAN ON")) fan_mode = 1;
    else if (!strcmp(cmd, "FAN OFF")) fan_mode = 2;
    else if (!strcmp(cmd, "FAN AUTO")) fan_mode = 0;
    else if (!strcmp(cmd, "AUTO")) {
        light_mode = 0;
        fan_mode = 0;
    } else if (!strcmp(cmd, "HELP")) {
        uart_text("LIGHT ON/OFF/AUTO; FAN ON/OFF/AUTO; AUTO; STATUS\r\n");
        return;
    } else if (!strcmp(cmd, "STATUS")) {
        report_status();
        return;
    } else {
        uart_text("Unknown command. Type HELP\r\n");
        return;
    }

    apply_outputs();
    uart_text("OK: ");
    uart_text(cmd);
    uart_text("\r\n");

    if (gas_alert && fan_mode == 2)
        uart_text("Gas alert overrides FAN OFF\r\n");
}

static void interrupts_init(void)
{
    INTCON = 0;
    PIE1 = 0;
    PIE2 = 0;

    OPTION_REGbits.INTEDG = 1;

    T1CON = 0x30; /* internal clock, 1:8, initially OFF */
    TMR1H = 0x85;
    TMR1L = 0xEE;

    PIR1bits.TMR1IF = 0;
    INTCONbits.INTF = 0;

    PIE1bits.TMR1IE = 1;
    PIE1bits.RCIE = 1;
    INTCONbits.INTE = 1;
    INTCONbits.PEIE = 1;

    T1CON = 0x31;
    INTCONbits.GIE = 1;
}

void main(void)
{
    unsigned char i, do_sample, do_report;
    char local_command[CMD_SIZE];

    INTCON = 0;
    PORTA = 0;
    PORTB = 0;
    PORTC = 0;
    PORTD = 0;
    PORTE = 0;

    TRISA = 0x3F; /* AN0 and AN1 used as analog inputs */
    TRISB = 0xC1; /* RB0 PIR; RB6/7 reserved for programming */
    TRISC = 0xC8; /* RC3 MQ2 DO input; RC6/RC7 USART inputs */
    TRISD = 0x00;
    TRISE = 0x07; /* PSP disabled; unused RE pins inputs */

    CMCON = 0x07; /* PIC16F877A comparators OFF */
    ADCON1 = 0x80;
    ADCON0 = 0x81;

    lcd_init();
    uart_init();

    lcd_text("SMART HOME PIC");
    lcd_cmd(0xC0);
    lcd_text("System Starting");
    __delay_ms(1000);

    sample_sensors();
    apply_outputs();
    interrupts_init();

    uart_text("SMART HOME READY - Type HELP then Enter\r\n");

    while (1) {
        INTCONbits.GIE = 0;
        do_sample = sample_due;
        sample_due = 0;
        do_report = report_due;
        report_due = 0;
        INTCONbits.GIE = 1;

        if (do_sample) sample_sensors();

        apply_outputs();

        if (command_ready) {
            INTCONbits.GIE = 0;
            for (i = 0; i < CMD_SIZE; i++)
                local_command[i] = command_buffer[i];
            command_ready = 0;
            INTCONbits.GIE = 1;

            execute_command(local_command);
        }

        if (do_report) {
            update_lcd();
            report_status();
        }
    }
}
