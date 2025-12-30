#include <Wire.h>
#include <liquidcrystal_i2c.h>
#include <avr/interrupt.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);  // Set the LCD I2C address to 0x27 for a 16 chars and 2 line display

void endGame();
void allLightsOff();
void startUpAnimation();
void goRight();
void goLeft();
void refreshDisplay();
void startProcedure();

bool ifRightButtonPressed();
bool ifLeftButtonPressed();

#define BUTTONRIGHT 0x04 // Pin number for the right button
#define BUTTONLEFT 0x03  // Pin number for the left button

#define LEDLEFT1 0x04   // .... .x..
#define LEDLEFT2 0x08   // .... x...
#define LEDLEFT3 0x10   // ...x ....
#define LEDRIGHT3 0x20   // ..x. ....
#define LEDRIGHT2 0x40   // .x.. ....
#define LEDRIGHT1 0x80   // x... ....

#define STARTDELAYTIME 250 // Initial delay time in milliseconds

int points = 0;      // Variable to keep track of points
int oldpoints = 0;
char pointsStr[100];
int delayTime = STARTDELAYTIME; // Delay time in milliseconds
bool directionRight = true; // true = right, false = left
bool resume = true;

volatile int16_t counter = 0;  // is incremented every second by the timer interrupt

void main() {
  // setup code here, to run once:

  CLKPR = (1 << CLKPCE); // Enable change of the clock prescaler
  CLKPR = 0;              // Set the clock prescaler to 1 (16 MHz)

  DDRC = 0xFF; // Set PORTC as output for LCD
  DDRD = 0xFF; // Set PORTD as output for LEDs
  DDRB = 0x00; // Set PORTB as input for buttons
  PORTB = 0xFF; // Set PORTB as input with pull-up resistors for buttons

  TCCR1A = 0;                  // normal mode
  TCCR1B = (1 << WGM12);       // CTC Mode
  OCR1A = 249;               // Comparative value for 10 millisecond at 16 MHz / 64 prescaler
  TCCR1B |= (1 << CS11) | (1 << CS10); // Prescaler 64
  TIMSK1 |= (1 << OCIE1A);     // Enable Timer1 compare interrupt

  sei(); // activate global interrupts

  Wire.begin();
  lcd.init();                      // Initialize the LCD
  lcd.backlight();                 // Turn on the backlight
  lcd.noCursor();             // Set the cursor to column 0, line 0
  lcd.home();

  allLightsOff();

  startUpAnimation();

  startProcedure();

  delayTime = STARTDELAYTIME;


  while(true) {
    // main loop code here, to run repeatedly:
    refreshDisplay();
    if(directionRight){
      goRight();
      directionRight = !directionRight;
    } else if(!directionRight){
      goLeft();
      directionRight = !directionRight;
    }
  }
}

ISR(TIMER1_COMPA_vect) {
  counter ++;   // counter is incremented by 10 every 10 milliseconds
}


void endGame(){
  lcd.clear();
  lcd.home();
  lcd.print("Game Over!");
  lcd.setCursor(0,1);
  lcd.print(pointsStr);
  allLightsOff();
    for(;;){
      //endless loop to "end" the game
      if(ifLeftButtonPressed() && ifRightButtonPressed()){
        //reset the game on button press
        points = 0;
        oldpoints = 0;
        delayTime = STARTDELAYTIME;
        directionRight = true;
        main();
    }
  }
}

void allLightsOff(){
  PORTD = 0x00; // Turn off all LEDs
}

void startUpAnimation(){
  for(int i = 2; i <= 7; i++){
    PORTD |= (1 << i); // Turn on LED at position i
    delayTime = 200;
    counter = 0;
    while(counter < delayTime);
    PORTD &= (0 << i); // Turn off LED at position i
  }
  delayTime = 200;
  counter = 0;
  while(counter < delayTime);
  allLightsOff();
}

void goRight(){
  for(int i = 2; i <= 7; i++){
    PORTD |= (1 << i); // Turn on LED at position i
    for (;;){
        if(i == 7 && ifRightButtonPressed()){
        resume = true;
        while (ifRightButtonPressed()){
          // wait for button release
        }
        
      } else if (i == 2 && ifLeftButtonPressed()){
        endGame();
      } else if (i != 7 && (ifRightButtonPressed() || ifLeftButtonPressed())){
        endGame();
      }

      if(counter >= delayTime){
        counter = 0;
        if(i == 7){
          if(!resume){
            endGame();
          } else {
            points++;
            delayTime--;
          }
          resume = false;
        }
        break;
      }
    }
    PORTD &= ~(1 << i); // Turn off LED at position i
  }
}

void goLeft(){
  for(int i = 7; i >= 2; i--){
    PORTD |= (1 << i); // Turn on LED at position i
    for (;;){
      if((i == 2 && ifLeftButtonPressed()) && (counter + 1 <= delayTime)){
        resume = true;
        while(ifLeftButtonPressed()){
          // wait for button release
        }
      } else if (i == 2 && ifRightButtonPressed()){
        endGame();
      } else if (i != 2 && (ifRightButtonPressed() || ifLeftButtonPressed())){
        endGame();
      }
      
      if(counter >= delayTime){
        counter = 0;
        if(i == 2){
          if(!resume){
            endGame();
          } else {
            points++;
            delayTime--;
          }
          resume = false;
        }
        break;
      }
    }
    PORTD &= ~(1 << i);; // Turn off LED at position i
  }
}

bool ifRightButtonPressed(){
  return !(PINB &(1 << BUTTONRIGHT)); // Return true if right button is pressed
}

bool ifLeftButtonPressed(){
  return !(PINB &(1 << BUTTONLEFT)); // Return true if left button is pressed
}

void refreshDisplay(){
  if(points != oldpoints){
    sprintf(pointsStr, "Points: %d", points);
    lcd.clear();
    lcd.home();
    lcd.print(pointsStr);      // Print a message to the LCD
    oldpoints = points;
  }
}

void startProcedure(){
  lcd.print("Press a button");
  lcd.setCursor(0,1);
  lcd.print("to start!");
  while(!ifLeftButtonPressed() && !ifRightButtonPressed()){
    //wait for button press
  }
  while(ifLeftButtonPressed() || ifRightButtonPressed()){
    // wait for button release
  }
  delayTime = 100;
  counter = 0;
  while(counter < delayTime);

  lcd.clear();
  lcd.home();
  sprintf(pointsStr, "Points: %d", points);
  lcd.print(pointsStr);      // Print a message to the LCD
}
