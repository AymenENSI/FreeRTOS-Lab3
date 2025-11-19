# Description du travail — Lab 3 : FreeRTOS (Sémaphores et Interruptions)

Ce dépôt contient l'implémentation du Lab 3 portant sur l'utilisation des sémaphores et la gestion des interruptions avec FreeRTOS sur une carte ESP32.

**Objectif du travail** : démontrer et expérimenter les mécanismes de synchronisation (sémaphores binaires) et la communication pilotée par interruption entre tâches temps réel, en observant le comportement à l'aide de LEDs physiques et de la console série.

**Travail effectué (résumé)**
- Implémentation de tâches périodiques (ex : `taskA`, `taskB`) avec simulation de charge (`busyWork()`).
- Ajout d'une tâche de contrôle (`taskACtrl`) qui libère `taskA` via un *binary semaphore* pour observer les instants de démarrage.
- Configuration d'une interruption externe (bouton utilisateur) qui bascule le système entre deux modes d'exécution en toute sécurité.
- Visualisation via LEDs : chaque tâche allume une LED pendant son exécution pour faciliter l'observation temporelle.
- Rédaction de `lab3_answers.md` pour répondre aux questions théoriques du laboratoire.

**Comportement attendu**
- Mode 1 (par défaut) : `taskACtrl` libère `taskA`; `taskA` et `taskB` s'exécutent périodiquement. LEDs indiquent l'exécution pendant `busyWork()`.
- Mode 2 : un seul tâche périodique `taskC` tourne (période et exécution différentes). Le passage de mode attend la fin des sections critiques pour éviter d'interrompre des opérations en cours.

Structure du dépôt
- `main/` : code source principal (`main.c`, `main.h`).
- `CMakeLists.txt` : configuration de build CMake/ESP-IDF.
- `lab3_answers.md` : réponses aux questions de conception (livrable théorique).
- `img/` : images et schémas (ex : `lab3_schematic.png`).

Matériel requis
- Carte ESP32 DevKit (ou équivalent) avec LED embarquée.
- 2–3 LEDs externes + résistances (≈330 Ω), breadboard, câbles.

Comment compiler et flasher (exemples, PowerShell sous Windows)
1) Ouvrir un terminal PowerShell configuré pour ESP-IDF (ou utiliser l'ESP-IDF Command Prompt).
2) Positionnez-vous à la racine du dépôt et exécutez :

```powershell
idf.py set-target esp32
idf.py build
idf.py -p COM3 flash monitor
```

Remplacez `COM3` par le port série approprié sur votre machine.

Tests & vérifications rapides
- Sur la console série : vérifier l'initialisation des tâches et les messages d'état.
- Vérifier physiquement que les LEDs s'allument pendant les périodes d'exécution attendues.
- Appuyer sur le bouton utilisateur pour basculer entre les modes et observer le comportement sécurisé de transition.

Fichiers importants
- `main/main.c` — logique des tâches, sémaphores, ISR et gestion des modes.
- `main/main.h` — prototypes et définitions partagées.
- `lab3_answers.md` — réponses aux questions et explications de conception.

Contact / Auteurs
- Groupe : `sle_group03` (ou adaptez selon votre équipe).

Si vous voulez, je peux :
- exécuter un contrôle orthographique / reformulation supplémentaire du `README.md`,
- créer un petit guide pas-à-pas pour le montage matériel avec repères GPIO, ou
- vérifier que les instructions de build correspondent précisément à l'environnement Windows/ESP-IDF que vous utilisez.
[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/bFbHPbTe)
# Lab 3: FreeRTOS (Semaphores and Interrupts) on ESP32

## Objectives

1. Use semaphores in FreeRTOS to synchronize task execution periods.
2. Use semaphores in FreeRTOS for interrupt handling and signaling.

## Expected Learning Outcome

By the end of this lab, you should be able to:
- Understand how semaphores are used for job release and period management.
- Implement interrupt-driven synchronization between tasks in FreeRTOS.

## References

- [ESP-IDF FreeRTOS API Reference](https://docs.espressif.com/projects/esp-idf/en/v4.2/esp32/api-reference/system/freertos.html#)
- [ESP-IDF GPIO API Reference](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html#)
- [ESP-IDF Setup Documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/linux-macos-setup.html#) – host apps and QEMU simulation.
- [FreeRTOS Official Documentation](https://freertos.org/Documentation/00-Overview) – task API, scheduling, and synchronization primitives.

## Working Environment and Hardware Setup

In this lab, we will use the [ESP32 Devkit V1](https://www.espboards.dev/esp32/esp32doit-devkit-v1/), which includes a built-in LED. You will add **three additional user LEDs** connected to available GPIO pins. 

Each task in this lab will control an LED to visualize its execution. During the simulated workload (`busyWork()`), the corresponding LED will be **turned ON**.

You will need the following components:
- ESP32 Devkit V1 (or equivalent)
- 2 external LEDs (in addition to the onboard one)
- 330 Ω resistors (approximately)
- Breadboard and jumper wires

Suggested schematic (you may adjust the GPIO pins as needed):

<img src="img/lab3_schematic.png" alt="Schematic"/>

Image credit: [Source](https://gndtovcc.home.blog/2020/04/14/esp32-pwm-with-arduino-ide-analog-output/)


## Working with `idf.py` on ESP32

The ESP32 Devkit V1 includes both a built-in LED and a user button, which we will use in this lab.

To run your FreeRTOS app on the board (assuming your code is in `main/main.c` and `main/main.h`):

1. **Set the target to ESP32:**
   ```bash
   idf.py set-target esp32
   ```

2. **Build your app:**
   ```bash
   idf.py build
   ```

3. **Flash and monitor the board:**
   Before flashing, put the ESP32 into **bootloader mode**:
   - Press and hold the **BOOT** button.
   - While holding it, press the **EN** (ENABLE) button once.
   - Release the **BOOT** button.

   Then run:
   ```bash
   idf.py -p <port> flash monitor
   ```
   Replace `<port>` with your device path (commonly `/dev/ttyUSB0` or `/dev/ttyACM0`). You can check available ports with:
   ```bash
   ls /dev/ttyUSB*
   ```

> **Troubleshooting:**  
> If you encounter errors such as “the port doesn't exist,” refer to this [Stack Overflow solution](https://stackoverflow.com/questions/73923341/unable-to-flash-esp32-the-port-doesnt-exist) for guidance.

## Groups setup

You will work in groups of 2 to 5 students.

# PART I: Using Semaphores

In this part, we will use **binary semaphores** to control task release times. In Lab 2, it was difficult to observe when a lower-priority task started executing, since a higher-priority task could preempt it immediately. We will now add a **high-priority control task** to explicitly release lower-priority tasks, making timing behavior more observable.

## Exercise 1: Semaphore-Based Synchronization

We will reuse `taskA` and `taskB`, and add a third, higher-priority task `taskACtrl`.  
This control task will **release `taskA`** by giving a semaphore, ensuring predictable synchronization.

Updated task parameters:
- **taskA**: Period = 3000 ms, Execution = 300 ms → External Red LED
- **taskB**: Period = 2000 ms, Execution = 400 ms → External Green LED
- **taskACtrl**: Period = 3000 ms, Execution = brief (releases taskA) → Built-in Blue LED

### Key Idea

`taskACtrl` signals `taskA` via a semaphore to start execution. This allows you to clearly visualize the start of each `taskA` period while maintaining Rate Monotonic (RM) scheduling properties.

This pattern reflects how operating systems handle interrupts: a high-priority control event (e.g., ISR) releases lower-priority tasks in response to events.

### Helpful FreeRTOS Functions

| Function | Description |
|-----------|--------------|
| `vSemaphoreCreateBinary(xSemaphoreHandle xS)` | Creates a binary semaphore. Returns non-NULL if successful. |
| `xSemaphoreTake(xSemaphoreHandle xS, portTickType xBlockTime)` | Attempts to take the semaphore. Blocks up to `xBlockTime` ticks if unavailable. Returns `pdPASS` if successful. |
| `xSemaphoreGive(xSemaphoreHandle xS)` | Releases (gives) the semaphore, signaling availability. |


# PART II: Interrupt Handling

Interrupts can complicate real-time scheduling since they execute independently of task priorities (unless masked). A poorly managed interrupt may block periodic tasks and cause missed deadlines.

### Question

Suppose a system has periodic tasks, and an ISR that requires long execution time. The ISR must run whenever triggered, but is **not time-critical**.  
However, while it runs, all other tasks are blocked, risking deadline misses.

>**Question:** How can we redesign this system to prevent long ISRs from disrupting task scheduling?  
Write your answer in a separate file: `lab3_answers.md`.

### Exercise 2: Interrupt-Driven Mode Switching

Use the **User Button** as an interrupt input to switch between two operating modes:

- **Mode 1 (default):** Behavior from Part I (tasks A, B, and A_ctrl active).  
- **Mode 2:** Only one periodic task, `taskC`, runs with:
  - Period = 1500 ms  
  - Execution time = 700 ms  
  - Associated with a third LED

Ensure that the transition between modes happens **safely**, allowing tasks A and B to complete before switching.


## Next Lab

In the next session, we will build upon this lab to design a **Multi-Rate Environmental Node with Deadlines** — a small project that integrates sensing, real-time scheduling, and communication.

Stay tuned!