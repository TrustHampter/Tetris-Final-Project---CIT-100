#include <RGBmatrixPanel.h>
#include <string.h>

// Most of the signal pins are configurable, but the CLK pin has some
// special constraints.  On 8-bit AVR boards it must be on PORTB...
// Pin 11 works on the Arduino Mega.  On 32-bit SAMD boards it must be
// on the same PORT as the RGB data pins (D2-D7)...
// Pin 8 works on the Adafruit Metro M0 or Arduino Zero,
// Pin A4 works on the Adafruit Metro M4 (if using the Adafruit RGB
// Matrix Shield, cut trace between CLK pads and run a wire to A4).

// #define CLK  8   // USE THIS ON ADAFRUIT METRO M0, etc.
//#define CLK A4 // USE THIS ON METRO M4 (not M0)
#define CLK 11 // USE THIS ON ARDUINO MEGA
#define OE   9
#define LAT 10
#define A   A0
#define B   A1
#define C   A2
#define D   A3

RGBmatrixPanel matrix(A, B, C, D, CLK, LAT, OE, false, 64);

// Colors
#define I_PIECE 0x07FF
#define L_PIECE 0xFBE0
#define T_PIECE 0x8010
#define O_PIECE 0xFEE0
#define J_PIECE 0x001F
#define S_PIECE 0x07E0
#define Z_PIECE 0xF800
// 'i','i','l','l','t','t','o','o','j','j','s','s','z','z'


int mainGrid[10][20] = {{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
                        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};

char bag[14] = {'a','a','a','a','a','a','a','a','a','a','a','a','a','a'};
int bagIndex = 0;
int dropTime = 0, dropTick = 0;

int currentPieceLocations[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
int currentPieceRelatives[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
int currentPieceRotation = 0;
int currentPieceRotationPoint[2] = {-1,-1};
int currentPieceType = -1;

int oldPieceLocations[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
int oldPieceType = -1;

int playerLastMove = 0;
int playerRepeatLockoutTime = 0;


void setup() {
  Serial.begin(9600);
  dropTime = millis();
  matrix.begin();
  drawLargePixel(3,10,0xFFFF);
  drawNumber(9,5,5);
}

void loop() {
  
  // While loop traps player, and actions are detected while inside. When timing condition is met, escapes, and drops the currentPiece by 1.
  while(millis() < dropTime + 1500) {
    // user inputs ran here
    // printGrid();
    // Serial.println("[O][X][ ]");
    delay(500);
  }
  if(canMove(2)) {
    movePiece(2);
  } else if(dropTick < 2) {
    dropTick++;
  } else {
    dropTick = 0;
    newPiece();
  }
  dropTime = millis();

}

// put function definitions here:
void generateBag() {

  // I think this works to help randomize
  randomSeed(micros());
  char baseBag[14] = {'i','i','l','l','t','t','o','o','j','j','s','s','z','z'};
  
  // Cycle through each index, shuffling each index 1-10 times
  for(int index = 0; index<14; index++) {
    for(int jndex = 0; jndex<random(1,11); jndex++) {
      baseBag[index] = baseBag[random(0,14)];
    }
  }
  
  // replace the contents of the old bag, with the new "randomized" bag
  for(int bagReplaceIndex = 0; bagReplaceIndex<14; bagReplaceIndex++) {
    bag[bagReplaceIndex] = baseBag[bagReplaceIndex];
  }
  bagIndex = 0;
}

bool canMove(int direction) {
  int directionToCheck[2] = {0,0};
  if(direction == 1) {
    directionToCheck[0]++;
  } else if(direction == 2) {
    directionToCheck[1]++;
  } else if(direction == 3) {
    directionToCheck[0]--;
  }
  for(int moveCheckIndex = 0; moveCheckIndex<4; moveCheckIndex++) {
    int posToCheck[2] = {currentPieceLocations[moveCheckIndex][0]+directionToCheck[0],currentPieceLocations[moveCheckIndex][1]+directionToCheck[1]};
    if(inBounds(posToCheck[0],posToCheck[1])) {
      if(mainGrid[posToCheck[0]][posToCheck[1]] != -1) {
        return false;
      }
    } else {
      return false;
    }
  }

  return true;
}

void newPiece() {

}

void movePiece(int direction) {
  int directionToMove[2] = {0,0};
  if(direction == 1) {
    directionToMove[0]++;
  } else if(direction == 2) {
    directionToMove[1]++;
  } else if(direction == 3) {
    directionToMove[0]--;
  }
  for(int moveIndex = 0; moveIndex<4; moveIndex++) {
    oldPieceLocations[moveIndex][0] = currentPieceLocations[moveIndex][0];
    oldPieceLocations[moveIndex][1] = currentPieceLocations[moveIndex][1];

    currentPieceLocations[moveIndex][0] += directionToMove[0];
    currentPieceLocations[moveIndex][1] += directionToMove[1];
  }
  updateBlocks(true);
}

// Updates the visuals of the currentPiece
void updateBlocks(bool full) {
  int colors[7] = {I_PIECE,L_PIECE,T_PIECE,O_PIECE,J_PIECE,S_PIECE,Z_PIECE};
  if(full) {
    for(int removalIndex = 0; removalIndex<4; removalIndex++) {
        drawLargePixel(oldPieceLocations[removalIndex][0],oldPieceLocations[removalIndex][1],0x0000);
    }
  }
  for(int newIndex = 0; newIndex<4; newIndex++) {
    drawLargePixel(currentPieceLocations[newIndex][0],currentPieceLocations[newIndex][1],colors[currentPieceType]);
  }
}

// Draws a number on the screen at the given position
void drawNumber(int number, int x, int y) {
  int numberArrLengths[10] = {10,8,10,9,10,12,10,7,10,9};
  int numberRelatives[10][12][2] = {{{1,0},{2,0},{0,1},{0,2},{0,3},{1,4},{2,4},{3,1},{3,2},{3,3},{0,0},{0,0}},{{2,0},{1,1},{2,1},{2,2},{2,3},{1,4},{2,4},{3,4},{0,0},{0,0},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{2,2},{1,3},{0,4},{1,4},{2,4},{3,4},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0},{0,0}},{{2,0},{1,1},{2,1},{0,2},{2,2},{0,3},{1,3},{2,3},{3,3},{2,4},{0,0},{0,0}},{{0,0},{1,0},{2,0},{3,0},{0,1},{0,2},{1,2},{2,2},{3,3},{0,4},{1,4},{2,4}},{{1,0},{2,0},{0,1},{0,2},{1,2},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0}},{{0,0},{1,0},{2,0},{3,1},{3,2},{2,3},{2,4},{0,0},{0,0},{0,0},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{1,2},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{1,2},{2,2},{3,2},{3,3},{2,4},{0,0},{0,0},{0,0}}};
  for(int drawingIndex = 0; drawingIndex<numberArrLengths[number]; drawingIndex++) {
    // set pixel, (y + numberRelatives[number][drawingIndex][1],x + numberRelatives[number][drawingIndex][0]) to white for text
    matrix.drawPixel(x+numberRelatives[number][drawingIndex][0],y+numberRelatives[number][drawingIndex][1],0xFFFF);
  }
}

void drawLargePixel(int x, int y, uint16_t color) { // run everything here through true[X/Y](); function
  matrix.drawPixel((x*2),   (y*2),   color);
  matrix.drawPixel((x*2)+2, (y*2),   color); // after test set to +1
  // matrix->drawPixel((x*2),   (y*2)+1, color); // after test uncomment line
  matrix.drawPixel((x*2)+2, (y*2)+2, color); // after test set to +1
}

bool inBounds(int x, int y) {
  if(x < 10 && x >= 0 && y < 20 && y >= 0) {
    return true;
  }
  return false;
}

// Function to return the true X of the pixel on the board from the grid
int trueX(int x) {

}

// function to reutrn the true Y of the pixel on the board from the grid
int trueY(int y) {

}









void printGrid() {

  Serial.println("");
  Serial.println("");
  Serial.println("");

  String outputString = "";
  for(int index = 0; index < 20; index++) {
      for(int index2 = 0; index2 < 10; index2++) {
          String toAmmend = "";
          if(mainGrid[index2][index] == -1) {
              toAmmend+="[ ]";
          } else {
              toAmmend+="[X]";
          }
          for(int activeCheck = 0; activeCheck<4; activeCheck++) {
              if(currentPieceLocations[activeCheck][0] == index2 && currentPieceLocations[activeCheck][1] == index) {
                  toAmmend = "[O]";
              }
          }
          outputString+=toAmmend;
      }
      // if(index == 1) {
      //     outputString+="   Holding:";
      // } else if(index == 2) {
      //     outputString+="   " + holding;
      // } else if(index == 4) {
      //     outputString+="   Score:";
      // } else if(index == 5) {
      //     outputString+="   " + to_string(totalScore);
      // } else if(index == 7) {
      //     outputString+="   Combo:";
      // } else if(index == 8) {
      //     outputString+="     Current: " + to_string(combo[1]);
      // } else if(index == 9) {
      //     outputString+="     Max: " + to_string(combo[0]);
      // }
      Serial.println(outputString);
      outputString = "";
  }
}