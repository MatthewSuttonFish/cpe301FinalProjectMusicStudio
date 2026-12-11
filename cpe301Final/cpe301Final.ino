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
volatile unsigned char* pinB = (unsigned char*) 0x23;
volatile unsigned char* portDDRH = (unsigned char*) 0x101;
volatile unsigned char* portH = (unsigned char*) 0x102;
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

void myDelay(unsigned int hz) {
  *myTCCR1B &= 0xF8;
  unsigned long ticks = 16000000UL / ((unsigned long)hz * 2 * 64);
  *myTCNT1 = (unsigned int)(65536UL - ticks); 

  *myTCCR1B |= 0x03;
  while ((*myTIFR1 & 0x01)==0);

  *myTCCR1B &= 0xF8;
  *myTIFR1 |= 0x01;
}

int state = 0; //0 is off, 1 is idle 1, 2 is idle 2, 3 is idle 3, 4 is idle 4, 5 is active 1, 6 is active 2, 7 is error
int idle1state = 0; //0 is record, 1 is play, 2 is make
int idle3state = 0; //0 is song1,1 is song2,...
int selectedSong = 0; //same as above
int idle4state = 0; //0 is note1,1 is note2,...

void setup() {
  *portDDRB &= 0xEF; //reset button is port 10
  *portDDRB &= 0x7F; //on button is port 13
  *portDDRH &= 0xFB; //off button is port 6

  lcd.begin(16, 2); // set up the number of columns and rows

}

void loop() {
  switch(state){
    case 0: //off, wait for on button press then go to state 1
      while((*pinB & 0x80) != 0x80){}
      myDelay(100);
      while((*pinB & 0x80) == 0x80){}
      state++;
    case 1: //idle 1, choose whether to record, view songs or put in notes manually
      //display menu things based on idle1state global variable
      //check for keypad inputs, change idle1 state or go to another state
      
      

    case 2: //idle 2, recording with mic
      //display recording...
      //call record method
      //save in song 1

    case 3: //idle 3, selecting song
      //display song1,song2,song3, song4 based on idle3state global variable
      //check for keypad inputs, change idle3state or go to active 2 when song selected

    case 4: //idle 4, manual note input
      //display notes based on idle4state global variable
      //check for keypad inputs again, change idle4state or change notes or 

    case 5:

    case 6:

    case 7:


  }
}

void displayIdle1(){
  lcd.setCursor(0, 0); // move cursor to (0, 0)
  lcd.print("rec play make"); //print message at (0, 0)
}
