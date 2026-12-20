#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_gpio.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"

#define LCD_PORT GPIO_PORTB_BASE
#define LCD_RS   GPIO_PIN_0
#define LCD_E    GPIO_PIN_1
#define LCD_DATA (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

#define KIRMIZI_LED GPIO_PIN_1
#define SW1         GPIO_PIN_4
#define SW2         GPIO_PIN_0

#define ADIM_MS 100
#define MIN_MS  100
#define MAX_MS  2000

volatile uint32_t sure_ms = 500;
volatile bool ekran_guncelle = true;

// Kayan yazý için metin ve sayaçlar
// Baþýnda ve sonunda 16 boþluk var ki yazý saðdan girip soldan tamamen çýksýn
const char kayan_metin[] = "                ILERI MIKROISLEMCILER DERSI                ";
const uint32_t metin_uzunluk = sizeof(kayan_metin) - 1;
uint32_t kayma_indeks = 0;
uint32_t kayma_sayaci_ms = 0;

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
    LCD_Yarim(c >> 4);
    LCD_Yarim(c & 0x0F);
    bekle_ms(1);
}

void LCD_Temizle(void)
{
    LCD_Komut(0x01);
    bekle_ms(5);
}

void LCD_Baslat(void)
{
    bekle_ms(50);

    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_Yarim(0x03);
    bekle_ms(15);
    LCD_Yarim(0x03);
    bekle_ms(5);
    LCD_Yarim(0x03);
    bekle_ms(5);
    LCD_Yarim(0x02); // 4-bit moduna geçiþ
    bekle_ms(2);

    LCD_Komut(0x28); // 4-bit, 2 satýr, 5x8 nokta
    LCD_Komut(0x0C); // Ekran açýk, imleç kapalý
    LCD_Komut(0x06); // Her yazýmdan sonra imleç saða kayar
    LCD_Temizle();
}

void LCD_Git(uint8_t satir, uint8_t sutun)
{
    uint8_t adres = (satir == 1) ? (0x80 + (sutun - 1)) : (0xC0 + (sutun - 1));
    LCD_Komut(adres);
}

void LCD_Yazi(const char *s)
{
    while (*s)
    {
        LCD_Karakter(*s++);
    }
}

// 1. Satýr: "SURE: 0500 ms" sabit olarak güncellenir
void LCD_Sure_Yazdir(uint32_t ms)
{
    char buf[8];
    buf[0] = (ms / 1000) + '0';
    buf[1] = ((ms / 100) % 10) + '0';
    buf[2] = ((ms / 10) % 10) + '0';
    buf[3] = (ms % 10) + '0';
    buf[4] = ' ';
    buf[5] = 'm';
    buf[6] = 's';
    buf[7] = '\0';

    LCD_Git(1, 7); // "SURE: " yazýsýnýn hemen saðýndan baþla
    LCD_Yazi(buf);
}

// 2. Satýr: Sadece alt satýrý 16 karakterlik pencere ile kaydýrýr
void LCD_Alt_Satir_Kaydir(void)
{
    uint8_t i;
    LCD_Git(2, 1);
    for (i = 0; i < 16; i++)
    {
        LCD_Karakter(kayan_metin[kayma_indeks + i]);
    }

    kayma_indeks++;
    // Metin tamamen soldan çýkýnca baþa sar
    if (kayma_indeks > (metin_uzunluk - 16))
    {
        kayma_indeks = 0;
    }
}

void Butonlari_Kontrol_Et(void)
{
    if (GPIOPinRead(GPIO_PORTF_BASE, SW1) == 0)
    {
        bekle_ms(20);
        if (GPIOPinRead(GPIO_PORTF_BASE, SW1) == 0)
        {
            if (sure_ms < MAX_MS)
            {
                sure_ms += ADIM_MS;
                ekran_guncelle = true;
            }
            while (GPIOPinRead(GPIO_PORTF_BASE, SW1) == 0) {}
        }
    }

    if (GPIOPinRead(GPIO_PORTF_BASE, SW2) == 0)
    {
        bekle_ms(20);
        if (GPIOPinRead(GPIO_PORTF_BASE, SW2) == 0)
        {
            if (sure_ms > MIN_MS)
            {
                sure_ms -= ADIM_MS;
                ekran_guncelle = true;
            }
            while (GPIOPinRead(GPIO_PORTF_BASE, SW2) == 0) {}
        }
    }
}

void Bekle_ve_Dinle(uint32_t ms)
{
    uint32_t adim_sayisi = ms / 10;
    uint32_t i;

    for (i = 0; i < adim_sayisi; i++)
    {
        bekle_ms(10);
        Butonlari_Kontrol_Et();

        // Butona basýldýðý an üst satýrdaki süreyi güncelle
        if (ekran_guncelle)
        {
            LCD_Sure_Yazdir(sure_ms);
            ekran_guncelle = false;
        }

        // Her 300 ms'de bir alt satýrý 1 karakter sola kaydýr
        kayma_sayaci_ms += 10;
        if (kayma_sayaci_ms >= 300)
        {
            kayma_sayaci_ms = 0;
            LCD_Alt_Satir_Kaydir();
        }
    }
}

int main(void)
{
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN); // 40 MHz
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB)) {}
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)) {}

    // PF0 kilidini aç
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(GPIO_PORTF_BASE + GPIO_O_CR) |= SW2;
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = 0;

    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, KIRMIZI_LED);
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, SW1 | SW2);
    GPIOPadConfigSet(GPIO_PORTF_BASE, SW1 | SW2, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

    GPIOPinTypeGPIOOutput(LCD_PORT, LCD_RS | LCD_E | LCD_DATA);

    LCD_Baslat();

    // Baþlangýç ekraný: Ad Soyad ve Numara
    LCD_Git(1, 1);
    LCD_Yazi("YASEMIN KAHRAMAN");
    LCD_Git(2, 4);
    LCD_Yazi("B230100061");
    bekle_ms(3000);

    // Ana ekran hazýrlýðý
    LCD_Temizle();
    LCD_Git(1, 1);
    LCD_Yazi("SURE: ");
    LCD_Sure_Yazdir(sure_ms);
    ekran_guncelle = false;

    while (1)
    {
        GPIOPinWrite(GPIO_PORTF_BASE, KIRMIZI_LED, KIRMIZI_LED);
        Bekle_ve_Dinle(sure_ms);
        GPIOPinWrite(GPIO_PORTF_BASE, KIRMIZI_LED, 0);
        Bekle_ve_Dinle(sure_ms);
    }
}
