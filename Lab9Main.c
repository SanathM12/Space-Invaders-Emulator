
// Lab9Main.c
// Runs on MSPM0G3507
// Lab 9 ECE319K
// Your name
// Last Modified: 12/31/2023

#include <stdio.h>
#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "../inc/ST7735.h"
#include "../inc/Clock.h"
#include "../inc/LaunchPad.h"
#include "../inc/TExaS.h"
#include "../inc/Timer.h"
#include "../inc/ADC1.h"
#include "../inc/DAC5.h"
#include "SmallFont.h"
#include "LED.h"
#include "Switch.h"
#include "Sound.h"
#include "images/images.h"
// ****note to ECE319K students****
// the data sheet says the ADC does not work when clock is 80 MHz
// however, the ADC seems to work on my boards at 80 MHz
// I suggest you try 80MHz, but if it doesn't work, switch to 40MHz
void PLL_Init(void){ // set phase lock loop (PLL)
  // Clock_Init40MHz(); // run this line for 40MHz
  Clock_Init80MHz(0);   // run this line for 80MHz
}

uint32_t M=1;
uint32_t Random32(void){
  M = 1664525*M+1013904223;
  return M;
}
uint32_t Random(uint32_t n){
  return (Random32()>>16)%n;
}

// Declare state variables for FiFo
//        size, buffer, put and get indexes

typedef enum {dead,alive} status_t;
typedef enum {win,lose} state_t;
struct sprite {
    int32_t x, y, oldx, oldy, vx, vy, points;
    const uint16_t *image;
    status_t life;
};
typedef struct sprite sprite_t;
#define SIZE 20
#define FIX 100
#define RED 19
#define WHITE 16
#define GREEN 12
#define BLUE 17
#define ENGLISH 0
#define SPANISH 1
#define EASY 0
#define MEDIUM 1
#define HARD 2
int32_t static puti;
int32_t static geti;
int32_t static puti2;
int32_t static geti2;
sprite_t static Missiles[SIZE];
sprite_t static alienMissiles[SIZE];
state_t endGame;
uint32_t score = 0;
uint32_t difficulty;

void Fifo1_Init(){
  puti = geti = 0;
}
uint32_t Fifo1_Empty() {
    return (puti == geti);
}

uint32_t Fifo1_Put(sprite_t *missle){
   if (((puti+1)%SIZE) == geti) return 0;

   Missiles[puti] = *missle;
   puti = (puti+1)%SIZE;
   return 1;

}

uint32_t Fifo1_Get(){
    if (puti == geti) return 0;

    //*missile = Missiles[geti];
    geti = (geti + 1)%SIZE;
    return 1;

}

void Fifo2_Init(){
  puti2 = geti2 = 0;
}
uint32_t Fifo2_Empty() {
    return (puti2 == geti2);
}

uint32_t Fifo2_Put(sprite_t *missle){
   if (((puti2+1)%SIZE) == geti2) return 0;

   alienMissiles[puti2] = *missle;
   puti2 = (puti2+1)%SIZE;
   return 1;

}

uint32_t Fifo2_Get(){
    if (puti2 == geti2) return 0;

    //*missile = Missiles[geti];
    geti2 = (geti2 + 1)%SIZE;
    return 1;

}

uint32_t Sample;
uint32_t Drawn;
uint32_t Count;
sprite_t Enemy[15];
sprite_t Player = {10, 150, 0, 0, 0, 0,0, PlayerShip0, alive};
uint32_t Start;
uint32_t GameOver = 0;
uint32_t ammo;
uint32_t timing;
uint32_t timings[] = {18, 16, 14};

uint32_t ammos[] = {25, 20, 17};

void initEnemy() {
    for(int32_t i = 0; i < 5; i++) {
        Enemy[i].x = 20*i*FIX;
        Enemy[i].y = 30*FIX ;
        Enemy[i].vx = 50;
        Enemy[i].vy = 0;
        Enemy[i].image = SmallEnemy30pointA;
        Enemy[i].life = alive;
        Enemy[i].points = 30;
    }
    for(int32_t i = 5; i < 10; i++) {
        Enemy[i].x = 20*(i-5)*FIX;
        Enemy[i].y = 50*FIX;
        Enemy[i].vx = 50;
        Enemy[i].vy = 0;
        Enemy[i].image = SmallEnemy20pointA;
        Enemy[i].life = alive;
        Enemy[i].points = 20;
    }
    for(int32_t i = 10; i < 15; i++) {
        Enemy[i].x = 20*(i-10)*FIX;
        Enemy[i].y = 70*FIX;
        Enemy[i].vx = 50;
        Enemy[i].vy = 0;
        Enemy[i].image = SmallEnemy10pointA;
        Enemy[i].life = alive;
        Enemy[i].points = 10;
    }
}

uint32_t NeedToDraw ;
uint32_t Fire;
void Move(void){ int i;
    for(i=0; i<15; i++){
        //if(Enemy[i].life == alive){
            if ((Enemy[i].x/FIX<=0)) {
                for (int j = 0; j < 15; j++) {
                    Enemy[j].vx = 50;
                    Enemy[j].oldy = Enemy[j].y;
                    Enemy[j].y += 25;
                }
            }
            if ((Enemy[i].x/FIX>=118)) {
                for (int j = 0; j < 15; j++) {
                    Enemy[j].vx = -50;
                    Enemy[j].oldy = Enemy[j].y;
                    Enemy[j].y += 25;
                }
            }

            Enemy[i].oldx = Enemy[i].x;
            Enemy[i].x += Enemy[i].vx; // integration

        //}
    }

}
uint32_t checkWin() {
    for(int i = 0; i < 15; i++) {
        if (Enemy[i].life == alive) {
            return 0;
        }
    }
    return 1;
}

void moveMissile() {
    for(int i = 0; i < SIZE; i++) {
        if (Missiles[i].life == alive) {
            Missiles[i].oldy = Missiles[i].y;
            Missiles[i].y += Missiles[i].vy;
        }
    }

}
void drawMissiles() {
    for(int i = 0; i < SIZE; i++) {
        if (Missiles[i].life == alive) {
            ST7735_DrawBitmap(Missiles[i].oldx,Missiles[i].oldy,blackBoxMissile,2,4);

            ST7735_DrawBitmap(Missiles[i].x,Missiles[i].y,Missiles[i].image,2,4);
        }
    }
}
void drawEnemies1() {
    for (int32_t i = 0; i < 15; i++) {
           if (i < 5) {Enemy[i].image = SmallEnemy30pointA;}
           if ((i >= 5) && (i < 10)) {Enemy[i].image = SmallEnemy20pointA;}
           if (i >= 10) {Enemy[i].image = SmallEnemy30pointA;}
      }

    for (int32_t i = 0; i < 15; i++) {
       if (Enemy[i].life == alive) {
           ST7735_DrawBitmap(Enemy[i].oldx/FIX,Enemy[i].oldy/FIX,blackbox,16,10);
           ST7735_DrawBitmap(Enemy[i].x/FIX,Enemy[i].y/FIX,Enemy[i].image,16,10);
       } else {
           ST7735_DrawBitmap(Enemy[i].x/FIX,Enemy[i].y/FIX,blackbox,16,10);
       }
  }
}
void drawEnemies2() {
    for (int32_t i = 0; i < 15; i++) {
           if (i < 5) {Enemy[i].image = SmallEnemy30pointB;}
           if ((i >= 5) && (i < 10)) {Enemy[i].image = SmallEnemy20pointB;}
           if (i >= 10) {Enemy[i].image = SmallEnemy30pointB;}
      }

    for (int32_t i = 0; i < 15; i++) {
       if (Enemy[i].life == alive) {
           ST7735_DrawBitmap(Enemy[i].oldx/FIX,Enemy[i].oldy/FIX,blackbox,16,10);
           ST7735_DrawBitmap(Enemy[i].x/FIX,Enemy[i].y/FIX,Enemy[i].image,16,10);
       } else {
           ST7735_DrawBitmap(Enemy[i].x/FIX,Enemy[i].y/FIX,blackbox,16,10);
       }
  }
}
void movePlayer(int newPosition) {
    Player.oldx = Player.x;
    Player.x = newPosition;
}

int32_t distance(int32_t x1, int32_t x2, int32_t y1, int32_t y2) {
    int32_t xdistance = x1 - x2;
    int32_t ydistance = y1 - y2;

    if (xdistance < 0) {
        xdistance *= -1;
    }
    if (ydistance < 0) {
        ydistance *= -1;
    }
    if (xdistance > ydistance) {
        return xdistance;
    }
    return ydistance;
}

void checkMissileCollision() {
    int32_t d;
    uint32_t i = geti;
    while (i != puti){
        if (Missiles[i].y < 0) {
            Fifo1_Get();
            if (checkWin()) {
                    GameOver = 1;
                    endGame = win;
            }
            else if (ammo == 0) {
                GameOver = 1;
                endGame = lose;
            }
        }
        for (int j = 0; j < 15; j++) {
            d = distance(Missiles[i].x + 1, Enemy[j].x/FIX + 8, Missiles[i].y - 2, Enemy[j].y/FIX - 5);
            if (d < 5) {
                if(Enemy[j].life == alive) {
                    score += Enemy[j].points;
                    Missiles[i].life = dead;
                    Fifo1_Get();
                    LED_On(RED);
                    if (checkWin()) {
                        GameOver = 1;
                        endGame = win;
                    }
                    else if (ammo == 0) {
                        GameOver = 1;
                        endGame = lose;
                    }
                    Sound_Killed();
                }
                Enemy[j].life = dead;


            }
        }
        i = (i+1)%SIZE;
    }
}

void randomMissile() {
    uint32_t n;
    if (Count % 20 > timings[difficulty]) {
        n = Random(15);
        if (Enemy[n].life == alive) {
            sprite_t newMissile = {Enemy[n].x/FIX + 8,Enemy[n].y/FIX,Enemy[n].x/FIX+8,0,0,2,0,missile, alive};
            Fifo2_Put(&newMissile);
        }

    }

}
void moveAlienMissile() {
    for(int i = 0; i < SIZE; i++) {
            if (alienMissiles[i].life == alive) {
                alienMissiles[i].oldy = alienMissiles[i].y;
                alienMissiles[i].y += alienMissiles[i].vy;
            }
        }
}

void drawAlienMissiles() {
    for(int i = 0; i < SIZE; i++) {
        if (alienMissiles[i].life == alive) {
            ST7735_DrawBitmap(alienMissiles[i].oldx,alienMissiles[i].oldy,blackBoxMissile,2,4);

            ST7735_DrawBitmap(alienMissiles[i].x,alienMissiles[i].y,alienMissiles[i].image,2,4);
        }
    }
}
void checkAlienMissileCollision() {
    int32_t d;
    uint32_t i = geti2;
    while (i != puti2){
        if (alienMissiles[i].y >=160) {
            ST7735_DrawBitmap(alienMissiles[i].x,alienMissiles[i].y,blackBoxMissile,2,4);
            Fifo2_Get();

        }
        d = distance(alienMissiles[i].x + 1, Player.x + 9, alienMissiles[i].y - 2, Player.y - 4);
        if (d < 5) {
            if(Player.life == alive) {
                alienMissiles[i].life = dead;
                Fifo2_Get();
                Sound_Explosion();

            }
            Player.life = dead;

        }

        i = (i+1)%SIZE;
    }
}




// games  engine runs at 30Hz
void TIMG12_IRQHandler(void){uint32_t pos,msg;
  if((TIMG12->CPU_INT.IIDX) == 1){ // this will acknowledge
    GPIOB->DOUTTGL31_0 = GREEN; // toggle PB27 (minimally intrusive debugging)
    GPIOB->DOUTTGL31_0 = GREEN; // toggle PB27 (minimally intrusive debugging)
// game engine goes here
    if (Start) {
    // 1) sample slide pot

    Sample = ADCin();
    // 2) read input switches
    static uint32_t last0=0;
    uint32_t now0 = GPIOA->DIN31_0&(1<<16);
    if((now0 != 0)&&(last0 == 0)&&(ammo > 0)){
    // just touched, runs once per touch
        Fire = 1;
        sprite_t newMissile = {(Sample*104/4096)+9, 142, (Sample*104/4096)+9, 0,0, -2,0, missile, alive};
        Fifo1_Put(&newMissile);
        ammo--;
        LED_On(WHITE);
        Sound_Shoot();
    }
    if((now0 == 0)&&(last0 != 1)){
    // just released, runs once per release
        LED_Off(WHITE);
    }
    last0 = now0;

    // 3) move sprites
    randomMissile();
    checkMissileCollision();
    checkAlienMissileCollision();
    Move();
    movePlayer(Sample * 104/ 4096);
    moveAlienMissile();
    moveMissile();
    if (checkWin()) {
        GameOver = 1;
        endGame = win;
    }
    // 4) start sounds
    // 5) set semaphore
    NeedToDraw = 1;
    // NO LCD OUTPUT IN INTERRUPT SERVICE ROUTINES
    GPIOB->DOUTTGL31_0 = GREEN; // toggle PB27 (minimally intrusive debugging)
    }
  }
}
uint8_t TExaS_LaunchPadLogicPB27PB26(void){
  return (0x80|((GPIOB->DOUT31_0>>26)&0x03));
}

typedef enum {English, Spanish, Portuguese, French} Language_t;
Language_t myLanguage=English;
typedef enum {HELLO, GOODBYE, LANGUAGE} phrase_t;
const char Hello_English[] ="Hello";
const char Hello_Spanish[] ="\xADHola!";
const char Hello_Portuguese[] = "Ol\xA0";
const char Hello_French[] ="All\x83";
const char Goodbye_English[]="Goodbye";
const char Goodbye_Spanish[]="Adi\xA2s";
const char Goodbye_Portuguese[] = "Tchau";
const char Goodbye_French[] = "Au revoir";
const char Language_English[]="English";
const char Language_Spanish[]="Espa\xA4ol";
const char Language_Portuguese[]="Portugu\x88s";
const char Language_French[]="Fran\x87" "ais";
const char *Phrases[3][4]={
  {Hello_English,Hello_Spanish,Hello_Portuguese,Hello_French},
  {Goodbye_English,Goodbye_Spanish,Goodbye_Portuguese,Goodbye_French},
  {Language_English,Language_Spanish,Language_Portuguese,Language_French}
};
char AmmoEnglish[] = "Ammo:";
char AmmoSpanish[] = "Muni:";
char ScoreEnglish[] = "Score:";
char ScoreSpanish[] = "Punta:";
char *ammoLang[] = {AmmoEnglish, AmmoSpanish};
char *scoreLang[] = {ScoreEnglish, ScoreSpanish};
int ammoSize[] = {5, 5};
int scoreSize[] = {6, 6};
// use main1 to observe specal characters
int main1(void){ // main1
    char l;
  __disable_irq();
  PLL_Init(); // set bus speed
  LaunchPad_Init();
  ST7735_InitPrintf();
  ST7735_FillScreen(0x0000);            // set screen to black
  for(phrase_t myPhrase=HELLO; myPhrase<= GOODBYE; myPhrase++){
    for(Language_t myL=English; myL<= French; myL++){
         ST7735_OutString((char *)Phrases[LANGUAGE][myL]);
      ST7735_OutChar(' ');
         ST7735_OutString((char *)Phrases[myPhrase][myL]);
      ST7735_OutChar(13);
    }
  }
  Clock_Delay1ms(3000);
  ST7735_FillScreen(0x0000);       // set screen to black
  l = 128;
  while(1){
    Clock_Delay1ms(2000);
    for(int j=0; j < 3; j++){
      for(int i=0;i<16;i++){
        ST7735_SetCursor(7*j+0,i);
        ST7735_OutUDec(l);
        ST7735_OutChar(' ');
        ST7735_OutChar(' ');
        ST7735_SetCursor(7*j+4,i);
        ST7735_OutChar(l);
        l++;
      }
    }
  }
}

// use main2 to observe graphics
int main2(void){ // main2
  __disable_irq();
  PLL_Init(); // set bus speed
  LaunchPad_Init();
  ST7735_InitPrintf();
    //note: if you colors are weird, see different options for
    // ST7735_InitR(INITR_REDTAB); inside ST7735_InitPrintf()
  ST7735_FillScreen(ST7735_BLACK);
  ST7735_DrawBitmap(22, 159, PlayerShip0, 18,8); // player ship bottom
  ST7735_DrawBitmap(53, 151, Bunker0, 18,5);
  ST7735_DrawBitmap(42, 159, PlayerShip1, 18,8); // player ship bottom
  ST7735_DrawBitmap(62, 159, PlayerShip2, 18,8); // player ship bottom
  ST7735_DrawBitmap(82, 159, PlayerShip3, 18,8); // player ship bottom
  ST7735_DrawBitmap(0, 9, SmallEnemy10pointA, 16,10);
  ST7735_DrawBitmap(20,9, SmallEnemy10pointB, 16,10);
  ST7735_DrawBitmap(40, 9, SmallEnemy20pointA, 16,10);
  ST7735_DrawBitmap(60, 9, SmallEnemy20pointB, 16,10);
  ST7735_DrawBitmap(80, 9, SmallEnemy30pointA, 16,10);

  for(uint32_t t=500;t>0;t=t-5){
    SmallFont_OutVertical(t,104,6); // top left
    Clock_Delay1ms(50);              // delay 50 msec
  }
  ST7735_FillScreen(0x0000);   // set screen to black
  ST7735_SetCursor(1, 1);
  ST7735_OutString("GAME OVER");
  ST7735_SetCursor(1, 2);
  ST7735_OutString("Nice try,");
  ST7735_SetCursor(1, 3);
  ST7735_OutString("Earthling!");
  ST7735_SetCursor(2, 4);
  ST7735_OutUDec(1234);
  while(1){
  }
}

uint32_t Input;
// use main3 to test switches and LEDs
int main3(void){ // main3
  __disable_irq();
  PLL_Init(); // set bus speed
  LaunchPad_Init();
  Switch_Init(); // initialize switches
  LED_Init(); // initialize LED
  while(1){
    // write code to test switches and LEDs
      Input = Switch_In();
      Input &= ~(3<<10);
      if (Input & (1 << 16)) {
          LED_On(WHITE);
          LED_On(GREEN);
      }


      if (Input & (1 << 17)) {
          LED_On(BLUE);
          LED_On(RED);

      }
      LED_Off(12);
      LED_Off(16);
          LED_Off(17);
          LED_Off(19);




  }
}
// use main4 to test sound outputs
int main4(void){ uint32_t last=0,now;
  __disable_irq();
  PLL_Init(); // set bus speed
  LaunchPad_Init();
  Switch_Init(); // initialize switches
  LED_Init(); // initialize LED
  Sound_Init();  // initialize sound
  TExaS_Init(ADC0,6,0); // ADC1 channel 6 is PB20, TExaS scope
  __enable_irq();
  while(1){
    now = Switch_In(); // one of your buttons
    now = (now >> 16);
    if((last == 0)&&(now == 1)){
      Sound_Shoot(); // call one of your sounds
    }
    if((last == 0)&&(now == 2)){
      Sound_Killed(); // call one of your sounds
    }
    if((last == 0)&&(now == 4)){
      Sound_Explosion(); // call one of your sounds
    }
    if((last == 0)&&(now == 8)){
      Sound_Fastinvader1(); // call one of your sounds
    }
    // modify this to test all your sounds
  }
}


char strScore[20];
char strAmmo[20];
uint32_t language;
char easyEnglish[] = "Easy";
char easySpanish[] = "Facil";
char mediumEnglish[] = "Medium";
char mediumSpanish[] = "Medio";
char hardEnglish[] = "Hard";
char hardSpanish[] = "dificil";

char *Difficulty[3][2] = {
      {easyEnglish, easySpanish},
      {mediumEnglish, mediumSpanish},
      {hardEnglish, hardSpanish}
};

char selectEnglish[] = "Select";
char selectSpanish[] = "Seleccione";
char *select[] = {selectEnglish, selectSpanish};
char difficultyEnglish[] = "Difficulty";
char difficultySpanish[] = "Dificultad";
char *difficultyText[] = {difficultyEnglish, difficultySpanish};
char pressEnglish[] = "Press DOWN";
char pressSpanish[] = "Presione ABAJO";
char *PressText[] = {pressEnglish, pressSpanish};
char toSelectEnglish[] = "to Select";
char toSelectSpanish[] = "para Seleccionar";
char *toSelect[] = {toSelectEnglish, toSelectSpanish};
uint32_t justEnded = 1;

char gameOverEnglish[] = "Game Over";
char gameOverSpanish[] = "Juego Terminado";
char *gameOver[] = {gameOverEnglish, gameOverSpanish};

char wonEnglish[] = "You Won!";
char wonSpanish[] = "Ganaste!";
char *wonText[] = {wonEnglish, wonSpanish};



// ALL ST7735 OUTPUT MUST OCCUR IN MAIN
int main(void){ // final main
  __disable_irq();
  PLL_Init(); // set bus speed
  LaunchPad_Init();
  ST7735_InitPrintf();
  Fifo1_Init();
  //Fifo2_Init();
    //note: if you colors are weird, see different options for
    // ST7735_InitR(INITR_REDTAB); inside ST7735_InitPrintf()
  ST7735_FillScreen(ST7735_BLACK);
  ADCinit();     //PB18 = ADC1 channel 5, slidepot
  Switch_Init(); // initialize switches
  LED_Init();    // initialize LED
  Sound_Init();  // initialize sound
  TExaS_Init(0,0,&TExaS_LaunchPadLogicPB27PB26); // PB27 and PB26
    // initialize interrupts on TimerG12 at 30 Hz
  TimerG12_IntArm(80000000/30,2);
  // initialize all data structures
  initEnemy();
  NeedToDraw = 1;
  __enable_irq();
  ST7735_FillScreen(0x0000);   // set screen to black
    ST7735_SetCursor(1, 1);
    ST7735_OutString("Welcome to");
    ST7735_SetCursor(1, 2);
    ST7735_OutString("Space Invaders!");
    ST7735_SetCursor(1, 3);
    ST7735_OutString("Select Language");
    ST7735_SetCursor(1, 5);
    ST7735_OutString("English (DOWN)");
    ST7735_SetCursor(1, 7);
   ST7735_OutString("Espa\xA4ol (DERECHA)");
    ST7735_SetCursor(2, 4);
    while (!((Switch_In() >> 16)|| (Switch_In() >> 17))) {}
    if ((Switch_In() >> 16) == 1) {
        language = ENGLISH;
    } else {
        language = SPANISH;
    }

    ST7735_FillScreen(0x0000);// set screen to black
    Clock_Delay1ms(1000);
    while (!((Switch_In() >> 16)|| (Switch_In() >> 17))) {
        ST7735_SetCursor(1, 1);
        ST7735_OutString(select[language]);
        ST7735_SetCursor(1, 2);
        ST7735_OutString(difficultyText[language]);
        Sample = ADCin();
        if (Sample < 4095/3) {
            difficulty = EASY;
        } else if (Sample > 2*4095/3){
            difficulty = HARD;
        } else {
            difficulty = MEDIUM;
        }
        ST7735_SetCursor(1, 5);
        ST7735_OutString("        ");
        ST7735_SetCursor(1, 5);
        ST7735_OutString(Difficulty[difficulty][language]);
        ST7735_SetCursor(1, 9);
        ST7735_OutString(PressText[language]);
        ST7735_SetCursor(1, 10);
        ST7735_OutString(toSelect[language]);
    }
    ST7735_FillScreen(0x0000);
    Clock_Delay1ms(1000);
    Start = 1;
    ammo = ammos[difficulty];
while (1) {

  while(!GameOver){
    // wait for semaphore
      while (!NeedToDraw) {}
       // clear semaphore
      NeedToDraw = 0;
       // update ST7735R
      Count++;
      if (Count % 20 > 10) {
          drawEnemies1();
      } else {
          drawEnemies2();
      }
      if (Player.life == alive) {
          ST7735_DrawBitmap(0,150,blackBoxPlayer,120,8);
          ST7735_DrawBitmap(Player.x,Player.y,Player.image,18,8);
      } else {
          ST7735_DrawBitmap(Player.x,Player.y,blackBoxPlayer,18,8);
          GameOver = 1;
          endGame = lose;
      }

      drawMissiles();
      drawAlienMissiles();
      sprintf(strScore, "%d", score);
      ST7735_SetCursor(1, 0);
      ST7735_OutString(scoreLang[language]);
      ST7735_SetCursor(1+scoreSize[language], 0);
      ST7735_OutString(strScore);
      if (ammo < 10) {
          sprintf(strAmmo, "0%d", ammo);
      } else {
          sprintf(strAmmo, "%d", ammo);
      }
        ST7735_SetCursor(1, 1);
        ST7735_OutString(ammoLang[language]);
        ST7735_SetCursor(1+ammoSize[language], 1);
        ST7735_OutString(strAmmo);
      LED_Off(RED);
    // check for end game or level switch
  }
  if (justEnded) {
      ST7735_FillScreen(0x0000);
      justEnded = 0;
  }

  if (endGame == lose){
      ST7735_SetCursor(1, 1);
      ST7735_OutString(gameOver[language]);
      ST7735_SetCursor(1, 2);
      ST7735_OutString("You're Trash");
      ST7735_SetCursor(1, 3);
      ST7735_OutString(scoreLang[language]);
      ST7735_SetCursor(7, 3);
      ST7735_OutString(strScore);
  }
  else if (endGame == win) {
      ST7735_SetCursor(1, 1);
      ST7735_OutString(wonText[language]);
      LED_On(GREEN);
      Clock_Delay1ms(500);
      LED_Off(GREEN);
      Clock_Delay1ms(500);

  }
  if (Switch_In() >> 17 == 1) {
      GameOver = 0;
      initEnemy();
      Player.life = alive;
      ST7735_FillScreen(0x0000);
      ammo = ammos[difficulty];
      score = 0;
      justEnded = 1;
      for (int i =0; i< SIZE; i++) {
          alienMissiles[i].y = 161;
      }

  }

}
}
