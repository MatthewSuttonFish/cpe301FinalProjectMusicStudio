const int micPin = 1;

void setup() {
  // put your setup code here, to run once:
  pinMode(micPin, INPUT);
  Serial.begin(9600);
}

void loop() {
  // put your main code here, to run repeatedly:
  int minimum = 1024;
  int maximum = 0;

  for(int i = 0; i < 1000; i++){
    int sound = analogRead(micPin);
    minimum = min(minimum, sound);
    maximum = max(maximum, sound);
  }

  int delta = maximum - minimum;

  Serial.println(delta);

  //if(state >= 1000){
  //  Serial.println("Bro is speaking\n");
  //}

  //delay(1000);
}
