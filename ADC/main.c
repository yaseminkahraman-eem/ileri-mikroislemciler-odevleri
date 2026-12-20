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
#include "driverlib/pin_map.h"
#include "driverlib/uart.h"
#include "driverlib/adc.h"

#define LCD_PORT GPIO_PORTB_BASE
#define LCD_RS GPIO_PIN_0
#define LCD_E GPIO_PIN_1
#define LCD_DATA (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

volatile int sn = 0, dk = 0, sa = 0;
volatile bool bir_saniye_doldu = false;

// PC'den gelen verileri tutmak için tampon (buffer)
char uart_rx_buf[32];
volatile uint8_t rx_index = 0;
volatile bool yeni_veri_geldi = false;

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
    GPIOPinWrite(LCD_PORT, LCD_RS, 1);
    LCD_Yarim(c >> 4);
    LCD_Yarim(c & 0x0F);
    bekle_ms(2);
}

void LCD_Baslat(void)
{
    bekle_ms(150);
    LCD_Yarim(0x3); bekle_ms(15);
    LCD_Yarim(0x3); bekle_ms(5);
    LCD_Yarim(0x3);
    LCD_Yarim(0x2); bekle_ms(2);

    LCD_Komut(0x28); // 4-bit, 2 satýr
    LCD_Komut(0x0C); // Ekran açýk, imleç kapalý
    LCD_Komut(0x06); // Saða kayma
    LCD_Komut(0x01); // Temizle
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

// UART üzerinden string gönderme
void UART_YaziGonder(const char *s)
{
    while (*s) {
        UARTCharPut(UART0_BASE, *s++);
    }
}

// PE3 (AIN0) üzerinden 12-bit (0-4095) ADC okuma
uint32_t ADC_Oku(void)
{
    uint32_t adc_deger;
    ADCIntClear(ADC0_BASE, 3);
    ADCProcessorTrigger(ADC0_BASE, 3);
    while (!ADCIntStatus(ADC0_BASE, 3, false)) {}
    ADCIntClear(ADC0_BASE, 3);
    ADCSequenceDataGet(ADC0_BASE, 3, &adc_deger);
    return adc_deger;
}

// 1 Saniyelik Timer Kesmesi
void timerkesmesi(void)
{
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    // Mavi LED anlýk yanýp sönsün
    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, GPIO_PIN_2);
    SysCtlDelay(30000);
    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, 0);

    sn++;
    if (sn == 60) {
        sn = 0;
        dk++;
        if (dk == 60) {
            dk = 0;
            sa++;
            if (sa == 24) sa = 0;
        }
    }
    bir_saniye_doldu = true; // Ana döngüye ADC oku ve gönder sinyali ver
}

// UART0 Kesmesi (PC'den veri geldiðinde çalýþýr)
void uartkesmesi(void)
{
    uint32_t status = UARTIntStatus(UART0_BASE, true);
    UARTIntClear(UART0_BASE, status);

    while (UARTCharsAvail(UART0_BASE))
    {
        char c = UARTCharGetNonBlocking(UART0_BASE);
        if (c == '\n' || c == '\r') // Satýr sonu geldiyse paketi tamamla
        {
            if (rx_index > 0) {
                uart_rx_buf[rx_index] = '\0';
                rx_index = 0;
                yeni_veri_geldi = true;
            }
        }
        else if (rx_index < 30)
        {
            uart_rx_buf[rx_index++] = c;
        }
    }
}

// SW1 (PF4) ile saati sýfýrlama
void portfkesmesi(void)
{
    GPIOIntClear(GPIO_PORTF_BASE, GPIO_PIN_4);
    sn = 0; dk = 0; sa = 0;
}

int main(void)
{
    // Sistem saati: 40 MHz
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);

    // Çevre birimlerini aktif et
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);

    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0)) {}

    // LCD ve PortF Pinleri
    GPIOPinTypeGPIOOutput(LCD_PORT, LCD_RS | LCD_E | LCD_DATA);
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3);
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, GPIO_PIN_4);
    GPIOPadConfigSet(GPIO_PORTF_BASE, GPIO_PIN_4, GPIO_STRENGTH_4MA, GPIO_PIN_TYPE_STD_WPU);

    // UART0 Pinleri (PA0: RX, PA1: TX) - 9600 Baud
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600,
                        (UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE));
    UARTFIFODisable(UART0_BASE); // Her karakterde anýnda kesme üretmesi için FIFO kapalý
    UARTIntRegister(UART0_BASE, uartkesmesi);
    UARTIntEnable(UART0_BASE, UART_INT_RX);

    // ADC0 Ayarlarý - PE3 (AIN0)
    GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_3);
    ADCSequenceConfigure(ADC0_BASE, 3, ADC_TRIGGER_PROCESSOR, 0);
    ADCSequenceStepConfigure(ADC0_BASE, 3, 0, ADC_CTL_CH0 | ADC_CTL_IE | ADC_CTL_END);
    ADCSequenceEnable(ADC0_BASE, 3);

    // Timer0 Ayarlarý - 1 Saniye
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
    TimerIntRegister(TIMER0_BASE, TIMER_A, timerkesmesi);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerEnable(TIMER0_BASE, TIMER_A);

    // PortF Kesmesi
    GPIOIntTypeSet(GPIO_PORTF_BASE, GPIO_PIN_4, GPIO_FALLING_EDGE);
    GPIOIntRegister(GPIO_PORTF_BASE, portfkesmesi);
    GPIOIntEnable(GPIO_PORTF_BASE, GPIO_PIN_4);

    // Genel Kesmeleri Aç
    IntEnable(INT_UART0);
    IntEnable(INT_TIMER0A);
    IntEnable(INT_GPIOF);
    IntMasterEnable();

    LCD_Baslat();

    char saat_buf[9];
    char adc_buf[5];
    uint32_t okunan_adc = 0;

    while (1)
    {
        // 1. PC'DEN VERÝ GELDÝYSE ÝÞLE
        if (yeni_veri_geldi)
        {
            yeni_veri_geldi = false;

            if (uart_rx_buf[0] == '#') // Saat verisi geldiyse (#12:23:56)
            {
                sa = (uart_rx_buf[1] - '0') * 10 + (uart_rx_buf[2] - '0');
                dk = (uart_rx_buf[4] - '0') * 10 + (uart_rx_buf[5] - '0');
                sn = (uart_rx_buf[7] - '0') * 10 + (uart_rx_buf[8] - '0');
            }
            else // Normal metin geldiyse LCD 1. satýra yaz
            {
                LCD_Git(1, 1);
                LCD_Yazi("                "); // Önce 1. satýrý temizle
                LCD_Git(1, 1);
                LCD_Yazi(uart_rx_buf);
            }
        }

        // 2. HER 1 SANÝYEDE BÝR ADC OKU, LCD SAÐ ALTA YAZ VE PC'YE YOLLA
        if (bir_saniye_doldu)
        {
            bir_saniye_doldu = false;

            // Saat stringini hazýrla (HH:MM:SS)
            saat_buf[0] = (sa / 10) + '0';
            saat_buf[1] = (sa % 10) + '0';
            saat_buf[2] = ':';
            saat_buf[3] = (dk / 10) + '0';
            saat_buf[4] = (dk % 10) + '0';
            saat_buf[5] = ':';
            saat_buf[6] = (sn / 10) + '0';
            saat_buf[7] = (sn % 10) + '0';
            saat_buf[8] = '\0';

            // ADC deðerini oku ve 4 basamaklý stringe çevir (Örn: 0452)
            okunan_adc = ADC_Oku();
            adc_buf[0] = (okunan_adc / 1000) + '0';
            adc_buf[1] = ((okunan_adc / 100) % 10) + '0';
            adc_buf[2] = ((okunan_adc / 10) % 10) + '0';
            adc_buf[3] = (okunan_adc % 10) + '0';
            adc_buf[4] = '\0';

            // LCD 2. Satýr Sol Alt (1. Sütun): Saat
            LCD_Git(2, 1);
            LCD_Yazi(saat_buf);

            // LCD 2. Satýr Sað Alt (13-16. Sütunlar): 4 Haneli ADC
            LCD_Git(2, 13);
            LCD_Yazi(adc_buf);

            // PC'ye (SharpDevelop) 4 haneli ADC deðerini gönder
            UART_YaziGonder(adc_buf);
            UART_YaziGonder("\n");
        }
    }
}
