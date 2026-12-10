/*
 * i2c_lcd.c — PCF8574 I2C 백팩 16x2 문자 LCD 4비트 모드 드라이버
 */
#include "i2c_lcd.h"

#define LCD_DEV_ADDR_W (0x27<<1)    // PCF8574 주소 0x27 + Write

static uint8_t I2C_LCD_Data;        // PCF8574 출력 상태 (RS/RW/EN/백라이트/D4~D7)

static void LCDCommandMode(void) { I2C_LCD_Data &= ~(1<<LCD_RS); }   // RS = 0
static void LCDDataMode(void)    { I2C_LCD_Data |=  (1<<LCD_RS); }   // RS = 1
static void LCDWriteMode(void)   { I2C_LCD_Data &= ~(1<<LCD_RW); }   // RW = 0 (쓰기)

/* EN 핀을 0 → 1 → 0 으로 펄스해 LCD가 데이터를 읽게 한다 */
static void LCDEnable(void)
{
    I2C_LCD_Data &= ~(1<<LCD_ENABLE);
    I2C_TxByte(LCD_DEV_ADDR_W, I2C_LCD_Data);
    I2C_LCD_Data |= (1<<LCD_ENABLE);
    I2C_TxByte(LCD_DEV_ADDR_W, I2C_LCD_Data);
    I2C_LCD_Data &= ~(1<<LCD_ENABLE);
    I2C_TxByte(LCD_DEV_ADDR_W, I2C_LCD_Data);

    _delay_us(1800);    // 명령 처리 시간 (짧으면 글자가 깨짐)
}

/* 8비트 값을 상위 4비트 → 하위 4비트 순서로 나눠 보낸다 */
static void LCD_SendData4bit(uint8_t data)
{
    I2C_LCD_Data = (I2C_LCD_Data & 0x0f) | (data & 0xf0);
    LCDEnable();
    I2C_LCD_Data = (I2C_LCD_Data & 0x0f) | ((data & 0x0f)<<4);
    LCDEnable();
}

void LCD_BackLightOn(void)
{
    I2C_LCD_Data |= (1<<LCD_BACKLIGHT);
    I2C_TxByte(LCD_DEV_ADDR_W, I2C_LCD_Data);
}

void LCD_BackLightOff(void)
{
    I2C_LCD_Data &= ~(1<<LCD_BACKLIGHT);
    I2C_TxByte(LCD_DEV_ADDR_W, I2C_LCD_Data);
}

void LCDWriteCommand(uint8_t cmdData)
{
    LCDCommandMode();
    LCDWriteMode();
    LCD_SendData4bit(cmdData);
}

void LCDWriteData(uint8_t charData)
{
    LCDDataMode();
    LCDWriteMode();
    LCD_SendData4bit(charData);
}

/* HD44780 4비트 모드 초기화 순서 */
void LCDInit(void)
{
    I2C_Init();

    _delay_ms(20);
    LCDWriteCommand(0x03);
    _delay_ms(5);
    LCDWriteCommand(0x03);
    _delay_ms(1);
    LCDWriteCommand(0x03);
    LCDWriteCommand(0x02);
    LCDWriteCommand(COMMAND_FUNCTION_SET_4BIT);
    LCDWriteCommand(COMMAND_DISPLAY_OFF);
    LCDWriteCommand(COMMAND_DISPLAY_CLEAR);
    LCDWriteCommand(COMMAND_ENTRY_MODE_SET);
    LCDWriteCommand(COMMAND_DISPLAY_ON);
    LCD_BackLightOn();
}

void LCDWriteString(char *string)
{
    for(uint8_t i = 0; string[i]; i++)
    {
        LCDWriteData(string[i]);
    }
}

/* row: 0~1, col: 0~15 → DDRAM 주소 설정 */
void LCDGoToXY(uint8_t row, uint8_t col)
{
    col %= 16;
    row %= 2;

    uint8_t address = (0x40 * row) + col;
    LCDWriteCommand(0x80 + address);
}

void LCDWriteStringXY(uint8_t row, uint8_t col, char *string)
{
    LCDGoToXY(row, col);
    LCDWriteString(string);
}
