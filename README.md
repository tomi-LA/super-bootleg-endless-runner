# SUPER BOOTLEG

A side-scrolling endless runner written in C for MINIX 3, developed as the final project for the Computer Laboratory (LCOM) course.

The game is built on top of custom hardware drivers implemented throughout the course laboratories and follows an interrupt-driven architecture for handling input, timing, and rendering.

---

## Overview

SUPER BOOTLEG is an endless runner where the player must avoid incoming obstacles and survive for as long as possible while the game gradually becomes faster and more challenging.

The project runs directly on MINIX 3 and communicates with hardware through drivers developed during the course assignments. Graphics rendering, input handling, timing, and game state management are all implemented manually in C.

Main features include:

* Interrupt-driven game loop
* Keyboard and mouse support
* Double-buffered graphics rendering
* Procedural obstacle generation
* Difficulty selection
* RTC integration for timekeeping
* Multiple game states and menus

---

## Gameplay

The player runs continuously while the world scrolls from right to left.

Obstacles appear procedurally and must be avoided by jumping over them. The player's score increases as they survive longer, and the game speed gradually increases throughout the session.

### Game States

| State     | Description                             |
| --------- | --------------------------------------- |
| Main Menu | Start, Settings and Exit options        |
| Settings  | Difficulty selection                    |
| Game      | Endless runner gameplay                 |
| Pause     | Temporarily suspends gameplay           |
| Game Over | Displays final score and replay options |

---

## Features

### Graphics

* VBE graphics mode (`0x11B`)
* Resolution: 1280 × 1024
* Direct-color rendering
* Double buffering
* Smooth screen updates

### Input

* Keyboard controls
* PS/2 mouse support
* Menu navigation through keyboard and mouse
* Proper make/break scancode handling

### Gameplay

* Endless runner mechanics
* Player movement and jumping
* Fast-fall mechanic
* Procedural obstacle generation
* Multiple difficulty levels
* Progressive speed increase

### RTC Integration

* Real-time clock display
* Date display
* Session record timestamps

---

## Controls

### Menus

| Input          | Action              |
| -------------- | ------------------- |
| ↑ / W          | Move selection up   |
| ↓ / S          | Move selection down |
| Enter / Space  | Confirm selection   |
| Mouse Movement | Hover buttons       |
| Left Click     | Select button       |
| Esc            | Exit game           |

### Gameplay

| Input         | Action     |
| ------------- | ---------- |
| Space / ↑ / W | Jump       |
| ↓ / S         | Fast-fall  |
| ← / A         | Move left  |
| → / D         | Move right |
| Esc / P       | Pause game |

### Pause and Game Over

| Input          | Action              |
| -------------- | ------------------- |
| ↑ / W          | Move selection up   |
| ↓ / S          | Move selection down |
| Enter / Space  | Confirm selection   |
| Mouse Movement | Hover buttons       |
| Left Click     | Select button       |
| Esc / P        | Resume or return    |

---

## Architecture

The project follows an event-driven architecture based on hardware interrupts.

The main event loop receives notifications from hardware devices and updates the corresponding game systems:

* Timer interrupts drive the game loop and animations
* Keyboard interrupts process player input
* Mouse interrupts handle cursor movement and button interaction
* RTC access provides date and time information

Rendering is performed using a double-buffered pipeline to reduce visible screen artifacts.

---

## Hardware Modules

| Device           | Purpose                             |
| ---------------- | ----------------------------------- |
| Timer (i8254)    | Game loop and timing                |
| Keyboard (i8042) | Keyboard input                      |
| Mouse (PS/2)     | Cursor and button interaction       |
| Graphics (VBE)   | Video mode management and rendering |
| RTC              | Time and date information           |

### External Libraries

* lcf
* xpm
* lm

---

## Project Structure

```text
project/
├── run.c
├── Makefile
├── assets/
│   ├── backgrounds/
│   ├── fonts/
│   └── sprites/
│
├── lib/
│   ├── devices/
│   │   ├── timer/
│   │   ├── kbc/
│   │   ├── keyboard/
│   │   ├── mouse/
│   │   ├── graphics/
│   │   └── rtc/
│   └── utils/
│
└── src/
    ├── app_state.h
    ├── menu/
    ├── game/
    ├── sprites/
    └── font/
```

---

## Requirements

* MINIX 3
* LCOM Framework (LCF)
* GCC Compiler

---

## Build and Execution

On the labs/project directory:

### Build

```sh
make
```

### Run

```sh
lcom_run proj
```

### Clean

```sh
make clean
```

Running `make` compiles all project modules and generates the required static libraries automatically.

---

## Screenshots

### Main Menu

![Main Menu](screenshots/main_menu.png)

### Settings

![Pause Menu](screenshots/settings.png)

### Gameplay

![Gameplay](screenshots/gameplay.png)

### Pause Menu

![Pause Menu](screenshots/pause_menu.png)

### Game Over

![Game Over](screenshots/game_over.png)

---

## Authors

**Group 2LEIC17_4**

| Name                            | Student Number |
| ------------------------------- | -------------- |
| Ana Isabel Oliveira             | up202205965    |
| Pedro Marques Moreira           | up202108844    |
| Pedro Miguel Malhão de Meireles | up202306104    |
| Tomás Silva                     | up202404344    |

---

## Technical Highlights

* Interrupt-driven architecture
* Double-buffered graphics pipeline
* Multiple devices integration
* Procedural obstacle generation
* Event-driven game loop
