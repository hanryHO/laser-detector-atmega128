/*
 * I2C.c — ATmega128 TWI(I2C) 마스터 송신
 */
#include "I2C.h"

void I2C_Init(void)
{
    I2C_DDR |= (1<<I2C_SCL) | (1<<I2C_SDA);   // SCL, SDA 출력
    TWBR = 72;      // SCL = F_CPU / (16 + 2·TWBR) = 12 MHz / 160 = 75 kHz
}

void I2C_Start(void)
{
    TWCR = (1<<TWINT) | (1<<TWSTA) | (1<<TWEN);   // START 조건 전송
    while (!(TWCR & (1<<TWINT)));                 // 전송 완료(TWINT) 대기
}

void I2C_TxData(uint8_t data)
{
    TWDR = data;                                  // 주소(SLA+W) 또는 데이터
    TWCR = (1<<TWINT) | (1<<TWEN);                // 전송 시작
    while (!(TWCR & (1<<TWINT)));                 // 전송 + ACK/NACK 수신 대기
}

void I2C_Stop(void)
{
    TWCR = (1<<TWINT) | (1<<TWEN) | (1<<TWSTO);   // STOP 조건 전송
}

/* 1바이트 전송: START → 장치 주소+W → 데이터 → STOP */
void I2C_TxByte(uint8_t devAddr_RW, uint8_t data)
{
    I2C_Start();
    I2C_TxData(devAddr_RW);
    I2C_TxData(data);
    I2C_Stop();
}
