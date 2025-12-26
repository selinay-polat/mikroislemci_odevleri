// lcd.c

#include "lcd.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"

// --- YARDIMCI FONKSİYONLAR ---

/**
 * @brief Milisaniye cinsinden gecikme sağlar.
 */
void Gecikme_ms(uint32_t ms)
{
    // Sistem saatine göre yaklaşık ms cinsinden gecikme sağlar.
    SysCtlDelay(ms * (SysCtlClockGet() / 3000));
}

/**
 * @brief LCD'nin 4 veri pini (D4-D7) üzerinden 4-bitlik (nibble) veri gönderir.
 * @param data: Gönderilecek 8-bit verinin üst 4 biti (D7-D4).
 */
void LCD_Write_Nibble(uint8_t data)
{
    uint8_t pin_data = 0;

    // Sadece veri pinlerini sıfırla
    GPIOPinWrite(LCD_PORT_BASE, D4 | D5 | D6 | D7, 0x00);

    // Veriyi (D7-D4) pinlere maskeleme ile yaz
    if (data & 0x10) pin_data |= D4;
    if (data & 0x20) pin_data |= D5;
    if (data & 0x40) pin_data |= D6;
    if (data & 0x80) pin_data |= D7;

    GPIOPinWrite(LCD_PORT_BASE, D4 | D5 | D6 | D7, pin_data);

    // Enable darbesi (Darbe süresi 450ns'den fazla olmalıdır)
    GPIOPinWrite(LCD_PORT_BASE, EN, EN);
    Gecikme_ms(1);
    GPIOPinWrite(LCD_PORT_BASE, EN, 0);
}

/**
 * @brief LCD'ye komut gönderir (RS=0).
 */
void LCD_Command(uint8_t cmd)
{
    GPIOPinWrite(LCD_PORT_BASE, RS, 0); // RS = LOW (Komut)

    // Yüksek nibble gönder (D7-D4)
    LCD_Write_Nibble(cmd & 0xF0);

    // Düşük nibble gönder (Sola kaydırılarak D7-D4 pozisyonuna getirilir)
    LCD_Write_Nibble((cmd & 0x0F) << 4);

    Gecikme_ms(5); // Komutun tamamlanması için bekle
}

/**
 * @brief LCD'ye veri (karakter) gönderir (RS=1).
 */
void LCD_Data(uint8_t data)
{
    GPIOPinWrite(LCD_PORT_BASE, RS, RS); // RS = HIGH (Veri)

    // Yüksek nibble gönder
    LCD_Write_Nibble(data & 0xF0);

    // Düşük nibble gönder
    LCD_Write_Nibble((data & 0x0F) << 4);

    Gecikme_ms(1); // Kısa bekleme
}

// --- ANA FONKSİYONLAR ---

/**
 * @brief LCD'yi başlatma fonksiyonu.
 */
void LCD_Init(void)
{
    // Sistem Saatini Ayarla (Varsayılan olarak 16MHz)
    SysCtlClockSet(SYSCTL_SYSDIV_4 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);

    // Port B'yi Etkinleştir
    SysCtlPeripheralEnable(LCD_PERIPHERAL);

    // Pinleri Çıkış Olarak Ayarla (R/W pini GND'ye sabitlenmelidir)
    GPIOPinTypeGPIOOutput(LCD_PORT_BASE, ALL_PINS);

    // --- BAŞLATMA SIRASI (4-bit Mod) ---
    Gecikme_ms(20); // Güç açıldıktan sonra > 15ms bekle

    // 1. Aşama: 8-bit/4-bit geçişi için 0x30'lar
    GPIOPinWrite(LCD_PORT_BASE, RS | EN, 0); // RS ve EN LOW
    GPIOPinWrite(LCD_PORT_BASE, D4 | D5 | D6 | D7, D4 | D5); // 0x30

    GPIOPinWrite(LCD_PORT_BASE, EN, EN); Gecikme_ms(1); GPIOPinWrite(LCD_PORT_BASE, EN, 0);
    Gecikme_ms(5);

    GPIOPinWrite(LCD_PORT_BASE, EN, EN); Gecikme_ms(1); GPIOPinWrite(LCD_PORT_BASE, EN, 0);
    Gecikme_ms(1);

    // 2. Aşama: 4-bit modu seç
    GPIOPinWrite(LCD_PORT_BASE, D4 | D5 | D6 | D7, D5); // 0x20
    GPIOPinWrite(LCD_PORT_BASE, EN, EN); Gecikme_ms(1); GPIOPinWrite(LCD_PORT_BASE, EN, 0);
    Gecikme_ms(1);

    // 3. Aşama: Temel Konfigürasyonlar (Artık LCD_Command kullanılabilir)
    LCD_Command(LCD_FUNCTIONSET | 0x08);      // 4-bit, 2 satır, 5x7 Font (0x28)
    LCD_Command(LCD_DISPLAYCONTROL | LCD_DISPLAYON); // Ekran AÇIK, İmleç KAPALI, Yanıp Sönme KAPALI (0x0C)
    LCD_Command(LCD_CLEARDISPLAY);            // Ekranı Temizle
    Gecikme_ms(5);
    LCD_Command(LCD_ENTRYMODESET | LCD_ENTRYLEFT); // Entry Mod: Sağa kaydır, Ekran Kaydırma Kapalı (0x06)
}

/**
 * @brief LCD'ye string yazar.
 */
void LCD_String(const char *str)
{
    while (*str)
    {
        LCD_Data(*str++);
    }
}

/**
 * @brief İmleci belirtilen konuma ayarlar.
 */
void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t address;

    // 1. satır adresi 0x00 - 0x0F
    if (row == 0)
    {
        address = 0x00 + col;
    }
    // 2. satır adresi 0x40 - 0x4F
    else if (row == 1)
    {
        address = 0x40 + col;
    }
    else
    {
        // Geçersiz satır
        return;
    }

    LCD_Command(LCD_SETDDRAMADDR | address); // 0x80 (DDRAM Adresini Ayarla) + Adres
 }