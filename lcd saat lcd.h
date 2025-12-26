// lcd.h

#ifndef LCD_H
#define LCD_H

#include <stdint.h>
#include <stdbool.h>
#include "driverlib/gpio.h" // TivaWare GPIO fonksiyonları için

// --- PIN TANIMLAMALARI ---
// LCD Kontrol ve Veri pinlerinin bağlı olduğu GPIO Portu
#define LCD_PORT_BASE       GPIO_PORTB_BASE
#define LCD_PERIPHERAL      SYSCTL_PERIPH_GPIOB

// Pinler
#define RS                  GPIO_PIN_0 // Register Select
#define EN                  GPIO_PIN_1 // Enable
#define D4                  GPIO_PIN_4
#define D5                  GPIO_PIN_5
#define D6                  GPIO_PIN_6
#define D7                  GPIO_PIN_7

#define ALL_PINS            (RS | EN | D4 | D5 | D6 | D7)


// --- LCD KOMUTLARI (Yaygın Olanlar) ---
#define LCD_CLEARDISPLAY    0x01
#define LCD_RETURNHOME      0x02
#define LCD_ENTRYMODESET    0x04
#define LCD_DISPLAYCONTROL  0x08
#define LCD_CURSORSHIFT     0x10
#define LCD_FUNCTIONSET     0x20
#define LCD_SETDDRAMADDR    0x80

// Entry mode bayrakları
#define LCD_ENTRYLEFT       0x02
#define LCD_ENTRYSHIFTDEC   0x00

// Display Control bayrakları
#define LCD_DISPLAYON       0x04
#define LCD_CURSORON        0x02
#define LCD_BLINKON         0x01


// --- FONKSİYON BİLDİRİMLERİ ---
/**
 * @brief Milisaniye cinsinden gecikme sağlar.
 * @param ms: Gecikme süresi (milisaniye)
 */
void Gecikme_ms(uint32_t ms);

/**
 * @brief LCD'yi 4-bit modda başlatır ve temel ayarları yapar.
 */
void LCD_Init(void);

/**
 * @brief LCD'ye tek bir komut baytı gönderir.
 * @param cmd: Gönderilecek komut baytı.
 */
void LCD_Command(uint8_t cmd);

/**
 * @brief LCD'ye tek bir karakter (veri) baytı gönderir.
 * @param data: Gönderilecek karakter (ASCII).
 */
void LCD_Data(uint8_t data);

/**
 * @brief LCD'ye bir karakter dizisi (string) yazar.
 * @param str: Yazılacak null-terminated karakter dizisi.
 */
void LCD_String(const char *str);

/**
 * @brief İmlecin konumunu ayarlar.
 * @param row: Satır numarası (0 veya 1).
 * @param col: Sütun numarası (0-15).
 */
void LCD_SetCursor(uint8_t row, uint8_t col);




#endif // LCD_H