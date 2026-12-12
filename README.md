# RTOS Mobile Robot

CG2271 computer engineering team project at the National University of Singapore. The robot supports manual driving over Wi‑Fi and a scripted autonomous run using an ultrasonic sensor. A KL25Z microcontroller drives the motors, LEDs, and buzzer. An ESP32 bridges HTTP commands to the motion controller.

## My role

I (Kumaravel Vignesh) tuned motor PWM and buzzer timing, and integrated LED and audio feedback into autonomous mode. Joshua Lee and I developed the robot as a team.

## How it works

```mermaid
flowchart LR
    Client["Phone or laptop"] -->|HTTP over Wi-Fi| ESP["ESP32 bridge"]
    ESP -->|"UART commands · 9600 baud"| MCU["KL25Z · CMSIS-RTOS2 / RTX5"]
    Sensor["Ultrasonic sensor"] <-->|"Trigger / echo"| MCU
    MCU -->|"PWM"| Motors["Motor drivers"]
    MCU --> Indicators["LEDs and buzzer"]
```

The KL25Z uses six threads for command dispatch, motor drive, LEDs, audio, forward motion during autonomous mode, and obstacle response. UART receive and ultrasonic echo interrupts signal threads through RTOS event flags. Command dispatch uses thread flags to wake the motor thread. [KL25Z firmware](main.c)

In autonomous mode, a GPIO interrupt detects the falling edge of the ultrasonic echo. The firmware checks a software loop count against a detection window. On the first detection, the robot executes a timed avoidance maneuver and resumes forward motion. On the second, it stops and plays a completion tone. Reset the KL25Z before repeating the full sequence.

## MCU pin map

| Function | Signal pins |
| --- | --- |
| Right motor driver | `PTB0` forward, `PTB2` reverse |
| Left motor driver | `PTB1` forward, `PTB3` reverse |
| Ultrasonic sensor | `PTA2` trigger, `PTA1` echo |
| Green LEDs 1–8 | `PTC11`, `PTC10`, `PTC6`, `PTC5`, `PTC4`, `PTC3`, `PTC0`, `PTC7` |
| Red LED | `PTC2` |
| Buzzer | `PTD0` |
| UART command link | ESP32 `GPIO17` (TX2) → KL25Z `PTE23` (UART2 RX), with common ground |
| ESP32 command indicator output | `GPIO26` |

The UART link is one-way and uses 9600 baud, 8 data bits, no parity, and 1 stop bit.

## Build and demo

1. **KL25Z.** Open [mini_proj.uvprojx](mini_proj.uvprojx) in Keil µVision with Arm Compiler 5.06 update 6 (build 750), ARM CMSIS 5.6.0, and Keil Kinetis KLxx DFP 1.15.0. Build `Target 1` and download it to the board. Match the original compiler because ultrasonic detection depends on software-loop timing.
2. **ESP32.** Open the [bridge sketch](esp32_webserver_ai2/esp32_webserver_ai2.ino) in Arduino IDE with ESP32 board support. Copy the [configuration template](esp32_webserver_ai2/WiFiConfig.example.h) to `WiFiConfig.h` in the sketch directory. Set your Wi‑Fi credentials, static IP, gateway, subnet, and DNS values, then upload. Read the IP in Serial Monitor at 115200 baud. If you have the original controller, match its configured address.
3. **Manual control.** The original controller app is absent from this repository. From a computer on the same network, set `ROBOT_IP` to the ESP32 address and run the commands one at a time. Wait for the startup LED flashes to finish before sending `moveFwd`. Confirm forward motion and then send `stop`.

   ```sh
   ROBOT_IP=192.168.1.117  # Replace with the address printed by the ESP32
   curl "http://${ROBOT_IP}/startConnection"
   curl "http://${ROBOT_IP}/moveFwd"
   curl "http://${ROBOT_IP}/stop"
   ```

4. **Autonomous run.** After connecting, send `curl "http://${ROBOT_IP}/beginSelfDrive"` on a test course. Check that the robot maneuvers around the first detected obstacle, resumes forward motion, and stops with a completion tone at the second.
