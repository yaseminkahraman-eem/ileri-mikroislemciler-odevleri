#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"

#define LCD_PORT GPIO_PORTB_BASE
#define LCD_RS GPIO_PIN_0
#define LCD_E GPIO_PIN_1
#define LCD_DATA (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

void bekle_ms(uint32_t ms)
{
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

void LCD_Yarim(uint8_t veri) // ust 4 biti PB4-PB7'ye yazar, E darbesi verir
{
    GPIOPinWrite(LCD_PORT, LCD_DATA, 0); //veri temizleme
    //4 bit modda 8 bitlik veri tek seferde gönderilemez o yüzden kaydýrma yapacaðýz
    GPIOPinWrite(LCD_PORT, LCD_DATA, (veri & 0x0F) << 4);

    GPIOPinWrite(LCD_PORT, LCD_E, LCD_E);
    SysCtlDelay(50);
    GPIOPinWrite(LCD_PORT, LCD_E, 0);
    SysCtlDelay(50);

}

void LCD_Komut(uint8_t komut) // RS = 0, once ust sonra alt 4 bit
{
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_Yarim(komut >> 4);  //üst 4 bit
    LCD_Yarim(komut & 0x0F); //alt 4 bit
    bekle_ms(2);
}

void LCD_Karakter(char c) // RS = 1, once ust sonra alt 4 bit
{
    GPIOPinWrite(LCD_PORT, LCD_RS, 1);
    LCD_Yarim(c >> 4);  //üst 4 bit
    LCD_Yarim(c & 0x0F); //alt 4 bit
    bekle_ms(2);

}

void LCD_Baslat(void) // 3 x 0x30, 0x20, 0x28, 0x0C, 0x06, 0x01
{
    //SysCtlDelay(50);
    bekle_ms(250);

    //4 bit moda geçiþ için özel baþlangýç sekansý
    LCD_Yarim(0x3); //lcd senkronizasyonu
    bekle_ms(15);
    LCD_Yarim(0x3); //lcd senkronizasyonu
    bekle_ms(5);
    LCD_Yarim(0x3); //lcd senkronizasyonu
    LCD_Yarim(0x2); //4 bit moduna geçiþ
    bekle_ms(2);

    //tam komutlar
    LCD_Komut(0x28); //b bit, 2 satýr, 5x8 nokta
    LCD_Komut(0x0C); //ekran açýk, imleç kapalý
    LCD_Komut(0x06); //her yazýmdan sonra imleç saða kayýyor (Entry Mode)
    LCD_Komut(0x01); //ekraný temizle
    bekle_ms(5);

}

void LCD_Git(uint8_t satir, uint8_t sutun)
{
    uint8_t adres;
    if (satir == 1)
        //0x80 : 1.satýr baþlangýç adresi
        adres = 0x80 + (sutun - 1);
    else
        //0xc0 : 2.satýr baþlangýç adresi
        adres = 0xC0 + (sutun - 1);

    LCD_Komut(adres);

}

void LCD_Yazi(const char *s)
{
    while (*s) {
            LCD_Karakter(*s++);

    }

}

int main(void)
{
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN); // 40 MHz
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);

     while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB)) {}
     GPIOPinTypeGPIOOutput(LCD_PORT, LCD_RS | LCD_E | LCD_DATA);

     LCD_Baslat();
     LCD_Git(1, 1); LCD_Yazi("YASEMIN KAHRAMAN");
     LCD_Git(2, 3); LCD_Yazi("B230100061");
     bekle_ms(3000);

     LCD_Komut(0x01); //ekran temizleme
     bekle_ms(2);
     LCD_Komut(0x0C); //imleç kapoatma

     LCD_Komut(0x18); // ekraný sola kaydýr
     bekle_ms(300);
     LCD_Komut(0x1C); // ekraný saða kaydýr
     bekle_ms(300);

     LCD_Git(2, 1);   LCD_Yazi("ILERI MIKROISLEMCI");

     while (1)
     {
         LCD_Komut(0x18); // sola kaydýrma komutu
         bekle_ms(300);   // Kayma hýzý gecikmesi
     }

}
