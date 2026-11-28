

// Code max/extreme detection for left joystick


// Libraries
#include <RGBmatrixPanel.h>
#include <EEPROM.h>
#include <Servo.h>

// RGB Matrix Pins
#define CLK 11
#define OE   9
#define LAT 10
#define A   A0
#define B   A1
#define C   A2
#define D   A3

RGBmatrixPanel matrix(A, B, C, D, CLK, LAT, OE, false, 64);

// Joystick Pins
// xpin cables | blue=ground, brown=power, purple=input
// ypin cables | white=ground, blue=power, yellow=input
// rpin cables | blue=ground, white=power, green=input
#define MOVEX_PIN A5
#define MOVEY_PIN A6
#define ROTATE_PIN A7

// Other Pins
#define LIGHT_SENSOR_PIN A8
#define DOOR_PIN 4
#define SFX_PIN 7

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

// General Variables
bool gameStarted = false;
const int eepromAddress = 0;
Servo doorServo;

// Buffer variables since function can't return arrays
int truePosBuffer[2] = {-1,-1};
int wallKickBuffer[2] = {0,0};

// Bag Variables
int bag[14] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0};
int bagIndex = 0;

// Auto Drop Variables
unsigned long dropTime = 0;
int dropTick = 0;

// Tetromino Variables
int currentLocations[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
double currentRelatives[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
int currentRotation = 0;
double currentRotationPoint[2] = {-1,-1};
int currentType = -1;
int oldLocations[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
int oldType = -1;

// Player input processing
int playerLastXMove = -1;
int playerLastYMove = -1;
int playerLastRMove = -1;
unsigned long playerXLockout = 0;
unsigned long playerYLockout = 0;
unsigned long playerRLockout = 0;
unsigned long playerLastXTime = 0;
unsigned long playerLastYTime = 0;
unsigned long playerLastRTime = 0;

// Score Variables
unsigned long highScore = EEPROM.read(eepromAddress);
unsigned long score = 0;
int combo = 0;

// Testing Variable
int testingBagOverride[14] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
bool preventReset = false;

// Read the name of the array... That's what it is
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
  while(!Serial) {}

  pinMode(MOVEX_PIN, INPUT);
  pinMode(MOVEY_PIN, INPUT);
  pinMode(ROTATE_PIN, INPUT);
  pinMode(LIGHT_SENSOR_PIN, INPUT);
  pinMode(SFX_PIN, OUTPUT);
  doorServo.attach(DOOR_PIN);
  matrix.begin();
  doorServo.write(0);
  while(analogRead(LIGHT_SENSOR_PIN) < 500) {}
  delay(500);
  doorServo.write(45);

  // Idk why it requires 45 and not 90
  matrix.setRotation(45);

  // Write the Title Screen Text
  resetTitleScreen();
}





void loop() {

  // Check for light detector change, if detected, start game
  if(analogRead(LIGHT_SENSOR_PIN) < 400) {

    // Clear Title Screen Text
    matrix.fillScreen(0);
    gameStarted = true;
    
    // Draw the main outline of the playing area
    matrix.drawRect(5,4,22,42,TB_COLOR);

    // Does what it says
    drawScoreLabel(0);
    updateScore(0);

    // Updates game variables
    generateBag();
    newPiece();
    dropTime = millis();
  }

  while(gameStarted) {

    // While loop traps player, and actions are detected while inside. When timing condition is met, escapes, and lowers the currentPiece by 1, until forced drop.
    while(millis() < dropTime + 1500) {
      // user inputs ran here
      int xInput = analogRead(MOVEX_PIN);
      int yInput = analogRead(MOVEY_PIN);
      int rInput = analogRead(ROTATE_PIN);
      
      if(xInput > 750) {
        xInput = 0;
      } else if(xInput < 250) {
        xInput = 1;
      }
      if(xInput > 1) {
        playerXLockout = 0;
        playerLastXMove = -1;
      } else if(playerXLockout < millis()) {
        if(canMove(xInput)) {
          movePiece(xInput);
          updateLockout(xInput);
        }
      }


      if(yInput > 750) {
        yInput = 2;
      } else if(yInput < 50 && xInput >= 250) {
        yInput = 3;
      } else if(yInput < 50 && xInput < 250) {
        yInput = 500;
      }
      if(yInput < 4 && playerYLockout < millis()) {
        if(yInput == 2 && canMove(2)) {
          movePiece(2);
        } else if(yInput == 3) {
          dropPiece();
        }
        updateLockout(yInput);
      }

      if(rInput > 750) {
        rInput = 4;
      } else if(rInput < 250) {
        rInput = 5;
      }
      if(rInput > 5) {
        playerRLockout = 0;
        playerLastRMove = -1;
      } else if(playerRLockout < millis()) {
        if(canRotate(rInput-4)) {
          rotatePiece(rInput-4);
          updateLockout(rInput);
        }
      }

      
      // if(playerXLockout <= millis()) {
      //   if(xInput > 750) {
      //     if(canMove(0)) {
      //       movePiece(0);
      //       updateLockout(0);
      //     }
      //   }
      //   if(xInput < 250) {
      //     if(canMove(2)) {
      //       movePiece(2);
      //       updateLockout(1);
      //     }
      //   }
      // }
      // if(playerYLockout <= millis()) {
      //   if(yInput > 750) {
      //     if(canMove(1)) {
      //       movePiece(1);
      //       updateLockout(2);
      //     }
      //   }
      //   if(yInput < 50 && xInput > 200) {
      //     dropPiece();
      //     updateLockout(3);
      //   }
      // }
      // if(playerRLockout <= millis()) {
      //   if(rInput > 750) {
      //     // clockwise
      //     if(canRotate(0)) {
      //       rotatePiece(0);
      //       updateLockout(4);
      //     }
      //   }
      //   if(rInput < 250) {
      //     // counter clockwise
      //     if(canRotate(1)) {
      //       rotatePiece(1);
      //       updateLockout(5);
      //     }
      //   }
      // }
    }

    // Auto drop
    if(canMove(2)) {
      movePiece(2);
    } else if(dropTick < 2) {
      dropTick++;
    } else {
      dropPiece();
    }
    dropTime = millis();

    // Catch game end, playing game over sound
    if(!gameStarted) {
      resetTitleScreen();
      playSound(227.18,500);
      playSound(138.59,500);
      playSound(69.3,500);
      // Reset to Title Screen
      // Reset all variables to default
      // doorServo.write() // open coin door
      doorServo.write(0);
      unsigned long doorOpenTime = millis();
      while(analogRead(LIGHT_SENSOR_PIN) < 500) {
        if(millis() > doorOpenTime + 10000) {
          playSound(1046.5,500);
          playSound(523.25,500);
        }
      }
      delay(500);
      doorServo.write(45);
    }
  }
}

// Function to play a sound at a certain frequency for a given amount of time
void playSound(double hz, int duration) {
  long PSStartTime = millis();
  long double actualDelay = (100000/hz);
  while(millis() < PSStartTime + duration) {
    digitalWrite(7,HIGH);
    delayMicroseconds(actualDelay);
    digitalWrite(7,LOW);
    delayMicroseconds(actualDelay);
  }
}

void resetTitleScreen() {

  // Clear entire matrix
  matrix.fillRect(0,0,31,63,0);

  // Show high score on Title Screen
  score = highScore;
  drawScoreLabel(-26);
  updateScore(-26);
  score = 0;

  // Draws the other text for the main screen
  matrix.drawRect(7,4,1,5,TB_COLOR);
  matrix.drawRect(7,8,3,1,TB_COLOR);
  int mainTitleCharIDs[26] = {0,7,1,11,9,4,5,3,4,5,6,9,2,8,10,1,7,5,6,10,7,0,2,3,5,6};
  int mainTitleCharLocations[26][2] = {{2,4},{11,4},{16,4},{21,4},{26,4},/*{27,4},*/{7,15},{11,15},{16,15},{21,15},{0,40},{5,40},{10,40},{15,40},{20,40},{25,40},{1,47},{6,47},{10,47},{15,47},{21,47},{27,47},{1,54},{6,54},{11,54},{15,54},{20,54}};
  for(int mainTitleIndex = 0; mainTitleIndex<26; mainTitleIndex++) {
    drawChar(mainTitleCharIDs[mainTitleIndex],mainTitleCharLocations[mainTitleIndex][0],mainTitleCharLocations[mainTitleIndex][1]);
  }

  Serial.println("Top");
  printGrid();
  // reset main grid
  for(int x = 0; x < 10; x++) {
    for(int y = 0; y < 20; y++) {
      mainGrid[x][y] = -1;
    }
  }
  Serial.println("Bottom");
  printGrid();

  dropTick = 0;
  oldType = -1;
  currentType = -1;
  currentRotation = 0;
  currentRotationPoint[0] = -1;
  currentRotationPoint[1] = -1;
  for(int pos = 0; pos<4; pos++) {
    oldLocations[pos][0] = -1;
    oldLocations[pos][1] = -1;
    currentLocations[pos][0] = -1;
    currentLocations[pos][1] = -1;
    currentRelatives[pos][0] = -1;
    currentRelatives[pos][1] = -1;
  }
}

void updateLockout(int actionMade) {
  if(actionMade == 0 || actionMade == 1) {
    if(playerLastXMove != actionMade) {
      playerXLockout = millis() + 500;
    } else {
      playerXLockout = millis() + 100;
    }
    playerLastXMove = actionMade;
  } else if(actionMade == 2 || actionMade == 3) {
    if(playerLastYMove != actionMade) {
      playerYLockout = millis() + 500;
    } else {
      playerYLockout = millis() + 100;
    }
    playerLastYMove = actionMade;
  } else if(actionMade == 4 || actionMade == 5) {
    if(playerLastRMove != actionMade) {
      playerRLockout = millis() + 500;
    } else {
      playerRLockout = millis() + 100;
    }
    playerLastRMove = actionMade;
  }





  // if(playerLastMove != actionMade || actionMade == 3 || actionMade == 4 || actionMade == 5) {
  //   playerRepeatLockoutTime = millis() + 500;
  // } else {
  //   playerRepeatLockoutTime = millis() + 100;
  // }
  // playerLastMove = actionMade;
  // playerLastTime = millis();
  }
// Generates the bag Variable pseudo-randomly since TRUE RANDOM IS BASICALLY IMPOSSIBLE TO DO SIMPLY ON ARDUINO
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

// Converts the currentPiece variables to oldPiece variables, and generates a new Tetromino
void newPiece() {

  playerYLockout = millis() + 500;

  // Variables for default "spawn" locations of each Tetromino
  int pieceLocations[7][4][2] = {{{3,0},{4,0},{5,0},{6,0}},{{3,1},{4,1},{5,1},{5,0}},{{3,1},{4,1},{5,1},{4,0}},{{4,1},{5,1},{4,0},{5,0}},{{3,1},{4,1},{5,1},{3,0}},{{3,1},{4,1},{4,0},{5,0}},{{5,1},{4,1},{4,0},{3,0}}};
  double pieceRelatives[7][4][2] = {{{-1.5,-0.5},{-0.5,-0.5},{0.5,-0.5},{1.5,-0.5}},{{-1,0},{0,0},{1,0},{1,-1}},{{-1,0},{0,0},{1,0},{0,-1}},{{-0.5,-0.5},{0.5,-0.5},{-0.5,0.5},{0.5,0.5}},{{-1,0},{0,0},{1,0},{-1,-1}},{{-1,0},{0,0},{0,-1},{1,-1}},{{1,0},{0,0},{0,-1},{-1,-1}}};
  double pieceRotations[7][2] = {{4.5,0.5},{4,1},{4,1},{4.5,0.5},{4,1},{4,1},{4,1}};
  
  
  
  // Will remove this if() later, only here to override the bag
  if(testingBagOverride[bagIndex] == -1) {
    oldType = currentType;
    currentType = bag[bagIndex];
    currentRotation = 0;
  } else {
    oldType = currentType;
    currentType = testingBagOverride[bagIndex];
    currentRotation = 0;
  }

  // Cycles through several Variables, changing their data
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
  currentRotationPoint[0] = pieceRotations[currentType][0];
  currentRotationPoint[1] = pieceRotations[currentType][1];

  // Increase bagIndex by 1 to change what is drawn next, and if nothing is to be drawn next, refresh the bag
  bagIndex++;
  if(bagIndex == 14) {
    bagIndex = 0;
    generateBag();
  }
  updateBlocks(false);

  if(!canMove(2)) {
    if(!canMove(0)) {
      if(!canMove(1)) {
        if(!canRotate(0)) {
          if(!canRotate(1)) {
            gameStarted = false;
          }
        }
      }
    }
  }
}

// Check if the currentPiece can rotate a given direction (Currently without wall kicks, will add soon)
bool canRotate(int direction) {
  int tempRotation = currentRotation;
  double tempRelatives[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
  wallKickBuffer[0] = 0;
  wallKickBuffer[1] = 0;

  // Update temporary relative positions to the potential new positions
  if(direction == 0) {
    for(int index = 0; index<4; index++) {
      tempRelatives[index][0] = currentRelatives[index][1]*-1;
      tempRelatives[index][1] = currentRelatives[index][0];
    }
    tempRotation++;
    if(tempRotation > 3) {
      tempRotation = 0;
    }
  } else {
    for(int index = 0; index<4; index++) {
      tempRelatives[index][0] = currentRelatives[index][1];
      tempRelatives[index][1] = currentRelatives[index][0]*-1;
    }
    tempRotation--;
    if(tempRotation < 0) {
      tempRotation = 3;
    }
  }

  // Go through each tempRelative to find if any are either out of bounds or overlap with other tiles
  bool wallKick = false;
  for(int index = 0; index<4; index++) {
    if(inBounds(currentRotationPoint[0]+tempRelatives[index][0],currentRotationPoint[1]+tempRelatives[index][1])) {
      if(mainGrid[int(currentRotationPoint[0]+tempRelatives[index][0])][int(currentRotationPoint[1]+tempRelatives[index][1])] != -1) {
        wallKick = true;
      }
    } else {
      wallKick = true;
    }
  }
  
  if(wallKick) {
    int checkingOffsets[4][4][5][2] = {{{/*Blank space*/},{{0,0},{-1,0},{-1,1},{0,-2},{-1,-2}},{/*Blank space*/},{{0,0},{1,0},{1,1},{0,-2},{1,-2}}},{{{0,0},{1,0},{1,-1},{0,2},{1,2}},{/*Blank space*/},{{0,0},{1,0},{1,-1},{0,2},{1,2}},{/*Blank space*/}},{{/*Blank space*/},{{0,0},{-1,0},{-1,1},{0,-2},{-1,-2}},{/*Blank space*/},{{0,0},{1,0},{1,1},{0,-2},{1,-2}}},{{{0,0},{-1,0},{-1,-1},{0,2},{-1,2}},{/*Blank space*/},{{0,0},{-1,0},{-1,-1},{0,2},{-1,2}},{/*Blank space*/}}};
    int linePieceOffsets[4][4][5][2] = {{{/*Blank space*/},{{0,0},{-2,0},{1,0},{-2,-1},{1,2}},{/*Blank space*/},{{0,0},{-1,0},{2,0},{-1,2},{2,-1}}},{{{0,0},{2,0},{-1,0},{2,1},{-1,-2}},{/*Blank space*/},{{0,0},{-1,0},{2,0},{-1,2},{2,-1}},{/*Blank space*/}},{{/*Blank space*/},{{0,0},{1,0},{-2,0},{1,-2},{-2,1}},{/*Blank space*/},{{0,0},{2,0},{-1,0},{2,1},{-1,-2}}},{{{0,0},{1,0},{-2,0},{1,-2},{-2,1}},{/*Blank space*/},{{0,0},{-2,0},{1,0},{-2,-1},{1,2}},{/*Blank space*/}}};
    

    bool safeLocationFound = false;
    for(int index = 0; index<5; index++) {
      int safeCount = 0;
      for(int jndex = 0; jndex<4; jndex++) {
        int posToCheck[2] = {int(currentRotationPoint[0] + tempRelatives[jndex][0]) + checkingOffsets[currentRotation][tempRotation][index][0],int(currentRotationPoint[1] + tempRelatives[jndex][1]) + checkingOffsets[currentRotation][tempRotation][index][1]};
        if(currentType == 0) {
          posToCheck[0] = currentRotationPoint[0] + tempRelatives[jndex][0] + linePieceOffsets[currentRotation][tempRotation][index][0];
          posToCheck[1] = currentRotationPoint[0] + tempRelatives[jndex][1] + linePieceOffsets[currentRotation][tempRotation][index][1];
        }

        if(inBounds(posToCheck[0],posToCheck[1])) {
          if(mainGrid[posToCheck[0]][posToCheck[1]] == -1) {
            safeCount++;
            if(safeCount == 4) {
              safeLocationFound = true;
              wallKickBuffer[0] = checkingOffsets[currentRotation][tempRotation][index][0];
              wallKickBuffer[1] = checkingOffsets[currentRotation][tempRotation][index][1];
              if(currentType == 0) {
                wallKickBuffer[0] = linePieceOffsets[currentRotation][tempRotation][index][0];
                wallKickBuffer[1] = linePieceOffsets[currentRotation][tempRotation][index][1];
              }
              break;
            }
          } else {
            break;
          }
        } else {
          break;
        }
      }
      if(safeLocationFound) {
        break;
      }
    }
    return safeLocationFound;
  } else {
    return true;
  }
}

// Will rotate the currentPiece in the given direction
void rotatePiece(int direction) {
  double tempRelatives[4][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};

  // Update temporary relative positions to the potential new positions
  if(direction == 0) {
    for(int index = 0; index<4; index++) {
      tempRelatives[index][0] = currentRelatives[index][1]*-1;
      tempRelatives[index][1] = currentRelatives[index][0];
    }
    currentRotation++;
    if(currentRotation > 3) {
      currentRotation = 0;
    }
  } else {
    for(int index = 0; index<4; index++) {
      tempRelatives[index][0] = currentRelatives[index][1];
      tempRelatives[index][1] = currentRelatives[index][0]*-1;
    }
    currentRotation--;
    if(currentRotation < 0) {
      currentRotation = 3;
    }
  }

  // Update currentLocations to oldLocations, and update all the current Tetromino Variables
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

// Checks if the current Tetromino can move in the given direction
bool canMove(int direction) {

  // Takes the int direction (0-2) and turns it into an array that is applied more conveniently
  int directionToCheck[2] = {0,0};
  if(direction == 0) {
    directionToCheck[0]++;
  } else if(direction == 2) {
    directionToCheck[1]++;
  } else if(direction == 1) {
    directionToCheck[0]--;
  }

  // Check if each potential position is in bounds and doesn't overlap other tiles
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

// Will move the currentPiece in the given direction
void movePiece(int direction) {

  // Takes the int direction (0-2) and turns it into an array that is applied more conveniently
  int directionToMove[2] = {0,0};
  if(direction == 0) {
    directionToMove[0]++;
  } else if(direction == 2) {
    directionToMove[1]++;
  } else if(direction == 1) {
    directionToMove[0]--;
  }

  // Sets current Tetromino Variables into old, and updates to new data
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

// Will move the current Tetromino as far down as it can, before making a new piece. Also checks for line clearing and scoring
void dropPiece() {
  int possibleScores[4] = {40,100,300,1200};

  // Forces down as far as it can and creates new piece
  while(canMove(2)) {
    movePiece(2);
  }
  newPiece();

  // Finds what rows were placed within, as to not check them twice
  int linesCleared = 0;
  int rows[4] = {-1,-1,-1,-1};
  for(int scanIndex = 0; scanIndex<4; scanIndex++) {
    if(indexOf(rows, oldLocations[scanIndex][1]) == -1) {
      rows[indexOf(rows,-1)] = oldLocations[scanIndex][1];
    }
  }

  // Makes sure that everything is in descending order
  bool inOrder = false;
  while(!inOrder) {
    inOrder = true;
    for(int sortingIndex = 0; sortingIndex<3; sortingIndex++) {
      if(rows[sortingIndex] < rows[sortingIndex+1]) {
        inOrder = false;
        int tempValue = rows[sortingIndex+1];
        rows[sortingIndex+1] = rows[sortingIndex];
        rows[sortingIndex] = tempValue;
      }
    }
  }


  // Scan through each row placed within, checking if it is full
  for(int index = 0; index<4; index++) {
    if(rows[index] != -1) {
      bool fullRow = true;
      for(int col = 0; col<10; col++) {
        if(mainGrid[col][rows[index]+linesCleared] == -1) {
          fullRow = false;
          break;
        }
      }
      
      // If a row is found to be full, update what lines need to be offset and by how much
      if(fullRow) {
        linesCleared++;
        for(int row = rows[index]; row>=0; row--) {
          for(int col = 0; col<10; col++) {
            if(row == 0) {
              mainGrid[col][row] = -1;
            } else {
              mainGrid[col][row+linesCleared-1] = mainGrid[col][row+linesCleared-2];
            }
          }
        }
      }
    }
  }

  // Updates the grid data only if lines were actually filled
  if(linesCleared > 0) {
    combo++;

    // Redraw playable grid area
    playSound(1046.5,200);
    clearGrid();
    playSound(523.25,200);
    drawGrid();
    updateBlocks(false);

    // Update score value and display
    score+=possibleScores[linesCleared-1]*combo;
    updateScore(0);
  } else {
    
    // Clear combo if no lines were cleared
    combo = 0;
  }

  // Reset Auto Drop Variables
  dropTime = millis();
  dropTick = 0;
}

// Updates the visuals of the currentPiece
void updateBlocks(bool full) {

  // If the bool full is true, it will clear the old position
  if(full) {
    for(int removalIndex = 0; removalIndex<4; removalIndex++) {
        drawLargePixel(oldLocations[removalIndex][0],oldLocations[removalIndex][1],0);
    }
  }

  // Draw the current position
  for(int newIndex = 0; newIndex<4; newIndex++) {
    drawLargePixel(currentLocations[newIndex][0],currentLocations[newIndex][1],colorsList[currentType]);
  }
}

// Clears the playable grid
void clearGrid() {
  matrix.fillRect(6,5,20,40,0);
}

// Draws every tile of the playable grid with colors
void drawGrid() {
  for(int col = 0; col<10; col++) {
    for(int row = 0; row<20; row++) {
      if(mainGrid[col][row] != -1) {
        drawLargePixel(col,row,colorsList[mainGrid[col][row]]);
      }
    }
  }
}

// Draws a 2x2 square at the given position, with the given color
void drawLargePixel(int x, int y, uint16_t color) {
  updateTruePos(x,y);
  matrix.drawPixel(truePosBuffer[0],  truePosBuffer[1]  ,   color);
  matrix.drawPixel(truePosBuffer[0]+1,truePosBuffer[1]  ,   color);
  matrix.drawPixel(truePosBuffer[0],  truePosBuffer[1]+1,   color);
  matrix.drawPixel(truePosBuffer[0]+1,truePosBuffer[1]+1,   color);
}

// Draws the "SCORE" text label at the 49th row, yOff used for Title Screen
void drawScoreLabel(int yOff) {
  int charArrLengths[5] = {10,9,10,12,13};
  int charRelatives[5][13][2] = {{{0,1},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,0},{3,3},{0,0},{0,0},{0,0}},{{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,4},{3,1},{3,3},{0,0},{0,0},{0,0},{0,0}},{{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,4},{3,1},{3,2},{3,3},{0,0},{0,0},{0,0}},{{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{2,0},{2,2},{2,3},{3,1},{3,4},{0,0}},{{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,0},{3,4}}};
  for(int index = 0; index<5; index++) {
    for(int drawingIndex = 0; drawingIndex<charArrLengths[index]; drawingIndex++) {
      matrix.drawPixel((index*5)+charRelatives[index][drawingIndex][0]+4,yOff+48+charRelatives[index][drawingIndex][1],TB_COLOR);
    }
  }
}

// Draws the current score at the 56th row, yOff used for Title Screen
void updateScore(int yOff) {

  // Clear old score visuals
  matrix.fillRect(4,55,24,5,0);

  // Convert score into a string for reading individual values
  String sScore = String(score);
  int zeroCount = 5 - sScore.length();

  // Column position to draw at
  int numPos = 4;

  // Draws the filler zeros that are not displayed in a normal int
  while(zeroCount > 0) {
    drawNumber(0,numPos,55+yOff);
    numPos+=5;
    zeroCount--;
  }

  // Go through each number, drawing it at their correct locations
  for(int scoreIndex = 0; scoreIndex<sScore.length(); scoreIndex++) {
    drawNumber(toInt(sScore.charAt(scoreIndex)),numPos,55+yOff);
    numPos+=5;
  }

  // If the score is exactly zero, it won't display the final zero without this
  if(score == 0) {
    drawNumber(0,numPos-5,55+yOff);
  }

  // Update highscore
  if(score>highScore) {
    highScore = score;
    EEPROM.write(eepromAddress,score);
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

// Draws a given letter at the given position
void drawChar(int whichChar, int x, int y) {
  int charsArrLengths[12] = {13,9,13,10,12,9,12,10,12,10,9,10};
  int chars[12][13][2] = {{{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,1},{3,3}},
                          {{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,4},{3,1},{3,3}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,0},{3,4}},
                          {{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,2},{2,4},{3,2},{3,3}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,2},{2,2},{3,0},{3,1},{3,2},{3,3},{3,4}},
                          {{1,0},{1,4},{2,0},{2,1},{2,2},{2,3},{2,4},{3,0},{3,4}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,1},{2,2},{3,0},{3,1},{3,2},{3,3},{3,4}},
                          {{0,1},{0,2},{0,3},{1,0},{1,4},{2,0},{2,4},{3,1},{3,2},{3,3}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,0},{1,2},{2,0},{2,2},{2,3},{3,1},{3,4}},
                          {{0,1},{0,4},{1,0},{1,2},{1,4},{2,0},{2,2},{2,4},{3,0},{3,3}},
                          {{0,0},{1,0},{2,0},{2,1},{2,2},{2,3},{2,4},{3,0},{4,0}},
                          {{0,0},{0,1},{0,2},{0,3},{0,4},{1,2},{2,1},{2,3},{3,0},{3,4}}};
  for(int charIndex = 0; charIndex<charsArrLengths[whichChar]; charIndex++) {
    matrix.drawPixel(x+chars[whichChar][charIndex][0],y+chars[whichChar][charIndex][1],TB_COLOR);
  }
}

// Returns if the given position is within the bounds of the playable grid
bool inBounds(int x, int y) {
  if(x < 10 && x >= 0 && y < 20 && y >= 0) {
    return true;
  }
  return false;
}

// Sets the truePosBuffer to the (x,y) of the LED Matrix from the given playable (x,y)
void updateTruePos(int x, int y) {
  truePosBuffer[0] = (x*2)+6;
  truePosBuffer[1] = (y*2)+5;
}

// Converts an alphanumeric character (An int bound within '') into an actual int
// Doesn't need to be a function, I just like it being here
int toInt(char stringToInt) {
  for(int tiIndex = 0; tiIndex<=10; tiIndex++) {
    if(stringToInt == (tiIndex + '0')) {
      return tiIndex;
    }
  }
}

// Returns the index of the target at the earliest location within the given array
int indexOf(int arr[], int target) {
  for (int i = 0; i < 4; i++) {
    if (arr[i] == target) {
      return i;
    }
  }
  return -1;
}

// Prints the entire grid into the Serial Monitor (To be removed after testing is complete)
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


