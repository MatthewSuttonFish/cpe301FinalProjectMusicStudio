#include <LiquidCrystal.h>//lcd library
#include <Keypad.h>//keypad library

#define RDA 0x80
#define TBE 0x20 

// UART Pointers
volatile unsigned char *myUCSR0A  = (unsigned char*)0x00C0;
volatile unsigned char *myUCSR0B  = (unsigned char*)0x00C1;
volatile unsigned char *myUCSR0C  = (unsigned char*)0x00C2;
volatile unsigned int  *myUBRR0   = (unsigned int*)0x00C4;
volatile unsigned char *myUDR0    = (unsigned char*)0x00C6;
// GPIO Pointers
volatile unsigned char *portB     = (unsigned char*)0x25;
volatile unsigned char *portDDRB  = (unsigned char*)0x24;
// Timer Pointers
volatile unsigned char *myTCCR1A  = (unsigned char*)0x80;
volatile unsigned char *myTCCR1B  = (unsigned char*)0x81;
volatile unsigned char *myTCCR1C  = (unsigned char*)0x82;
volatile unsigned char *myTIMSK1  = (unsigned char*)0x6F;
volatile unsigned char *myTIFR1   = (unsigned char*)0x36;
volatile unsigned int  *myTCNT1   = (unsigned int*)0x84;


//-------
//keypad setup code

const int ROW_NUM = 4;
const int COLUMN_NUM = 4;

char keys[ROW_NUM][COLUMN_NUM] = {
  {'1','2','3', 'A'},
  {'4','5','6', 'B'},
  {'7','8','9', 'C'},
  {'*','0','#', 'D'}
};

byte pin_rows[ROW_NUM] = {48, 46, 44, 42};
byte pin_column[COLUMN_NUM] = {40, 38, 36, 34};

Keypad keypad = Keypad( makeKeymap(keys), pin_rows, pin_column, ROW_NUM, COLUMN_NUM );
//---------


//--------
//lcd setup code
const int RS = 11, EN = 12, D4 = 2, D5 = 3, D6 = 4, D7 = 5;
int right=0,up=0;
int dir1=0,dir2=0;
//follow this formatting for customChars of every letter
// byte customChar[8] = {
//   0b00000,
//   0b01010,
//   0b11111,
//   0b11111,
//   0b01110,
//   0b00100,
//   0b00000,
//   0b00000
// };

// byte customChar2[8] = {
//   0b00000,
//   0b00000,
//   0b01110,
//   0b01110,
//   0b01110,
//   0b00000,
//   0b00000,
//   0b00000
// };
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);
//------------

//ticks that correspond to each note
unsigned int ticks[7]= {142,127,120,106,95,90,80};
unsigned char input[7]= {'A','B','C','D','E','F','G'};

//timer definitions
unsigned int currentTicks = 65535;
unsigned char timer_running = 0;

//timer setup
void setup_timer_regs()
{
  *myTCCR1A= 0x00;
  *myTCCR1B= 0X00;
  *myTCCR1C= 0x00;
  
  *myTIFR1 |= 0x01;
  
  *myTIMSK1 |= 0x01;
}

//timer overflow isr
ISR(TIMER1_OVF_vect)
{
  *myTCCR1B &=0xF8;

  *myTCNT1 =  (unsigned int) (65535 -  (unsigned long) (currentTicks));
  
  *myTCCR1B |= 0x04;
  
  if(currentTicks != 65535)
  {
    
    *portB ^= 0x40;
  }
}

/*
 * UART FUNCTIONS
 */
void U0Init(int U0baud)
{
  unsigned long FCPU = 16000000;
  unsigned int tbaud;
  tbaud = (FCPU / 16 / U0baud - 1);

  *myUCSR0A = 0x20;
  *myUCSR0B = 0x18;
  *myUCSR0C = 0x06;
  *myUBRR0 = tbaud;
}
unsigned char kbhit()
{
  return *myUCSR0A & RDA;
}
unsigned char getChar()
{
   return *myUDR0;
}
void putChar(unsigned char U0pdata)
{
 while ((*myUCSR0A & TBE) == 0) {
 }
*myUDR0 = U0pdata;
}


void setup() {
  
}

void loop() {

}
