#define N 3
#define CH1 7
#define CH2 5
#define CH3 6
int ch[N];

void setup(){
  Serial.begin(9600);
  pinMode(CH1, INPUT);
  pinMode(CH2, INPUT);
  pinMode(CH3, INPUT);
}
void loop(){  
  ch[0] = pulseIn(CH1, HIGH);
  ch[1] = pulseIn(CH2, HIGH);
  ch[2] = pulseIn(CH3, HIGH);

  Serial.print(ch[0]);
  Serial.print(",");
  Serial.print(ch[1]);
  Serial.print(",");
  Serial.println(ch[2]);
}
