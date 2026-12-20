#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "inc/hw_gpio.h"
#include "driverlib/timer.h"
#include "driverlib/interrupt.h"

#define LCD_PORT GPIO_PORTB_BASE
#define LCD_RS GPIO_PIN_0
#define LCD_E GPIO_PIN_1
#define LCD_DATA (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

volatile int sn = 0, dk = 0, sa = 0; // Kesme içinde deðiþtiði için volatile

void bekle_ms(uint32_t ms)
{
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

void LCD_Yarim(uint8_t veri) // üst 4 biti PB4-PB7'ye yazar, E darbesi verir
{
    GPIOPinWrite(LCD_PORT, LCD_DATA, 0); // veri temizleme
    GPIOPinWrite(LCD_PORT, LCD_DATA, (veri & 0x0F) << 4);

    GPIOPinWrite(LCD_PORT, LCD_E, LCD_E);
    SysCtlDelay(50);
    GPIOPinWrite(LCD_PORT, LCD_E, 0);
    SysCtlDelay(50);
}

void LCD_Komut(uint8_t komut) // RS = 0, önce üst sonra alt 4 bit
{
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_Yarim(komut >> 4);  // üst 4 bit
    LCD_Yarim(komut & 0x0F); // alt 4 bit
    bekle_ms(2);
}

void LCD_Karakter(char c) // RS = 1, önce üst sonra alt 4 bit
{
    GPIOPinWrite(LCD_PORT, LCD_RS, 1);
    LCD_Yarim(c >> 4);  // üst 4 bit
    LCD_Yarim(c & 0x0F); // alt 4 bit
    bekle_ms(2);
}

void LCD_Baslat(void)
{
    bekle_ms(150);

    // 4 bit moda geçiþ için özel baþlangýç sekansý
    LCD_Yarim(0x3);
    bekle_ms(15);
    LCD_Yarim(0x3);
    bekle_ms(5);
    LCD_Yarim(0x3);
    LCD_Yarim(0x2); // 4 bit moduna geçiþ
    bekle_ms(2);

    LCD_Komut(0x28); // 4-bit, 2 satýr, 5x8 nokta
    LCD_Komut(0x0C); // Ekran açýk, imleç kapalý
    LCD_Komut(0x06); // Ýmleç saða kayma modu
    LCD_Komut(0x01); // Ekraný temizle
    bekle_ms(5);
}

void LCD_Git(uint8_t satir, uint8_t sutun)
{
    uint8_t adres;
    if (satir == 1)
        adres = 0x80 + (sutun - 1);
    else
        adres = 0xC0 + (sutun - 1);

    LCD_Komut(adres);
}

void LCD_Yazi(const char *s)
{
    while (*s) {
        LCD_Karakter(*s++);
    }
}

// Timer Kesme Rutini (Her 1 saniyede bir çalýþýr)
void timerkesmesi() {
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    // Çalýþtýðýný görmek için Mavi LED'i anlýk yakýp söndür
    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, GPIO_PIN_2);
    SysCtlDelay(50000);
    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, 0);

    sn++;
    if(sn == 60){
        sn = 0;
        dk++;
        if(dk == 60){
            dk = 0;
            sa++;
            if(sa == 24){
                sa = 0;
            }
        }
    }
}

// Port F Buton Kesme Rutini (SW1 / PF4 butonuna basýldýðýnda saati sýfýrlar)
void portfkesmesi() {
    GPIOIntClear(GPIO_PORTF_BASE, GPIO_PIN_4); // Kesme bayraðýný temizle
    sn = 0;
    dk = 0;
    sa = 0;
}

int main(void)
{
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);

    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB)) {}
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)) {}

    GPIOPinTypeGPIOOutput(LCD_PORT, LCD_RS | LCD_E | LCD_DATA);
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3); // LED'ler
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, GPIO_PIN_4);                           // Buton (SW1)
    GPIOPadConfigSet(GPIO_PORTF_BASE, GPIO_PIN_4, GPIO_STRENGTH_4MA, GPIO_PIN_TYPE_STD_WPU);

    LCD_Baslat();

    /*LCD_Git(1, 1); LCD_Yazi("Sistem Basladi");
    bekle_ms(1500);
    LCD_Komut(0x01); // Ekraný temizle*/

    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);

    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerIntRegister(TIMER0_BASE, TIMER_A, timerkesmesi);
    TimerEnable(TIMER0_BASE, TIMER_A);

    GPIOIntTypeSet(GPIO_PORTF_BASE, GPIO_PIN_4, GPIO_FALLING_EDGE);
    GPIOIntEnable(GPIO_PORTF_BASE, GPIO_PIN_4);
    GPIOIntRegister(GPIO_PORTF_BASE, portfkesmesi);

    IntMasterEnable();
    IntEnable(INT_TIMER0A);
    IntEnable(INT_GPIOF);

    char lcd_buffer[9];

    while (1)
    {
        // 8 karakterlik saati manuel olarak diziye aktar
        lcd_buffer[0] = (sa / 10) + '0';
        lcd_buffer[1] = (sa % 10) + '0';
        lcd_buffer[2] = ':';
        lcd_buffer[3] = (dk / 10) + '0';
        lcd_buffer[4] = (dk % 10) + '0';
        lcd_buffer[5] = ':';
        lcd_buffer[6] = (sn / 10) + '0';
        lcd_buffer[7] = (sn % 10) + '0';
        lcd_buffer[8] = '\0';

        LCD_Git(1, 1);
        LCD_Yazi("Saat: ");
        LCD_Yazi(lcd_buffer);

        LCD_Git(2, 1);
        LCD_Yazi("Butonla Sifirla ");

        bekle_ms(100);
    }
}
