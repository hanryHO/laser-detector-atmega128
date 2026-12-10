/*
 * i2c_lcd.h — PCF8574 I2C 백팩을 단 16x2 문자 LCD(HD44780) 4비트 모드 드라이버
 *
 * PCF8574 출력 비트 → LCD 핀
 *   P0 = RS, P1 = RW, P2 = EN, P3 = 백라이트, P4~P7 = D4~D7
 */
#ifndef I2C_LCD_H_
#define I2C_LCD_H_

#ifndef F_CPU
#define F_CPU 12000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include "I2C.h"

#define LCD_RS          0
#define LCD_RW          1
#define LCD_ENABLE      2
#define LCD_BACKLIGHT   3

#define COMMAND_DISPLAY_CLEAR       0x01
#define COMMAND_ENTRY_MODE_SET      0x06    // 커서 오른쪽 이동, 화면 이동 없음
#define COMMAND_DISPLAY_OFF         0x08
#define COMMAND_DISPLAY_ON          0x0C    // 화면 ON, 커서 OFF
#define COMMAND_FUNCTION_SET_4BIT   0x28    // 4비트, 2줄, 5x8 글꼴

void LCDInit(void);
void LCDWriteCommand(uint8_t cmdData);
void LCDWriteData(uint8_t charData);
void LCDWriteString(char *string);
void LCDGoToXY(uint8_t row, uint8_t col);
void LCDWriteStringXY(uint8_t row, uint8_t col, char *string);
void LCD_BackLightOn(void);
void LCD_BackLightOff(void);

#endif /* I2C_LCD_H_ */
