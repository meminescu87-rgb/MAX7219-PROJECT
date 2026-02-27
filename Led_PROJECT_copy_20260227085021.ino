#include <MD_MAX72xx.h>
#include <SPI.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define CS_PIN 10

MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

#define WIDTH 8
#define HEIGHT 32

int joyX = A0;
int joyY = A1;
int joyBtn = 2;

unsigned long dropTimer = 0;
int dropInterval = 400;

unsigned long lastMove = 0;
unsigned long lastRotate = 0;

byte arena[HEIGHT][WIDTH];

const byte PIECES[7][4][4] = {
  {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
  {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
  {{0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
  {{0,0,1,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
  {{1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
  {{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
  {{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}}
};

byte currentPiece[4][4];
int pieceX;
int pieceY;

void setup() {
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 8);
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  mx.clear();

  pinMode(joyBtn, INPUT_PULLUP);
  randomSeed(analogRead(0));

  spawnPiece();
}

void loop() {

  readJoystick();

  if (millis() - dropTimer > dropInterval) {

    pieceY++;

    if (collision()) {
      pieceY--;
      mergePiece();
      clearLines();
      spawnPiece();
    }

    dropTimer = millis();
  }

  draw();
}

void pixel(int x, int y, bool state) {
  int yMapped = HEIGHT - 1 - y;
  if (x < 0 || x >= WIDTH || yMapped < 0 || yMapped >= HEIGHT) return;
  mx.setPoint(x, yMapped, state);
}

void spawnPiece() {

  int type = random(0,7);

  for(int y=0;y<4;y++)
    for(int x=0;x<4;x++)
      currentPiece[y][x] = PIECES[type][y][x];

  pieceX = 2;
  pieceY = 0;

  if (collision()) {
    showGameOver();
    memset(arena,0,sizeof(arena));
  }
}

bool collision() {

  for(int y=0;y<4;y++)
    for(int x=0;x<4;x++)
      if(currentPiece[y][x]) {

        int ax = pieceX + x;
        int ay = pieceY + y;

        if(ax < 0 || ax >= WIDTH || ay >= HEIGHT) return true;
        if(arena[ay][ax]) return true;
      }

  return false;
}

void mergePiece() {

  for(int y=0;y<4;y++)
    for(int x=0;x<4;x++)
      if(currentPiece[y][x])
        arena[pieceY+y][pieceX+x] = 1;
}

void rotatePiece() {

  byte temp[4][4];
  byte backup[4][4];

  memcpy(backup,currentPiece,16);

  for(int y=0;y<4;y++)
    for(int x=0;x<4;x++)
      temp[x][3-y] = currentPiece[y][x];

  memcpy(currentPiece,temp,16);

  if(collision()) {
    memcpy(currentPiece,backup,16);
    return;
  }

  int maxX = 0;
  for(int x=0;x<4;x++)
    for(int y=0;y<4;y++)
      if(currentPiece[y][x])
        if(x+1 > maxX) maxX = x+1;

  if(pieceX > WIDTH - maxX)
    pieceX = WIDTH - maxX;
}

void clearLines() {

  for(int y=0;y<HEIGHT;y++) {

    bool full = true;

    for(int x=0;x<WIDTH;x++)
      if(!arena[y][x]) full = false;

    if(full) {

      for(int yy=y; yy>0; yy--)
        for(int x=0;x<WIDTH;x++)
          arena[yy][x] = arena[yy-1][x];

      for(int x=0;x<WIDTH;x++)
        arena[0][x] = 0;
    }
  }
}

void readJoystick() {

  if(millis() - lastMove < 120) return;

  int xVal = analogRead(joyX);
  int yVal = analogRead(joyY);

  int oldX = pieceX;
  int oldY = pieceY;

  if(xVal < 300) pieceX++;
  if(xVal > 700) pieceX--;

  if(collision()) pieceX = oldX;

  if(yVal > 700) {
    pieceY++;
    if(collision()) pieceY = oldY;
  }

  if(digitalRead(joyBtn)==LOW && millis()-lastRotate>200) {
    rotatePiece();
    lastRotate = millis();
  }

  lastMove = millis();
}

void draw() {

  mx.clear();

  for(int y=0;y<HEIGHT;y++)
    for(int x=0;x<WIDTH;x++)
      if(arena[y][x])
        pixel(x,y,true);

  for(int y=0;y<4;y++)
    for(int x=0;x<4;x++)
      if(currentPiece[y][x])
        pixel(pieceX+x,pieceY+y,true);

  mx.update();
}

void showGameOver() {

  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  mx.clear();

  // Aprinde tot ecranul
  for(int y=0;y<HEIGHT;y++)
    for(int x=0;x<WIDTH;x++)
      pixel(x,y,true);

  mx.update();
  delay(1000);

  mx.clear();
  mx.update();
  delay(500);

  // Aprinde din nou
  for(int y=0;y<HEIGHT;y++)
    for(int x=0;x<WIDTH;x++)
      pixel(x,y,true);

  mx.update();
  delay(1000);

  mx.clear();
  mx.update();

  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
}