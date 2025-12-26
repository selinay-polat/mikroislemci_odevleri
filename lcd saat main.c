#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>      // sprintf kullanmak için
#include "inc/tm4c123gh6pm.h" // Register tanımları için
#include "driverlib/uart.h"     // TivaWare UART kütüphanesi
#include "driverlib/sysctl.h"   // SysCtlClockGet() ve diğer fonksiyonlar için
#include "driverlib/gpio.h"     // GPIO tanımları için
#include "driverlib/interrupt.h" // Kesmeleri yönetmek için
#include "lcd.h"        // Harici LCD kütüphaneniz (Değiştirilmeyecek)

// --- YAPISAL TANIMLAMALAR ---

typedef struct {
    uint8_t saat;
    uint8_t dakika;
    uint8_t saniye;
} Zaman;

// --- GLOBAL DEĞİŞKENLER ---

// Saati 12:34:56'dan başlatmak için
Zaman mevcut_zaman = {12, 34, 56}; 
// Sayacı başlatmak için bayrak. C# komutu geldiğinde 1 olur.
volatile uint8_t saat_sayaci_aktif = 0; 

// --- FONKSİYON PROTOTİPLERİ ---

void UART0_Init(void);
void SysTick_Init(void);
void zaman_guncelle(void);
void zaman_goster(void);
void UART0_Handler(void);
void SysTick_Handler(void);

// === UART Başlatma (PA0/PA1) ===
void UART0_Init(void)
{
    // Clock etkinleştirme
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    
    // UART Pinlerini (PA0=RX, PA1=TX) yapılandır
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    // UART konfigürasyonu (9600 Baud)
    UARTConfigSetExpClk(
        UART0_BASE, 
        SysCtlClockGet(), 
        9600, 
        (UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE)
    );

    // UART Alım (RX) kesmesini etkinleştir
    UARTIntEnable(UART0_BASE, UART_INT_RX);
    
    // NVIC'de UART0 kesmesini etkinleştir
    IntEnable(INT_UART0);
}

// === SysTick Başlatma (1 Saniyelik Kesme) ===
void SysTick_Init(void)
{
    // SysTick'i devre dışı bırak
    NVIC_ST_CTL_R = 0; 
    
    // Yükleme değeri (Sistem Saati / 1 Hz - 1)
    // lcd.c'deki PLL ayarına göre 80MHz olduğu varsayılmıştır.
    NVIC_ST_RELOAD_R = SysCtlClockGet() - 1; 
    
    // Sayaç değerini sıfırla
    NVIC_ST_CURRENT_R = 0;
    
    // Saat kaynağı: Sistem Saati, Kesme Etkin, SysTick Etkin
    NVIC_ST_CTL_R = NVIC_ST_CTL_CLK_SRC | NVIC_ST_CTL_INTEN | NVIC_ST_CTL_ENABLE; 
}

// === UART Kesme İşleyicisi: Komutu Alır ve Sayacı Başlatır ===
void UART0_Handler(void)
{
    uint32_t ui32Status;
    char veri;

    // Kesme durumunu oku ve temizle
    ui32Status = UARTIntStatus(UART0_BASE, true);
    UARTIntClear(UART0_BASE, ui32Status);

    // FIFO'daki tüm verileri işle
    while(UARTCharsAvail(UART0_BASE))
    {
        veri = UARTCharGet(UART0_BASE);     // Veriyi oku

        if (veri == 'S') // C#'tan gelen 'S' (Başlat) komutu
        {
            // Saati 12:34:56'ya ayarla
            mevcut_zaman.saat = 12;
            mevcut_zaman.dakika = 34;
            mevcut_zaman.saniye = 56;

            saat_sayaci_aktif = 1; // Sayacı başlat
            zaman_goster();        // Anında LCD'ye yaz
        }
    }
}

// === SysTick Kesme İşleyicisi: Saati İlerletir ===
void SysTick_Handler(void)
{
    if (saat_sayaci_aktif) // Sadece başlatma komutu geldiyse say
    {
        zaman_guncelle();
        zaman_goster();
    }
}

// === Saat Artırma Mantığı ===
void zaman_guncelle(void)
{
    mevcut_zaman.saniye++;
    if (mevcut_zaman.saniye > 59)
    {
        mevcut_zaman.saniye = 0;
        mevcut_zaman.dakika++;
        if (mevcut_zaman.dakika > 59)
        {
            mevcut_zaman.dakika = 0;
            mevcut_zaman.saat++;
            if (mevcut_zaman.saat > 23)
            {
                mevcut_zaman.saat = 0; // 24 saat formatı
            }
        }
    }
}

// === LCD'ye Yazdırma Fonksiyonu ===
void zaman_goster(void)
{
    // HH:MM:SS formatı için string
    char saat_str[9]; 
    
    // Zamanı string'e dönüştür (0 ile doldurarak iki haneli)
    sprintf(saat_str, "%02d:%02d:%02d", 
            mevcut_zaman.saat, 
            mevcut_zaman.dakika, 
            mevcut_zaman.saniye);

    // lcd.h'deki fonksiyonları çağırıyoruz:
    LCD_SetCursor(0, 0); // 1. Satır, 1. Sütun
    LCD_String(saat_str); 
}

// === ANA FONKSİYON ===
int main(void)
{
    // 1. LCD'yi Başlat (lcd.c'deki bu fonksiyon, saat ayarlamasını da yapar)
    LCD_Init();
    
    // 2. UART ve SysTick'i Başlat
    UART0_Init();
    SysTick_Init();
    
    // 3. Global kesmeleri etkinleştir
    IntMasterEnable();
    
    // 4. Başlangıçta ayarlanmış saati LCD'ye yaz
    zaman_goster(); 

    // 5. Ana Döngü (tüm kritik işlemler kesmelerle yapılır)
    while(1)
    {
        // Sonsuz döngü.
    }
}