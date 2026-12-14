//Matthew Sutton, Martin Moody, Antonio Escobar Rodriguez
//banned libraries: pinmode,digitalread,digitalwrite,delay,serial library,analogread

#include <LiquidCrystal.h> //lcd library
#include <Keypad.h> //keypad library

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
volatile unsigned char* pinH = (unsigned char*) 0x100;
// Timer Pointers
volatile unsigned char *myTCCR1A  = (unsigned char*)0x80;
volatile unsigned char *myTCCR1B  = (unsigned char*)0x81;
volatile unsigned char *myTCCR1C  = (unsigned char*)0x82;
volatile unsigned char *myTIMSK1  = (unsigned char*)0x6F;
volatile unsigned char *myTIFR1   = (unsigned char*)0x36;
volatile unsigned int  *myTCNT1   = (unsigned int*)0x84;
// Analog Pointers
volatile unsigned char* my_ADMUX = (unsigned char*) 0x7C;
volatile unsigned char* my_ADCSRB = (unsigned char*) 0x7B;
volatile unsigned char* my_ADCSRA = (unsigned char*) 0x7A;
volatile unsigned int* my_ADC_DATA = (unsigned int*) 0x78;

volatile unsigned char* myTCCR3A = (unsigned char*)0x90;
volatile unsigned char* myTCCR3B = (unsigned char*)0x91;
volatile unsigned int*  myTCNT3  = (unsigned int*)0x94;
volatile unsigned char* myTIFR3  = (unsigned char*)0x38;

volatile unsigned char* myDDRD  = (unsigned char*) 0x2A;
volatile unsigned char* myPORTD = (unsigned char*) 0x2B;

volatile unsigned char* portDDRA = (unsigned char*) 0x21;
volatile unsigned char* portA    = (unsigned char*) 0x22;
volatile unsigned char* pinA     = (unsigned char*) 0x20;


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
const int RS = 11, EN = 12, D4 = 5, D5 = 4, D6 = 3, D7 = 2;
int right=0,up=0;
int dir1=0,dir2=0;
byte customChar2[8] = {
  0b00000,
  0b00000,
  0b01110,
  0b01110,
  0b01110,
  0b00000,
  0b00000,
  0b00000
};
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);
//------------

//ticks that correspond to each note
unsigned int ticks[8]= {142,127,120,106,95,90,80,0};
unsigned char input[8]= {'A','B','C','D','E','F','G','Q'};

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

char currentSong[16] = {'Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q'};
char songs[4][16] = {{'Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q'},
{'Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q'},
{'Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q'},
{'Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q','Q'}}; 
volatile int state = 0; //0 is off, 1 is idle 1, 2 is idle 2, 3 is idle 3, 4 is idle 4, 5 is active 1, 6 is active 2, 7 is error

void recordSong(){
  int threshold = 650;
  char test[16];

  for(int i = 0; i < 16; i++){
    int minimum = 1024;
    int maximum = 0;
    unsigned long timer = 0;
    const long record = 500;
    while(millis() - timer < record){
      if(checkReset() == 1 || checkOff() == 1){
        return;
      }

      timer = millis();
      
      int sound = adc_read('0');
      minimum = min(minimum, sound);
      maximum = max(maximum, sound);
    }

    int delta = 0;
    delta = maximum - minimum;
    
    if(delta > threshold){
      currentSong[i] = 'A';
    }
    else{
      currentSong[i] = 'Q';
    }

    if(delta >= 1023 || delta <= 0){
      state = 7;
      currentState();
      return;
    }
  }
}

//code for playing a note 

void playNote(char note){
  for(int i=0; i < 8; i++)
      {
        if(input[i] == note)
        {
          // set the ticks
          currentTicks = ticks[i];
          // if the timer is not already running, start it
          if(!timer_running)
          {
              // start the timer
              *myTCCR1B |= 0x04;
              // set the running flag
              timer_running = 1;
          }
      }
      }
}

//timer overflow isr
ISR(TIMER1_OVF_vect)
{
  *myTCCR1B &=0xF8;

  *myTCNT1 =  (unsigned int) (65535 -  (unsigned long) (currentTicks));
  
  *myTCCR1B |= 0x04;
  
  if(currentTicks != 65535)
  {
    
    *portH ^= 0x10;
  }
}

/*
 * UART FUNCTIONS
 */
void U0init(int U0baud)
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
void putString(const char* str) 
{
  for (int i = 0; str[i] != '\0'; i++) {
    putChar(str[i]);
  }
}

void myDelay(unsigned int hz) {
  *myTCCR3A = 0x00;
  *myTCCR3B = 0x00;
  unsigned long ticks = (unsigned long)hz * 625UL / 10UL;
  *myTCNT3 = (unsigned int)(65536UL - ticks);
  *myTIFR3 |= 0x01;

  *myTCCR3B = 0x04;
  while ((*myTIFR3 & 0x01) == 0);

  *myTCCR3B = 0x00;
  *myTIFR3 |= 0x01;
}

int idle4State = 0; //0 is note1,1 is note2,...
int songSlot = 0; //0 is song1, 1 is song2,...

void adc_init() 
{
  *my_ADCSRA |= 0b10000000;
  *my_ADCSRA &= 0b11011111;
  *my_ADCSRA &= 0b11110111;
  *my_ADCSRA &= 0b11111000;

  *my_ADCSRB &= 0b11110111;
  *my_ADCSRB &= 0b11111000;

  *my_ADMUX &= 0b01111111;
  *my_ADMUX |= 0b01000000;
  *my_ADMUX &= 0b11011111;
  *my_ADMUX &= 0b11100000;
}

unsigned int adc_read(unsigned char adc_channel_num) 
{
    *my_ADMUX &= 0b11100000;
    *my_ADCSRB &= 0b11011111;
    *my_ADMUX |= 0b00000001;
    *my_ADCSRA |= 0b01000000;

  while((*my_ADCSRA & 0x40) != 0);
  
  unsigned int val = (*my_ADC_DATA & 0x03FF);
  return val;
}

int checkReset(){
  if((*pinB & 0x10) == 0x10){
    state = 1;
    currentState();
    return 1;
  }
  return 0;
}

int checkOff(){
  if((*pinH & 0x08) == 0x08){
    state = 0;
    currentState();
    return 1;
  }
  return 0;
}

void turnOn(){
  if(state == 0){
    state = 1;
    currentState();
  }
}

void ledSet(){
  *portA &= 0xF0;
  if(state == 0){
    *portA |= 0x01;
  }
  else if(state < 5){
    *portA |= 0x02;
  }
  else if(state == 5 || state == 6){
    *portA |= 0x04;
  }
  else if(state == 7){
    *portA |= 0x08;
  }
}

void currentState(){
  if(state == 0){
    putString("State: OFF\n");
  }
  if(state == 1){
    putString("State: IDLE 1\n");
  }
  if(state == 2){
    putString("State: IDLE 2\n");
  }
  if(state == 3){
    putString("State: IDLE 3\n");
  }
  if(state == 4){
    putString("State: IDLE 4\n");
  }
  else if(state == 5){
    putString("State: ACTIVE 1\n");
  }
  if(state == 1){
    putString("State: ACTIVE 2\n");
  }
  else if(state == 7){
    putString("State: ERROR\n");
  }
}

void setup() {
  U0init(9600);
  lcd.begin(16,2);
  lcd.clear();
  setup_timer_regs();
  *portDDRB &= 0xEF; //reset button is port 10
  *myDDRD &= 0xF7; //on button is port 18
  *portDDRH &= 0xF7; //off button is port 6
  *portDDRH |= 0x10; //buzzer is port 7
  lcd.createChar(2,customChar2);
  adc_init();
  attachInterrupt(digitalPinToInterrupt(18),turnOn,CHANGE);
  currentState();
}

void loop() {
  char key = 0;
  int buttonState = checkReset();
  buttonState = checkOff();
  buttonState = -1;
  ledSet();
  switch(state){
    case 0: //off, wait for on button press then go to state 1
      lcd.clear();
      break;

    case 1: //idle 1, choose whether to record, view songs or put in notes manually
      displayIdle1();
      key = keypad.getKey();
      if(key =='1'){
        state = 2;
        currentState();
      }
      else if(key == '2'){
        state = 3;
        currentState();
      }
      else if(key == '3'){
        state = 4;
        currentState();
      }
      myDelay(50);
      break;

    case 2: //idle 2, recording with mic
      displayRecording();
      recordSong();
      if(state != 7){
        state = 5;
      }
      currentState();
      break;

    case 3: //idle 3, selecting song
      displayIdle3();
      key = keypad.getKey();
      if(key == '1'){
        for(int i = 0; i < 16; i++){
          currentSong[i] = songs[0][i];
        }
        state = 6;
        currentState();
      }
      else if(key == '2'){
        for(int i = 0; i < 16; i++){
          currentSong[i] = songs[1][i];
        }
        state = 6;
        currentState();
      }
      else if(key == '3'){
        for(int i = 0; i < 16; i++){
          currentSong[i] = songs[2][i];
        }
        state = 6;
        currentState();
      }
      else if(key == '4'){
        for(int i = 0; i < 16; i++){
          currentSong[i] = songs[3][i];
        }
        state = 6;
        currentState();
      }
      break;

    case 4: //idle 4, manual note input
      //display notes based on idle4state global variable
      displayIdle4();
      //check for keypad inputs again, change idle4state or change notes or
      key = keypad.getKey();
      if(key == 'A'){
        currentSong[idle4State] = 'A';
      }
      else if(key == 'B'){
        currentSong[idle4State] = 'B';
      }
      else if(key == 'C'){
        currentSong[idle4State] = 'C';
      }
      else if(key == 'D'){
        currentSong[idle4State] = 'D';
      }
      else if(key == '#'){
        currentSong[idle4State] = 'E';
      }
      else if(key == '0'){
        currentSong[idle4State] = 'F';
      }
      else if(key == '*'){
        currentSong[idle4State] = 'G';
      }
      else if(key == '2'){
        currentSong[idle4State] = 'Q';
      }
      else if(key == '4'){
        if(idle4State == 0){
          idle4State = 15;
        }
        else{
          idle4State--;
        }
      }
      else if(key == '6'){
        if(idle4State == 15){
          idle4State = 0;
        }
        else{
          idle4State++;
        }
      }
      else if(key == '8'){
        state = 5;
        currentState();
      }
      break;

    case 5: //active 1, saves data into the next slot
      for(int i = 0; i < 16; i++){
        songs[songSlot][i] = currentSong[i];
      }
      if(songSlot == 3){
        songSlot = 0;
      }
      else{
        songSlot++;
      }
      state = 6;
      currentState();
      break;

    case 6: //active 2, playing a song
      //iterate through currentSong and play each note
      for(int i=0;i<16;i++){
        if(checkReset() == 1){
          break;
          buttonState = 1;
        }
        if(checkOff() == 1){
          break;
          buttonState = 0;
        }
        playNote(currentSong[i]);
        myDelay(500);
      }
      playNote('Q');
      state = 1;
      if(buttonState != -1){
        state = buttonState;
      }
      currentState();
      break;

    case 7: //error
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("ERROR: Sensor Fault");
      myDelay(50);
      break;
  }
}


void displayIdle1(){
  lcd.clear();
  lcd.setCursor(0, 0); // move cursor to (0, 0)
  lcd.print("rec play make"); //print message at (0, 0)
}

void displayIdle3(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("1, 2, 3, or 4?");
}

void displayIdle4(){
  lcd.clear();
  for(int i = 0;i<16;i++){
    lcd.setCursor(i,0);
    lcd.print(currentSong[i]);
  }
  lcd.setCursor(idle4State,1);
  lcd.write((byte)2);
}

void displayRecording(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("recording...");
}
