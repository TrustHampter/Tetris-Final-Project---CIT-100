#include <RGBmatrixPanel.h>
#include <gamma.h>

#include <Adafruit_GFX.h>
#include <gfxfont.h>

#include <Servo.h>

#define R1     25
#define G1     26
#define BL1    24
#define R2     29
#define G2     28
#define BL2    27
#define PIN_A  A0
#define PIN_B  A1
#define PIN_C  A2
#define PIN_D  A3
#define PIN_E  30
#define CLK    12
#define LAT    11
#define OE     10

// Colors
#define I_PIECE 0x07FF
#define L_PIECE 0xFBE0
#define T_PIECE 0x8010
#define O_PIECE 0xFFE0
#define J_PIECE 0x001F
#define S_PIECE 0x07E0
#define Z_PIECE 0xF800
// 'i','i','l','l','t','t','o','o','j','j','s','s','z','z'
RGBmatrixPanel* matrix = new RGBmatrixPanel(PIN_A, PIN_B, PIN_C, PIN_D, CLK, LAT, OE, false, 64);


int mainGrid[10][20] = {{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
                        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}};

char bag[14] = {'a','a','a','a','a','a','a','a','a','a','a','a','a','a'};
int bagIndex = 0;
int dropTime = 0, dropTick = 0;

unsigned int currentPiece[4][2] = {};







void setup() {
  // put your setup code here, to run once:
  dropTime = millis();
  matrix->begin();
}

void loop() {
  // put your main code here, to run repeatedly:
  int input = 0;
  
  while(millis() < dropTime + 1500) {

  }
  if(canMove(2)) {
    movePiece(2);
  } else if(dropTick < 2) {
    dropTick++;
  } else {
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
}

void newPiece() {

}

void movePiece(int direction) {
  int directionToCheck[2] = {0,0};
  if(direction == 1) {
    directionToCheck[0]++;
  } else if(direction == 2) {
    directionToCheck[1]++;
  } else if(direction == 3) {
    directionToCheck[0]--;
  }
}

void updateBlocks() {

}

// Draws a number on the screen at the given position
void drawNumber(int number, int x, int y) {
  int numberArrLengths[10] = {10,8,10,9,10,12,10,7,10,9};
  int numberRelatives[10][12][2] = {{{1,0},{2,0},{0,1},{0,2},{0,3},{1,4},{2,4},{3,1},{3,2},{3,3},{0,0},{0,0}},{{2,0},{1,1},{2,1},{2,2},{2,3},{1,4},{2,4},{3,4},{0,0},{0,0},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{2,2},{1,3},{0,4},{1,4},{2,4},{3,4},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0},{0,0}},{{2,0},{1,1},{2,1},{0,2},{2,2},{0,3},{1,3},{2,3},{3,3},{2,4},{0,0},{0,0}},{{0,0},{1,0},{2,0},{3,0},{0,1},{0,2},{1,2},{2,2},{3,3},{0,4},{1,4},{2,4}},{{1,0},{2,0},{0,1},{0,2},{1,2},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0}},{{0,0},{1,0},{2,0},{3,1},{3,2},{2,3},{2,4},{0,0},{0,0},{0,0},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{1,2},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{1,2},{2,2},{3,2},{3,3},{2,4},{0,0},{0,0},{0,0}}};
  for(int drawingIndex = 0; drawingIndex<numberArrLengths[number]; drawingIndex++) {
    // set pixel, (y + numberRelatives[number][drawingIndex][1],x + numberRelatives[number][drawingIndex][0]) to white for text
    matrix->drawPixel(y+numberRelatives[number][drawingIndex][1],x+numberRelatives[number][drawingIndex][0],0xFFFF);
  }
}