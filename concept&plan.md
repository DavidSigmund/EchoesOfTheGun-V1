# Concept & Plan

## Concept

**Echoes of the Gun** is a top-down dungeon crawler with **bullet hell mechanics**, inspired by titles such as *Enter the Gungeon* and *The Binding of Isaac*.

The game features procedurally generated rooms that gradually increase in difficulty. Each room may contain enemies, items, or upgrades that allow the player to grow stronger over time. Progression is room-based, with increasing challenge and risk.

The control scheme is intentionally unconventional and physically engaging:

- **Movement** is handled via a dedicated joystick  
- **Aiming** is handled via a second joystick  
- **Shooting / interaction** is triggered using a sound sensor, requiring the player to shout in order to fire  

This control setup reinforces the chaotic and high-intensity nature of a bullet hell game.

---

## Development Plan

Development is divided into clear, incremental phases. Each phase adds a meaningful system or mechanic, ensuring that the game remains playable throughout development.

This structured approach helps manage complexity while ensuring that a complete and demonstrable experience always exists, even if not all features are implemented.

---

## Phase 1 — Hardware & Input Foundation

All hardware components and sensors are brought to a fully functional state.

**Includes:**

- Dual joystick input (movement & aiming)  
- Sound sensor for shooting and interaction  
- On-screen score display  
- Input validation and calibration  

A minimal test application verifies that each input source behaves consistently and reliably.

---

## Phase 2 — Core Movement & World Structure

The player character is introduced into a playable dungeon environment.

**Key features:**

- Player movement using joystick input  
- Room-based dungeon layout  
- World boundaries and collision detection  
- Player hitbox implementation  

By the end of this phase, the player can move freely within a bounded room.

---

## Phase 3 — Combat, Enemies & Items

This phase introduces challenge and progression.

**Features added:**

- Enemy entities with basic behavior  
- Player and enemy damage systems  
- Death mechanics for both player and enemies  
- Interactive items and pickups  
- Simple scoring system (e.g. enemies defeated)  

This phase establishes the main gameplay loop.

---

## Phase 4 — Visuals, Art & Narrative

Focus shifts to polish and immersion.

**Includes:**

- Pixel-art sprites and animations  
- Visual feedback for combat and damage  
- Environmental storytelling and basic lore  
- Expanded item pool and upgrades  

Artwork will be created using **Piskel**, ensuring a consistent retro pixel-art style.

---

## Inspiration

- *Enter the Gungeon*  
- *The Binding of Isaac*  
