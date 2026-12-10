/*
 * I2C.h — ATmega128 TWI(I2C) 마스터 송신
 */
#ifndef I2C_H_
#define I2C_H_

#include <avr/io.h>

#define I2C_DDR   DDRD
#define I2C_SCL   PD0       // ATmega128 SCL
#define I2C_SDA   PD1       // ATmega128 SDA

void I2C_Init(void);
void I2C_Start(void);
void I2C_TxData(uint8_t data);
void I2C_Stop(void);
void I2C_TxByte(uint8_t devAddr_RW, uint8_t data);

#endif /* I2C_H_ */
