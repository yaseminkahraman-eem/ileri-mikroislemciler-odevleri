#include "stdbool.h"
#include "stdint.h"
#include "inc/hw_types.h"
#include "inc/hw_gpio.h"
#include "inc/hw_ints.h"
#include "inc/hw_memmap.h"
#include "inc/hw_uart.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/uart.h"
#include "driverlib/timer.h"
#include "driverlib/interrupt.h"

#define LCD_PORT GPIO_PORTB_BASE
#define LCD_RS   GPIO_PIN_0
#define LCD_E    GPIO_PIN_1
#define LCD_DATA (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

#define SAAT_UZUNLUK 8
#define ISIM_MAKS    16

typedef enum {
    DURUM_BASLIK_BEKLE = 0,
    DURUM_SAAT_OKU,
    DURUM_ISIM_OKU
} AlmaDurumu;

// Saat deðiþkenleri
volatile uint8_t sa = 0, dk = 0, sn = 0;
volatile bool saat_guncelle = false;

void bekle_ms(uint32_t ms)
{
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

void LCD_Yarim(uint8_t veri)
{
    GPIOPinWrite(LCD_PORT, LCD_DATA, 0);
    GPIOPinWrite(LCD_PORT, LCD_DATA, (veri & 0x0F) << 4);

    GPIOPinWrite(LCD_PORT, LCD_E, LCD_E);
    SysCtlDelay(50);
    GPIOPinWrite(LCD_PORT, LCD_E, 0);
    SysCtlDelay(50);
}

void LCD_Komut(uint8_t komut)
{
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_Yarim(komut >> 4);
    LCD_Yarim(komut & 0x0F);
    bekle_ms(2);
}

void LCD_Karakter(char c)
{
    GPIOPinWrite(LCD_PORT, LCD_RS, LCD_RS);
    LCD_Yarim((uint8_t)c >> 4);
    LCD_Yarim((uint8_t)c & 0x0F);
    bekle_ms(2);
}

void LCD_Baslat(void)
{
    bekle_ms(250);

    LCD_Yarim(0x3);
    bekle_ms(15);
    LCD_Yarim(0x3);
    bekle_ms(5);
    LCD_Yarim(0x3);
    LCD_Yarim(0x2);
    bekle_ms(2);

    LCD_Komut(0x28); // 4 bit, 2 satir, 5x8 nokta
    LCD_Komut(0x0C); // ekran acik, imlec kapali
    LCD_Komut(0x06); // her yazimdan sonra imlec saga kayar
    LCD_Komut(0x01); // ekrani temizle
    bekle_ms(5);
}

void LCD_Git(uint8_t satir, uint8_t sutun)
{
    uint8_t adres = (satir == 1) ? (0x80 + (sutun - 1)) : (0xC0 + (sutun - 1));
    LCD_Komut(adres);
}

void LCD_Yazi(const char *s)
{
    while (*s) {
        LCD_Karakter(*s++);
    }
}

void LCD_SatirYaz_16(uint8_t satir, const char *metin)
{
    uint8_t i = 0;
    LCD_Git(satir, 1);

    while (i < 16 && metin[i] != '\0') {
        LCD_Karakter(metin[i]);
        i++;
    }
    while (i < 16) {
        LCD_Karakter(' ');
        i++;
    }
}

// Sadece saati 7. sütundan baþlayarak yazar ("SAAT: " silinmez)
void LCD_SaatYaz(uint8_t saat, uint8_t dakika, uint8_t saniye)
{
    char buf[9];
    buf[0] = (saat / 10) + '0';
    buf[1] = (saat % 10) + '0';
    buf[2] = ':';
    buf[3] = (dakika / 10) + '0';
    buf[4] = (dakika % 10) + '0';
    buf[5] = ':';
    buf[6] = (saniye / 10) + '0';
    buf[7] = (saniye % 10) + '0';
    buf[8] = '\0';

    LCD_Git(1, 7); // "SAAT: " yazisindan hemen sonra
    LCD_Yazi(buf);
}

// Her 1 saniyede bir çalýþan Timer0 kesmesi
void Timer0Kesmesi(void)
{
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    sn++;
    if (sn >= 60) {
        sn = 0;
        dk++;
        if (dk >= 60) {
            dk = 0;
            sa++;
            if (sa >= 24) {
                sa = 0;
            }
        }
    }
    saat_guncelle = true;
}

void UART_AckGonder(void)
{
    UARTCharPut(UART0_BASE, 'a');
    UARTCharPut(UART0_BASE, 'c');
    UARTCharPut(UART0_BASE, 'k');
    UARTCharPut(UART0_BASE, '\n'); // C# ReadLine() için satýr sonu
}

int main(void)
{
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN); // 40 MHz

    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);

    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    GPIOPinTypeGPIOOutput(LCD_PORT, LCD_RS | LCD_E | LCD_DATA);

    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600,
                        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
    UARTEnable(UART0_BASE);

    // Timer0 Ayarlarý (1 saniye)
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
    TimerIntRegister(TIMER0_BASE, TIMER_A, Timer0Kesmesi);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    IntEnable(INT_TIMER0A);
    IntMasterEnable();
    TimerEnable(TIMER0_BASE, TIMER_A);

    LCD_Baslat();
    LCD_SatirYaz_16(1, "SAAT: 00:00:00");
    LCD_SatirYaz_16(2, "VERI BEKLENIYOR");

    // Baslangic onay sinyali
    UARTCharPut(UART0_BASE, 'A');
    UARTCharPut(UART0_BASE, 'B');
    UARTCharPut(UART0_BASE, 'C');
    UARTCharPut(UART0_BASE, '\n');

    AlmaDurumu durum = DURUM_BASLIK_BEKLE;
    char saat_dizi[SAAT_UZUNLUK + 1] = "00:00:00";
    uint8_t saat_indeks = 0;

    char isim_dizi[ISIM_MAKS + 1] = "";
    uint8_t isim_indeks = 0;

    while (1)
    {
        // Timer her 1 saniyede bir saat_guncelle'yi true yapar
        if (saat_guncelle)
        {
            saat_guncelle = false;
            LCD_SaatYaz(sa, dk, sn);
        }

        if (UARTCharsAvail(UART0_BASE))
        {
            char gelenchar = (char)UARTCharGet(UART0_BASE);

            if (durum == DURUM_BASLIK_BEKLE)
            {
                if (gelenchar == '#')
                {
                    saat_indeks = 0;
                    durum = DURUM_SAAT_OKU;
                }
                else if (gelenchar == '*')
                {
                    isim_indeks = 0;
                    durum = DURUM_ISIM_OKU;
                }
            }
            else if (durum == DURUM_SAAT_OKU)
            {
                if (gelenchar == '#')
                {
                    saat_indeks = 0;
                }
                else if (gelenchar == '*')
                {
                    isim_indeks = 0;
                    durum = DURUM_ISIM_OKU;
                }
                else if (gelenchar != '\r' && gelenchar != '\n')
                {
                    saat_dizi[saat_indeks++] = gelenchar;
                    if (saat_indeks >= SAAT_UZUNLUK)
                    {
                        saat_dizi[SAAT_UZUNLUK] = '\0';

                        // Gelen "SS:DD:SN" stringini tam sayýlara çevirip timer deðiþkenlerine aktar
                        sa = (saat_dizi[0] - '0') * 10 + (saat_dizi[1] - '0');
                        dk = (saat_dizi[3] - '0') * 10 + (saat_dizi[4] - '0');
                        sn = (saat_dizi[6] - '0') * 10 + (saat_dizi[7] - '0');

                        // Sadece saat kýsmýný güncelle, "SAAT: " yazýsýný koru
                        LCD_SaatYaz(sa, dk, sn);
                        durum = DURUM_BASLIK_BEKLE;

                        UART_AckGonder();
                    }
                }
            }
            else if (durum == DURUM_ISIM_OKU)
            {
                if (gelenchar == '\n' || gelenchar == '\r')
                {
                    isim_dizi[isim_indeks] = '\0';
                    LCD_SatirYaz_16(2, isim_dizi);
                    durum = DURUM_BASLIK_BEKLE;

                    UART_AckGonder();
                }
                else if (gelenchar == '#')
                {
                    isim_dizi[isim_indeks] = '\0';
                    LCD_SatirYaz_16(2, isim_dizi);
                    saat_indeks = 0;
                    durum = DURUM_SAAT_OKU;
                }
                else if (isim_indeks < ISIM_MAKS)
                {
                    isim_dizi[isim_indeks++] = gelenchar;
                }
            }
        }
    }
}
