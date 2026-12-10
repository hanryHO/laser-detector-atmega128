#define F_CPU 12000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include "I2C.h"
#include "i2c_lcd.h"

/* 조도 히스테리시스 임계값 */
#define CDS_TH_UP           140
#define CDS_TH_DOWN         120

/* LED/부저 깜박임(토글) 기준 */
#define BLINK_INTERVAL      500

/* 버튼 디바운스(타이머 틱 기준) */
#define BTN_DEBOUNCE_TICKS  7

/* ===== 전역 상태 변수 ===== */
volatile unsigned char systemOn = 0;        // 0=OFF, 1=ON
volatile unsigned char sensorMode = 1;      // 1=MODE1, 2=MODE2
volatile unsigned char ledState = 0;        // MODE1 상태(0/1/2)

volatile unsigned int  cds0 = 0;            // ADC0 샘플
volatile unsigned int  cds1 = 0;            // ADC1 샘플
volatile unsigned char adcCh = 0;           // 0이면 ADC0, 1이면 ADC1

volatile unsigned int  blinkCount = 0;      // 깜박임 타이밍 카운터
volatile unsigned int  cdsBothCount = 0;    // MODE2: 두 센서 모두 어두움 전환 횟수

volatile unsigned char btn1 = 0;            // PE5(INT5) MODE2 버튼(1=눌림)
volatile unsigned char btn2 = 0;            // PE4(INT4) MODE1 버튼(1=눌림)
volatile unsigned char debounceTimer = 0;   // 버튼 디바운스 타이머(0일 때만 새 입력 처리)

/* ===== LCD ===== */
void lcdOff(void)
{
    LCDWriteStringXY(0,0,"                ");
    LCDWriteStringXY(1,0,"                ");
}

void lcdUpdate(unsigned char sys, unsigned char mode, unsigned char state, unsigned int count)
{
    char b[17];

    if(!sys)
    {
        lcdOff();
        return;
    }

    if(mode==1) LCDWriteStringXY(0,0,"Sensor: MODE1   ");
    else        LCDWriteStringXY(0,0,"Sensor: MODE2   ");

    if(mode==1)
    {
        if(state==0)      LCDWriteStringXY(1,0,"Safe            ");
        else if(state==1) LCDWriteStringXY(1,0,"Caution         ");
        else              LCDWriteStringXY(1,0,"Warning         ");
    }
    else
    {
        sprintf(b,"Detection:%5u",count);
        LCDWriteStringXY(1,0,b);
    }
}

/* MODE 전환/시스템 ON 시 공통 초기화 */
void resetMode(void)
{
    ledState = 0;
    blinkCount = 0;
    cdsBothCount = 0;
    adcCh = 0;

    ADMUX = 0x40;      // AVCC 기준, ADC0 선택
    PORTE = 0x31;      // 경고 출력 초기 + 버튼 풀업 유지(PE4/PE5)

    lcdUpdate(systemOn, sensorMode, ledState, cdsBothCount);
}

/* 버튼 이벤트 처리(동시=토글, 단일=모드 전환) */
void handleButton(void)
{
    static unsigned char prev = 0;
    static unsigned char bothHand = 0;
    unsigned char btn = 0;

    if(btn1) btn |= 0x02;   // MODE2 버튼
    if(btn2) btn |= 0x01;   // MODE1 버튼

    /* 두 버튼 동시 눌림: 시스템 ON/OFF 토글(한 번만) */
    if(btn == 3)
    {
        if(!bothHand && !debounceTimer)
        {
            systemOn ^= 1;

            if(systemOn)
            {
                PORTA |= 0x03;     // 상태 LED ON
                sensorMode = 1;    // 기본 MODE1
                resetMode();
            }
            else
            {
                PORTA &= 0xFC;     // 상태 LED OFF
                PORTE = 0x30;      // 출력 정리(버튼 풀업 유지)
                cdsBothCount = 0;
                lcdUpdate(systemOn, sensorMode, ledState, cdsBothCount);
            }

            debounceTimer = BTN_DEBOUNCE_TICKS;
            bothHand = 1;
        }

        prev = btn;
        return;
    }
    else
    {
        bothHand = 0;
    }

    /* 디바운스 중이면 입력 해석 스킵 */
    if(debounceTimer)
    {
        prev = btn;
        return;
    }

    /* 단일 버튼: MODE 전환(눌림 엣지에서만) */
    if(btn == 2 && !prev)
    {
        if(systemOn)
        {
            sensorMode = 2;
            resetMode();
        }
        debounceTimer = BTN_DEBOUNCE_TICKS;
    }
    else if(btn == 1 && !prev)
    {
        if(systemOn)
        {
            sensorMode = 1;
            resetMode();
        }
        debounceTimer = BTN_DEBOUNCE_TICKS;
    }

    prev = btn;
}


/* MODE1: 단계별 경고(LED/부저 포함) */
void ledMode1(unsigned char d0, unsigned char d1)
{
    /* d0, d1: 1=어두움(레이저 차단), 0=밝음(정상 수신) */

    if(d0 && d1)
    {
        /* WARNING 진입: 두 레이저 모두 차단 */
        if(ledState != 2)
        {
            ledState = 2;
            blinkCount = 0;
            PORTE = 0x30;  // 출력 초기화 후 토글 준비
            lcdUpdate(systemOn, sensorMode, ledState, cdsBothCount);
        }
    }
    else
    {
        /* CAUTION 진입: 한쪽만 차단 (SAFE 상태에서만 올라감) */
        unsigned char one = (d0 != d1);
        if(one && ledState == 0)
        {
            ledState = 1;
            blinkCount = 0;
            PORTE = 0x30;
            lcdUpdate(systemOn, sensorMode, ledState, cdsBothCount);
        }
    }

    /* 상태별 출력 */
    if(ledState == 0)
    {
        PORTE = 0x31;      // SAFE: PE0 점등
        blinkCount = 0;
    }
    else if(ledState == 1)
    {
        if(blinkCount > BLINK_INTERVAL)
        {
            PORTE ^= 0x02; // CAUTION: PE1 깜박임
            blinkCount = 0;
        }
    }
    else
    {
        if(blinkCount > BLINK_INTERVAL)
        {
            PORTE ^= 0x0C; // WARNING: PE2/PE3(LED+부저) 깜박임
            blinkCount = 0;
        }
    }
}

/* MODE2: 두 레이저가 동시에 차단된 횟수 카운트 */
void ledMode2(unsigned char d0, unsigned char d1)
{
    unsigned char bothDark  = (d0 && d1);
    unsigned char bright0   = !d0;
    unsigned char bright1   = !d1;
    unsigned char oneBright = (bright0 != bright1);
    static unsigned char prevBothDark = 0;

    /* 두 센서 모두 어두워지는 순간(상승 엣지)에만 1 증가 */
    if(bothDark && !prevBothDark)
    {
        cdsBothCount++;
        blinkCount = 0;
        PORTE = 0x30;
        lcdUpdate(systemOn, sensorMode, ledState, cdsBothCount);
    }
    prevBothDark = bothDark;

    if(bright0 && bright1)
    {
        PORTE = 0x31;      // 둘 다 밝음: PE0 점등
        blinkCount = 0;
    }
    else if(oneBright)
    {
        PORTE = 0x32;      // 한쪽만 밝음: PE1 점등
        blinkCount = 0;
    }
    else
    {
        if(blinkCount > BLINK_INTERVAL)
        {
            PORTE ^= 0x0C; // 둘 다 어두움: PE2/PE3 깜박임
            blinkCount = 0;
        }
    }
}

/* ===== 인터럽트 ===== */

/* 버튼: 양쪽 엣지 인터럽트에서 현재 눌림 상태만 기록 (해석은 타이머에서) */
ISR(INT4_vect) { btn2 = ((PINE & 0x10) == 0); }   // PE4: MODE1 버튼
ISR(INT5_vect) { btn1 = ((PINE & 0x20) == 0); }   // PE5: MODE2 버튼

/* 타이머0 오버플로(약 0.67 ms 주기): 디바운스 카운트 + 버튼 처리 + ADC 변환 시작 */
ISR(TIMER0_OVF_vect)
{
    TCNT0 = 0x06;                      // 256 - 6 = 250 카운트
    if(debounceTimer > 0) debounceTimer--;
    handleButton();
    if(systemOn) ADCSRA |= 0x40;       // ADSC: 변환 시작
}

/* ADC 변환 완료: ADC0/ADC1을 번갈아 읽고 히스테리시스로 밝음/어두움 판정 */
ISR(ADC_vect)
{
    if(!systemOn) return;

    if(adcCh == 0)
    {
        cds0 = ADCW;
        ADMUX = 0x41;                  // 다음 변환은 ADC1
        adcCh = 1;
    }
    else
    {
        cds1 = ADCW;
        ADMUX = 0x40;                  // 다음 변환은 ADC0
        adcCh = 0;
    }

    blinkCount++;

    /* 히스테리시스: 140 이상이면 어두움, 120 이하로 내려와야 다시 밝음 */
    static unsigned char cds0Dark = 0, cds1Dark = 0;

    if(!cds0Dark) { if(cds0 >= CDS_TH_UP)   cds0Dark = 1; }
    else          { if(cds0 <= CDS_TH_DOWN) cds0Dark = 0; }

    if(!cds1Dark) { if(cds1 >= CDS_TH_UP)   cds1Dark = 1; }
    else          { if(cds1 <= CDS_TH_DOWN) cds1Dark = 0; }

    unsigned char d0 = cds0Dark;
    unsigned char d1 = cds1Dark;

    if(sensorMode == 1) ledMode1(d0, d1);
    else                ledMode2(d0, d1);
}

/* ===== main ===== */
int main(void)
{
    DDRA  = 0x03;      // PA0, PA1: 상태 LED 출력
    DDRE  = 0xCF;      // PE4, PE5 입력(버튼), 나머지 출력
    PORTE = 0x30;      // 버튼 풀업

    LCDInit();
    lcdOff();

    /* 외부 인터럽트 INT4/INT5: 양쪽 엣지 */
    EICRB = (EICRB & 0xC0) | 0x15;
    EIMSK |= 0x30;

    /* 타이머0: 분주 32, TCNT0=6 → 12 MHz / 32 / 250 = 1.5 kHz 오버플로 */
    TCCR0 = 0x03;
    TCNT0 = 0x06;
    TIMSK = 0x01;

    /* ADC: AVCC 기준, ADC0, 활성화 + 변환 완료 인터럽트, 분주 128 */
    ADMUX  = 0x40;
    ADCSRA = 0xDF;

    sei();
    while(1) { }       // 모든 처리는 인터럽트에서 수행
}
