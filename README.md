# TI MSPM0+ Space Invaders Emulator

A custom implementation of the classic *Space Invaders* game on the TI MSPM0+ (ARM Cortex-M0+), featuring a dedicated controller PCB, real-time input handling, and audio output.

## Project Overview
This project recreates Space Invaders on a bare-metal embedded system using the MSPM0+ MCU.  
It includes:
- Real-time input handling using GPIO interrupts
- ADC-based controls
- DAC-driven audio output
- A custom controller PCB with display, buttons, LEDs, and speaker output

## Features
- **Game Logic:** Collision detection, sprite movement, enemy patterns, scoring
- **Display:** SPI-driven screen for rendering game frames
- **Inputs:**  
  - Buttons for movement and shooting  
  - ADC-based analog controls (optional)  
- **Audio:** DAC output for sound effects
- **Controller PCB:**  
  - Tactile buttons  
  - Status LEDs  
  - AUX output for speakers  

## Hardware Summary
- **MCU:** TI MSPM0+ (ARM Cortex-M0+)
- **Display:** SPI-based screen
- **Components:** Buttons, LEDs, DAC audio path, optional analog input
- **Custom PCB:** Designed for ergonomic gameplay and clean input routing

<img width="549" height="548" alt="Screenshot 2025-11-17 162241" src="https://github.com/user-attachments/assets/62f5474e-27f7-4072-9800-03b0cd614ede" />
