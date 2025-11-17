// Sound.c
// Runs on MSPM0
// Sound assets in sounds/sounds.h
// Jonathan Valvano
// 11/15/2021 
#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "Sound.h"
#include "sounds/sounds.h"
#include "../inc/DAC5.h"
#include "../inc/Timer.h"


void SysTick_IntArm(uint32_t period, uint32_t priority){
  // write this
}
// initialize a 11kHz SysTick, however no sound should be started
// initialize any global variables
// Initialize the 5 bit DAC
uint32_t Index;
uint32_t Flag;
uint8_t *sound;
uint32_t c;
uint8_t Value;
void Sound_Init(void){
// write this

    DAC5_Init();
    Index = 0;
    Flag = 0;
    SysTick->CTRL = 0;
    SysTick->LOAD = 7273-1;
    SysTick->VAL = 0;
    SysTick->CTRL = 0x07;
    SCB->SHP[1] = (SCB->SHP[1]&(~0xC0000000))|0<<30;
  
}
void SysTick_Handler(void){ // called at 11 kHz
  // output one value to DAC if a sound is active

    if (Flag) {
        Value = sound[Index]/8;
        DAC5_Out(Value);
        Index = (Index + 1);
        if (Index >= c) {
            Flag = 0;
            SysTick->LOAD = 0;
        }
    }



}

//******* Sound_Start ************
// This function does not output to the DAC. 
// Rather, it sets a pointer and counter, and then enables the SysTick interrupt.
// It starts the sound, and the SysTick ISR does the output
// feel free to change the parameters
// Sound should play once and stop
// Input: pt is a pointer to an array of DAC outputs
//        count is the length of the array
// Output: none
// special cases: as you wish to implement
void Sound_Start(const uint8_t *pt, uint32_t count){
// write this
    SysTick->LOAD = 7273-1;
    Index = 0;
    SysTick->VAL = 0;
    sound = pt;
    c = count;
    Flag = 1;
}
void Sound_Shoot(void){
// write this
    Sound_Start(shoot, 4080);
  
}
void Sound_Stop(void){
  // either set LOAD to 0 or clear bit 1 in CTRL
  // write this
    SysTick->LOAD = 0;
}
void Sound_Killed(void){
// write this
    Sound_Start(invaderkilled, 3377);
  
}
void Sound_Explosion(void){
// write this
 Sound_Start(explosion, 2000);
}

void Sound_Fastinvader1(void){
  
}
void Sound_Fastinvader2(void){
  
}
void Sound_Fastinvader3(void){
  
}
void Sound_Fastinvader4(void){
  
}
void Sound_Highpitch(void){
  
}
