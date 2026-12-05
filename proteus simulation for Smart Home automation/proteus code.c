/*
 * SMART HOME AUTOMATION & SECURITY - PIC16F877
 * MPLAB X + XC8, 20 MHz HS crystal, 9600 baud
 * SAME CIRCUIT in Proteus + hardware: LM35, GL5528 LDR + 10k divider,
 * MQ-2 analog-output module, HC-SR501 PIR module, and PIC16F877-20/P.
 * Proteus may require VSM libraries for the HC-SR501 and MQ-2 models.
 *
 * PIN MAP:
 *   AN0/RA0 (2)  : LM35 output
 *   AN1/RA1 (3)  : GL5528 voltage divider (higher = darker)
 *   AN2/RA2 (4)  : MQ-2 module A0 (higher = more gas)
 *   RB0/INT (33) : HC-SR501 PIR OUT rising-edge input
 *   RB1 (34) : LCD RS     RB2 (35) : LCD E
 *   RB3 (36) : GREEN     RB4 (37) : YELLOW    RB5 (38) : RED
 *   RC0 (15) : fan driver     RC1 (16) : lamp LED
 *   RC2 (17) : buzzer driver
 *   RC6 (25) : TX -> Virtual Terminal RXD
 *   RC7 (26) : RX <- Virtual Terminal TXD
 *   RD4-RD7 (27-30) : LCD D4-D7
 *   LCD RW -> GND; PIC VDD(11,32) +5V; VSS(12,31) GND.
 *
 * Serial commands (press Enter): LIGHT ON, LIGHT OFF, LIGHT AUTO,
 * FAN ON, FAN OFF, FAN AUTO, AUTO, HELP
 * Gas hazard ALWAYS overrides a manual FAN OFF for safety.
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

#define LCD_RS       PORTBbits.RB1
#define LCD_EN       PORTBbits.RB2
#define LED_GREEN    PORTBbits.RB3
#define LED_YELLOW   PORTBbits.RB4
#define LED_RED      PORTBbits.RB5
#define FAN_OUT      PORTCbits.RC0
#define LIGHT_OUT    PORTCbits.RC1
#define BUZZER_OUT   PORTCbits.RC2

/* Timer1 overflows every ~50 ms at 20 MHz, Fosc/4, prescaler 1:8.
 * Preload = 65536 - (0.050 * 20000000 / 4 / 8) = 34286 = 0x85EE.
 */
volatile unsigned char sample_due = 1;
volatile unsigned char report_due = 1;
volatile unsigned char intrusion_count = 0;
volatile unsigned char motion_ticks = 0; /* 100 x 50ms = ~5 sec */
volatile unsigned char command_ready = 0;
volatile unsigned char command_length = 0;
volatile char command_buffer[20];

static unsigned int temperature_c = 0;
static unsigned char gas_alert = 0;
static unsigned char high_temp = 0;
static unsigned char dark_room = 0;
static unsigned char light_on = 0;
static unsigned char fan_on = 0;
/* 0=AUTO, 1=manual ON, 2=manual OFF */
static unsigned char light_mode = 0;
static unsigned char fan_mode = 0;
static unsigned char lcd_page = 0;

void __interrupt() pic_isr(void)
{
    static unsigned char tick_count = 0;
    static unsigned char sample_count = 0;

    /* PIR uses actual external interrupt RB0/INT, not polling. */
    if (INTCONbits.INTE && INTCONbits.INTF) {
        INTCONbits.INTF = 0;
        intrusion_count++;
        motion_ticks = 100;
        LED_RED = 1;            /* immediate visual warning */
        BUZZER_OUT = 1;         /* immediate sound warning */
    }

    if (PIE1bits.TMR1IE && PIR1bits.TMR1IF) {
        PIR1bits.TMR1IF = 0;
        TMR1H = 0x85;
        TMR1L = 0xEE;
        if (motion_ticks) motion_ticks--;
        if (++tick_count >= 10) {    /* 500 ms */
            tick_count = 0;
            sample_due = 1;
            if (++sample_count >= 4) { /* 2 seconds */
                sample_count = 0;
                report_due = 1;
            }
        }
    }

    /* RX interrupt prevents missing PC commands while reporting. */
    if (PIE1bits.RCIE && PIR1bits.RCIF) {
        unsigned char c;
        if (RCSTAbits.OERR) {  /* recover from UART overrun */
            RCSTAbits.CREN = 0;
            RCSTAbits.CREN = 1;
        }
        if (PIR1bits.RCIF) {
            c = RCREG;
            if (c == '\r' || c == '\n') {
                if (command_length && !command_ready) {
                    command_buffer[command_length] = '\0';
                    command_ready = 1;
                }
                command_length = 0;
            } else if (!command_ready && command_length < 19) {
                if (c >= 'a' && c <= 'z') c -= 32;
                command_buffer[command_length++] = (char)c;
            }
        }
    }
}

static void lcd_nibble(unsigned char nibble)
{
    PORTD = (PORTD & 0x0F) | ((nibble & 0x0F) << 4);
    LCD_EN = 1;
    __delay_us(4);
    LCD_EN = 0;
    __delay_us(60);
}

static void lcd_write(unsigned char rs, unsigned char value)
{
    LCD_RS = rs;
    lcd_nibble(value >> 4);
    lcd_nibble(value);
    if (!rs && (value == 0x01 || value == 0x02)) __delay_ms(2);
}

static void lcd_cmd(unsigned char c) { lcd_write(0, c); }
static void lcd_chr(char c) { lcd_write(1, (unsigned char)c); }

static void lcd_text(const char *s)
{
    while (*s) lcd_chr(*s++);
}

static void lcd_uint(unsigned int value)
{
    char digits[6];
    unsigned char n = 0;
    do {
        digits[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value && n < sizeof(digits));
    while (n) lcd_chr(digits[--n]);
}

static void lcd_init(void)
{
    LCD_RS = 0;
    LCD_EN = 0;
    __delay_ms(40);
    lcd_nibble(3);
    __delay_ms(5);
    lcd_nibble(3);
    __delay_ms(2);
    lcd_nibble(3);
    __delay_ms(2);
    lcd_nibble(2);
    lcd_cmd(0x28); /* 4-bit, 2 lines */
    lcd_cmd(0x0C); /* display ON, cursor OFF */
    lcd_cmd(0x06); /* increment cursor */
    lcd_cmd(0x01); /* clear */
}

static void uart_init(void)
{
    SPBRG = 129;       /* 9600 baud at 20 MHz with BRGH=1 */
    TXSTA = 0x24;      /* async TX enabled, high-speed baud */
    RCSTA = 0x90;      /* serial port + continuous RX enabled */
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

static void uart_uint(unsigned int value)
{
    char digits[6];
    unsigned char n = 0;
    do {
        digits[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value && n < sizeof(digits));
    while (n) uart_chr(digits[--n]);
}

static unsigned int adc_read(unsigned char channel)
{
    ADCON0 = (ADCON0 & 0xC7) | ((channel & 0x07) << 3);
    __delay_us(30);      /* ADC acquisition time */
    ADCON0 |= 0x04;      /* start conversion (GO/DONE) */
    while (ADCON0 & 0x04) { }
    return ((unsigned int)ADRESH << 8) | ADRESL;
}

static void sample_sensors(void)
{
    unsigned int raw_temp = adc_read(0);
    unsigned int raw_light = adc_read(1);
    unsigned int raw_gas = adc_read(2);

    /* LM35: 10mV / degree C; Vref=5V; ADC is 10-bit. */
    temperature_c = (unsigned int)(((unsigned long)raw_temp * 500UL) / 1023UL);

    /* Hysteresis avoids outputs flickering around the thresholds.
     * 650/580 for MQ-2 are DEMO thresholds, not calibrated gas limits.
     * Adjust these against real clean-air / test readings before evaluation. */
    if (!dark_room && raw_light >= 700) dark_room = 1;
    else if (dark_room && raw_light <= 600) dark_room = 0;

    if (!gas_alert && raw_gas >= 650) gas_alert = 1;
    else if (gas_alert && raw_gas <= 580) gas_alert = 0;

    if (!high_temp && temperature_c >= 35) high_temp = 1;
    else if (high_temp && temperature_c <= 32) high_temp = 0;
}

static void apply_outputs(void)
{
    unsigned char motion_alert = (motion_ticks != 0);

    light_on = (light_mode == 0) ? dark_room : (light_mode == 1);
    fan_on = (fan_mode == 0) ? high_temp : (fan_mode == 1);
    if (gas_alert) fan_on = 1; /* gas ALWAYS forces the fan on */

    LIGHT_OUT = light_on;
    FAN_OUT = fan_on;
    BUZZER_OUT = gas_alert || motion_alert;
    LED_RED = gas_alert || motion_alert;
    LED_YELLOW = high_temp;
    LED_GREEN = !(gas_alert || motion_alert || high_temp);
}

static void update_lcd(void)
{
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    if (lcd_page == 0) {
        lcd_text("Temp:");
        lcd_uint(temperature_c);
        lcd_text("C Gas:");
        lcd_text(gas_alert ? "YES" : "NO");
        lcd_cmd(0xC0);
        lcd_text("Light:");
        lcd_text(light_on ? "ON" : "OFF");
        lcd_text(" Fan:");
        lcd_text(fan_on ? "ON" : "OFF");
    } else {
        lcd_text("Motion:");
        lcd_text(motion_ticks ? "DETECTED" : "CLEAR");
        lcd_cmd(0xC0);
        lcd_text("Intrusions: ");
        lcd_uint(intrusion_count);
    }
    lcd_page ^= 1;
}

static void report_status(void)
{
    uart_text("Temp:"); uart_uint(temperature_c); uart_text("C");
    uart_text(" | Motion:"); uart_text(motion_ticks ? "Detected" : "Clear");
    uart_text(" | Gas:"); uart_text(gas_alert ? "ALERT" : "Normal");
    uart_text(" | Light:"); uart_text(light_on ? "ON" : "OFF");
    uart_text(" | Fan:"); uart_text(fan_on ? "ON" : "OFF");
    uart_text(" | Intrusions:"); uart_uint(intrusion_count);
    uart_text("\r\n");
}

static void execute_command(const char *cmd)
{
    if      (strcmp(cmd, "LIGHT ON")   == 0) light_mode = 1;
    else if (strcmp(cmd, "LIGHT OFF")  == 0) light_mode = 2;
    else if (strcmp(cmd, "LIGHT AUTO") == 0) light_mode = 0;
    else if (strcmp(cmd, "FAN ON")     == 0) fan_mode = 1;
    else if (strcmp(cmd, "FAN OFF")    == 0) fan_mode = 2;
    else if (strcmp(cmd, "FAN AUTO")   == 0) fan_mode = 0;
    else if (strcmp(cmd, "AUTO")       == 0) { light_mode = 0; fan_mode = 0; }
    else if (strcmp(cmd, "HELP")       == 0) {
        uart_text("LIGHT ON/OFF/AUTO; FAN ON/OFF/AUTO; AUTO\r\n");
        return;
    }
    else {
        uart_text("Unknown command. Type HELP\r\n");
        return;
    }
    apply_outputs();
    uart_text("OK: "); uart_text(cmd); uart_text("\r\n");
    if (gas_alert && fan_mode == 2)
        uart_text("Gas alarm overrides FAN OFF\r\n");
}

static void interrupts_init(void)
{
    OPTION_REGbits.INTEDG = 1; /* interrupt on rising PIR signal */
    INTCONbits.INTF = 0;
    PIR1bits.TMR1IF = 0;
    TMR1H = 0x85;
    TMR1L = 0xEE;
    T1CON = 0x31;             /* timer1 internal clock, prescaler 1:8, ON */
    PIE1bits.TMR1IE = 1;
    PIE1bits.RCIE = 1;
    INTCONbits.INTE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

void main(void)
{
    unsigned char i;
    char local_command[20];

    PORTA = 0; PORTB = 0; PORTC = 0; PORTD = 0; PORTE = 0;
    TRISA = 0x07;   /* RA0-RA2 inputs */
    TRISB = 0xC1;   /* RB0 PIR input; RB6/7 reserved for ICSP */
    TRISC = 0x80;   /* RC7 RX input, others output */
    TRISD = 0x00;   /* LCD D4-D7 outputs */
    TRISE = 0x00;

    ADCON1 = 0x80;  /* right-justified ADC, Vref=VDD, AN0-AN7 analog */
    ADCON0 = 0x81;  /* ADC ON, Fosc/32, start AN0 */

    lcd_init();
    uart_init();
    lcd_text("SMART HOME PIC");
    lcd_cmd(0xC0);
    lcd_text("System Starting");
    __delay_ms(1000);
    sample_sensors();
    apply_outputs();
    interrupts_init();
    uart_text("SMART HOME READY - Type HELP, then Enter\r\n");

    while (1) {
        if (sample_due) {
            sample_due = 0;
            sample_sensors();
        }

        if (command_ready) {
            INTCONbits.GIE = 0; /* copy complete RX line atomically */
            for (i = 0; i < sizeof(local_command); i++)
                local_command[i] = command_buffer[i];
            command_ready = 0;
            INTCONbits.GIE = 1;
            execute_command(local_command);
        }

        apply_outputs();
        if (report_due) {
            report_due = 0;
            update_lcd();
            report_status();
        }
    }
}
