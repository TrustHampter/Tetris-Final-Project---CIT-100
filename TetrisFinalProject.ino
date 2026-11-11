// Libraries
#include <RGBmatrixPanel.h>
#include <EEPROM.h>
#include <Vector.h>

// RGB Matrix Setup
#define CLK 11
#define OE   9
#define LAT 10
#define A   A0
#define B   A1
#define C   A2
#define D   A3

RGBmatrixPanel matrix(A, B, C, D, CLK, LAT, OE, false, 64);

// Colors
#define I_COLOR 2047
#define L_COLOR 63503
#define T_COLOR 65504
#define O_COLOR 63519
#define J_COLOR 2016
#define S_COLOR 31
#define Z_COLOR 63488
#define TB_COLOR 12678
int colorsList[7] = {I_COLOR,L_COLOR,T_COLOR,O_COLOR,J_COLOR,S_COLOR,Z_COLOR};

bool gameStarted = false;

int truePosBuffer[2] = {-1,-1};
int wallKickBuffer[2] = {0,0};

int bag[14] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0};
int bagIndex = 0;
unsigned long dropTime = 0;
int dropTick = 0;

int currentLocations[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
double currentRelatives[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
int currentRotation = 0;
double currentRotationPoint[2] = {-1,-1};
int currentType = -1;

int oldLocations[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
int oldType = -1;

int playerLastMove = 0;
int playerRepeatLockoutTime = 0;

const int eepromAddress = 0;
unsigned long highScore = EEPROM.read(eepromAddress);
unsigned long score = 0;
int combo = 0;

int testingBagOverride[14] = {0,0,6,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};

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

void setup() {
  Serial.begin(115200);
  
  // for(int index = 0; index<10; index++) {
  //   for(int jndex = 0; jndex<20; jndex++) {
  //     mainGrid[index][jndex] = -1;
  //     Serial.print(mainGrid[index][jndex])
  //   }
  // }
  matrix.begin();
  matrix.setRotation(45);
  score = highScore;
  drawScoreLabel(-26);
  updateScore(-26);
  score = 0;
  int mainTitleCharIDs[27] = {10,2,10,8,5,9,4,5,3,4,5,6,9,2,8,10,1,7,5,6,10,7,0,2,3,5,6};
  int mainTitleCharLocations[27][2] = {{1,4},{7,4},{12,4},{18,4},{22,4},{27,4},{7,15},{11,15},{16,15},{21,15},
  {0,40},{5,40},{10,40},{15,40},{20,40},{25,40},
  {1,47},{6,47},{10,47},{15,47},{21,47},{27,47},
  {1,54},{6,54},{11,54},{15,54},{20,54}};
  for(int mainTitleIndex = 0; mainTitleIndex<27; mainTitleIndex++) {
    drawChar(mainTitleCharIDs[mainTitleIndex],mainTitleCharLocations[mainTitleIndex][0],mainTitleCharLocations[mainTitleIndex][1]);
  }
  
}





void loop() {
  if(analogRead(A15) < 500 && millis() > 1000) {
    matrix.fillScreen(0);
    gameStarted = true;
    dropTime = millis();
    
    // Draw the main outline of the playing area
    matrix.drawRect(5,4,22,42,TB_COLOR);

    // Does what it says
    drawScoreLabel(0);
    updateScore(0);

    generateBag();
    newPiece();
  }

  // While loop traps player, and actions are detected while inside. When timing condition is met, escapes, and drops the currentPiece by 1.
  while(gameStarted) {
    while(millis() < dropTime + 1500) {
      // user inputs ran here
      while(Serial.available() == 0) {

      }
      String action = Serial.readString();
      action.trim();
      if(action == String("a")) {
        if(canMove(3)) {
          movePiece(3);
        }
      } else if(action == String("d")) {
        if(canMove(1)) {
          movePiece(1);
        }
      } else if(action == String("r")) {
        if(canMove(2)) {
          movePiece(2);
        }
      } else if(action == String("e")) {
        dropPiece();
      } else if(action == String("w")) {
        if(canRotate(0)) {
          rotatePiece(0);
        }
      } else if(action == String("s")) {
        if(canRotate(1)) {
          rotatePiece(1);
        }
      }
    }
    if(canMove(2)) {
      // movePiece(2);
    } else if(dropTick < 2) {
      dropTick++;
    } else {
      dropPiece();
    }
    dropTime = millis();
  }
}







// put function definitions here:
void generateBag() {

  // I think this works to help randomize
  randomSeed(micros());
  int baseBag[14] = {0,0,1,1,2,2,3,3,4,4,5,5,6,6};
  
  // Cycle through each index, shuffling each index 1-10 times
  for(int index = 0; index<14; index++) {
    for(int jndex = 0; jndex<random(1,11); jndex++) {
      int randomValue = random(0,14);
      int swappedValue = baseBag[index];
      baseBag[index] = baseBag[randomValue];
      baseBag[randomValue] = swappedValue;
    }
  }
  
  // replace the contents of the old bag, with the new "randomized" bag
  for(int bagReplaceIndex = 0; bagReplaceIndex<14; bagReplaceIndex++) {
    bag[bagReplaceIndex] = baseBag[bagReplaceIndex];
  }
  bagIndex = 0;
}

void newPiece() {
  int pieceLocations[7][4][2] = {{{3,0},{4,0},{5,0},{6,0}},
                                 {{3,1},{4,1},{5,1},{5,0}},
                                 {{3,1},{4,1},{5,1},{4,0}},
                                 {{4,1},{5,1},{4,0},{5,0}},
                                 {{3,1},{4,1},{5,1},{3,0}},
                                 {{3,1},{4,1},{4,0},{5,0}},
                                 {{5,1},{4,1},{4,0},{3,0}}};
  double pieceRelatives[7][4][2] = {{{-1.5,-0.5},{-0.5,-0.5},{0.5,-0.5},{1.5,-0.5}},{{-1,0},{0,0},{1,0},{1,-1}},{{-1,0},{0,0},{1,0},{0,-1}},{{-0.5,-0.5},{0.5,-0.5},{-0.5,0.5},{0.5,0.5}},{{-1,0},{0,0},{1,0},{-1,-1}},{{-1,0},{0,0},{0,-1},{1,-1}},{{1,0},{0,0},{1,0},{-1,-1}}};
  double pieceRotations[7][2] = {{4.5,0.5},{4,1},{4,1},{4.5,0.5},{4,1},{4,1},{4,1}};
  if(testingBagOverride[bagIndex] == -1) {
    oldType = currentType;
    currentType = bag[bagIndex];
    currentRotation = 0;
  } else {
    oldType = currentType;
    currentType = testingBagOverride[bagIndex];
    currentRotation = 0;
  }

  for(int replaceIndex = 0; replaceIndex<4; replaceIndex++) {
    oldLocations[replaceIndex][0] = currentLocations[replaceIndex][0];
    oldLocations[replaceIndex][1] = currentLocations[replaceIndex][1];
    if(inBounds(oldLocations[0][0],oldLocations[0][1])) {
      mainGrid[oldLocations[replaceIndex][0]][oldLocations[replaceIndex][1]] = oldType;
    }

    currentLocations[replaceIndex][0] = pieceLocations[currentType][replaceIndex][0];
    currentLocations[replaceIndex][1] = pieceLocations[currentType][replaceIndex][1];

    currentRelatives[replaceIndex][0] = pieceRelatives[currentType][replaceIndex][0];
    currentRelatives[replaceIndex][1] = pieceRelatives[currentType][replaceIndex][1];
  }
  Serial.print(currentRotationPoint[0]);
  Serial.print(":");
  Serial.println(currentRotationPoint[1]);
  currentRotationPoint[0] = pieceRotations[currentType][0];
  currentRotationPoint[1] = pieceRotations[currentType][1];
  Serial.print(currentRotationPoint[0]);
  Serial.print(":");
  Serial.println(currentRotationPoint[1]);

  // At the end
  bagIndex++;
  if(bagIndex == 14) {
    bagIndex = 0;
    generateBag();
  }
  updateBlocks(false);
}

bool canRotate(int direction) {
  // cw = 0 // ccw = 1
  double tempRelatives[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
  if(direction == 0) {
    // (y,-x)
    for(int index = 0; index<4; index++) {
      tempRelatives[index][0] = currentRelatives[index][1];
      tempRelatives[index][1] = currentRelatives[index][0]*-1;
    }
  } else {
    for(int index = 0; index<4; index++) {
      tempRelatives[index][0] = currentRelatives[index][1]*-1;
      tempRelatives[index][1] = currentRelatives[index][0];
    }
  }
  for(int index = 0; index<4; index++) {
    if(inBounds(currentRotationPoint[0]+tempRelatives[index][0],currentRotationPoint[1]+tempRelatives[index][1])) {
      if(mainGrid[int(currentRotationPoint[0]+tempRelatives[index][0])][int(currentRotationPoint[1]+tempRelatives[index][1])] != -1) {
        return false; // eventually cause to run wallKick checks
      }
    } else {
      return false; // eventually cause to run wallKick checks
    }
  }
  return true;
}

void rotatePiece(int direction) {
  double tempRelatives[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
  if(direction == 0) {
    for(int index = 0; index<4; index++) {
      tempRelatives[index][0] = currentRelatives[index][1];
      tempRelatives[index][1] = currentRelatives[index][0]*-1;
    }
  } else {
    for(int index = 0; index<4; index++) {
      tempRelatives[index][0] = currentRelatives[index][1]*-1;
      tempRelatives[index][1] = currentRelatives[index][0];
    }
  }
  Serial.print(currentRotationPoint[0]);
  Serial.print(":");
  Serial.println(currentRotationPoint[1]);
  for(int index = 0; index<4; index++) {
    Serial.print(currentRotationPoint[0] + tempRelatives[index][0]);
    Serial.print(":");
    Serial.print(currentRotationPoint[1] + tempRelatives[index][1]);
    Serial.print("    ");
  }
  Serial.println();
  for(int index = 0; index<4; index++) {
    oldLocations[index][0] = currentLocations[index][0];
    oldLocations[index][1] = currentLocations[index][1];

    currentLocations[index][0] = currentRotationPoint[0] + tempRelatives[index][0] + wallKickBuffer[0];
    currentLocations[index][1] = currentRotationPoint[1] + tempRelatives[index][1] + wallKickBuffer[1];
    
    currentRelatives[index][0] = tempRelatives[index][0];
    currentRelatives[index][1] = tempRelatives[index][1];
  }
  currentRotationPoint[0] += wallKickBuffer[0];
  currentRotationPoint[1] += wallKickBuffer[1];
  updateBlocks(true);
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
    int posToCheck[2] = {currentLocations[moveCheckIndex][0]+directionToCheck[0],currentLocations[moveCheckIndex][1]+directionToCheck[1]};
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
    oldLocations[moveIndex][0] = currentLocations[moveIndex][0];
    oldLocations[moveIndex][1] = currentLocations[moveIndex][1];

    currentLocations[moveIndex][0] += directionToMove[0];
    currentLocations[moveIndex][1] += directionToMove[1];
  }
  currentRotationPoint[0] += directionToMove[0];
  currentRotationPoint[1] += directionToMove[1];
  updateBlocks(true);
}

void dropPiece() {
  int possibleScores[4] = {40,100,300,1200};
  while(canMove(2)) {
    movePiece(2);
  }
  newPiece();

  int linesCleared = 0;
  int rows[4] = {-1,-1,-1,-1};
  for(int scanIndex = 0; scanIndex<4; scanIndex++) {
    if(indexOf(rows, oldLocations[scanIndex][1]) == -1) {
      rows[indexOf(rows,-1)] = oldLocations[scanIndex][1];
    }
  }
  bool inOrder = false;
  while(!inOrder) {
    inOrder = true;
    for(int sortingIndex = 0; sortingIndex<3; sortingIndex++) {
      if(rows[sortingIndex] > rows[sortingIndex+1]) {
        inOrder = false;
        int tempValue = rows[sortingIndex+1];
        rows[sortingIndex+1] = rows[sortingIndex];
        rows[sortingIndex] = tempValue;
      }
    }
  }

  int rowGrabs[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

  for(int index = 0; index<4; index++) {
    if(rows[index] != -1) {
      bool fullRow = true;
      for(int jndex = 0; jndex<10; jndex++) {
        if(mainGrid[jndex][rows[index]] == -1) {
          fullRow = false;
          break;
        }
      }
      if(fullRow) {
        linesCleared++;
        for(int backlog = rows[index]; backlog>=0; backlog--) {
          rowGrabs[backlog+(linesCleared-1)]++;
        }
      }
    }
  }


  if(linesCleared > 0) {
    combo++;
    for(int row = 19; row>=0; row--) {
      for(int col = 0; col<10; col++) {
        if(row - rowGrabs[row] >= 0) { 
          mainGrid[col][row] = mainGrid[col][row-rowGrabs[row]];
        } else {
          mainGrid[col][row] = -1;
        }
      }
    }
    clearGrid();
    drawGrid();
    score+=possibleScores[linesCleared-1]*combo;
    updateBlocks(false);
    updateScore(0);
  } else {
    combo = 0;
  }
  dropTime = millis();
  dropTick = 0;
}

int getMin(int arr[]) {
  int min = 10000;
  for(int index = 0; index<4; index++) {
    if(arr[index] < min) {
      min = arr[index];
    }
  }
  return min;
}

int getMax(int arr[]) {
  int max = -1;
  for(int index = 0; index<4; index++) {
    if(arr[index] > max) {
      max = arr[index];
    }
  }
  return max;
}

// Updates the visuals of the currentPiece
void updateBlocks(bool full) {
  if(full) {
    for(int removalIndex = 0; removalIndex<4; removalIndex++) {
        drawLargePixel(oldLocations[removalIndex][0],oldLocations[removalIndex][1],0);
    }
  }
  for(int newIndex = 0; newIndex<4; newIndex++) {
    drawLargePixel(currentLocations[newIndex][0],currentLocations[newIndex][1],colorsList[currentType]);
  }
}

void clearGrid() {
  matrix.fillRect(6,5,20,40,0);
}

void drawGrid() {
  for(int col = 0; col<10; col++) {
    for(int row = 0; row<20; row++) {
      if(mainGrid[col][row] != -1) {
        drawLargePixel(col,row,colorsList[mainGrid[col][row]]);
      }
    }
  }
}

void drawLargePixel(int x, int y, uint16_t color) {
  updateTruePos(x,y);
  matrix.drawPixel(truePosBuffer[0],  truePosBuffer[1]  ,   color);
  matrix.drawPixel(truePosBuffer[0]+1,truePosBuffer[1]  ,   color);
  matrix.drawPixel(truePosBuffer[0],  truePosBuffer[1]+1,   color);
  matrix.drawPixel(truePosBuffer[0]+1,truePosBuffer[1]+1,   color);
}

void drawScoreLabel(int yOff) {
  int charArrLengths[5] = {10,9,10,12,13};
  int charRelatives[5][13][2] = {{{0,1},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,0},{3,3},{0,0},{0,0},{0,0}},{{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,4},{3,1},{3,3},{0,0},{0,0},{0,0},{0,0}},{{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,4},{3,1},{3,2},{3,3},{0,0},{0,0},{0,0}},{{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{2,0},{2,2},{2,3},{3,1},{3,4},{0,0}},{{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,0},{3,4}}};
  for(int index = 0; index<5; index++) {
    for(int drawingIndex = 0; drawingIndex<charArrLengths[index]; drawingIndex++) {
      matrix.drawPixel((index*5)+charRelatives[index][drawingIndex][0]+4,yOff+48+charRelatives[index][drawingIndex][1],TB_COLOR);
    }
  }
}

void updateScore(int yOff) {
  matrix.fillRect(4,55,24,5,0);
  String sScore = String(score);
  int zeroCount = 5 - sScore.length();
  int numPos = 4;
  while(zeroCount > 0) {
    drawNumber(0,numPos,55+yOff);
    numPos+=5;
    zeroCount--;
  }
  for(int scoreIndex = 0; scoreIndex<sScore.length(); scoreIndex++) {
    drawNumber(toInt(sScore.charAt(scoreIndex)),numPos,55+yOff);
    numPos+=5;
  }
  if(score == 0) {
    drawNumber(0,numPos-5,55+yOff);
  }
}

// Draws a number on the screen at the given position
void drawNumber(int number, int x, int y) {
  int numberArrLengths[10] = {10,8,10,9,10,12,10,7,10,9};
  int numberRelatives[10][12][2] = {{{1,0},{2,0},{0,1},{0,2},{0,3},{1,4},{2,4},{3,1},{3,2},{3,3},{0,0},{0,0}},{{2,0},{1,1},{2,1},{2,2},{2,3},{1,4},{2,4},{3,4},{0,0},{0,0},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{2,2},{1,3},{0,4},{1,4},{2,4},{3,4},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0},{0,0}},{{2,0},{1,1},{2,1},{0,2},{2,2},{0,3},{1,3},{2,3},{3,3},{2,4},{0,0},{0,0}},{{0,0},{1,0},{2,0},{3,0},{0,1},{0,2},{1,2},{2,2},{3,3},{0,4},{1,4},{2,4}},{{1,0},{2,0},{0,1},{0,2},{1,2},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0}},{{0,0},{1,0},{2,0},{3,1},{3,2},{2,3},{2,4},{0,0},{0,0},{0,0},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{1,2},{2,2},{0,3},{3,3},{1,4},{2,4},{0,0},{0,0}},{{1,0},{2,0},{0,1},{3,1},{1,2},{2,2},{3,2},{3,3},{2,4},{0,0},{0,0},{0,0}}};
  for(int drawingIndex = 0; drawingIndex<numberArrLengths[number]; drawingIndex++) {
    matrix.drawPixel(x+numberRelatives[number][drawingIndex][0],y+numberRelatives[number][drawingIndex][1],TB_COLOR);
  }
}

void drawChar(int whichChar, int x, int y) {
  int charsArrLengths[11] = {13,9,13,10,12,9,12,10,12,10,9};
  int chars[11][13][2] = {{{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,1},{3,3}},
                          {{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,4},{3,1},{3,3}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,0},{3,4}},
                          {{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,2},{2,4},{3,2},{3,3}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,2},{2,2},{3,0},{3,1},{3,2},{3,3},{3,4}},
                          {{1,0},{1,4},{2,0},{2,1},{2,2},{2,3},{2,4},{3,0},{3,4}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,1},{2,2},{3,0},{3,1},{3,2},{3,3},{3,4}},
                          {{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,4},{3,1},{3,2},{3,3}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{2,0},{2,2},{2,3},{3,1},{3,4}},
                          {{0,1},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,0},{3,3}},
                          {{0,0},{1,0},{2,0},{2,1},{2,2},{2,3},{2,4},{3,0},{4,0}}};
  for(int charIndex = 0; charIndex<charsArrLengths[whichChar]; charIndex++) {
    matrix.drawPixel(x+chars[whichChar][charIndex][0],y+chars[whichChar][charIndex][1],TB_COLOR);
  }
}

bool inBounds(int x, int y) {
  if(x < 10 && x >= 0 && y < 20 && y >= 0) {
    return true;
  }
  return false;
}

void updateTruePos(int x, int y) {
  truePosBuffer[0] = (x*2)+6;
  truePosBuffer[1] = (y*2)+5;
}

int toInt(char stringToInt) {
  for(int tiIndex = 0; tiIndex<=10; tiIndex++) {
    if(stringToInt == (tiIndex + '0')) {
      return tiIndex;
    }
  }
}

int indexOf(int arr[], int target) {
  for (int i = 0; i < 4; i++) {
    if (arr[i] == target) {
      return i;
    }
  }
  return -1;
}

// void reverseOrder(int arr[]) {
//   bool inOrder = false;
//   while(!inOrder) {
//     inOrder = true;
//     for(int sortingIndex = 0; sortingIndex<sizeof(arr)-1; sortingIndex++) {
//       if(arr[sortingIndex] > arr[sortingIndex+1]) {
//         inOrder = false;
//         int tempValue = arr[sortingIndex+1];
//         arr[sortingIndex+1] = arr[sortingIndex];
//         arr[sortingIndex] = tempValue;
//       }
//     }
//   }
// }

void printGrid() {
  for(int row = 0; row<20; row++) {
    String output = "";
    for(int col = 0; col<10; col++) {
      if(mainGrid[col][row] == -1) {
        output+="[ ]";
      } else {
        output = output + "[" + mainGrid[col][row] + "]";
      }
    }
    Serial.println(output);
  }
}


