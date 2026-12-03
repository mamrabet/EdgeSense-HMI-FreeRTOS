# EdgeSense HMI — Industrial Telemetry & RTOS Diagnostics Hub (STM32U5 + FreeRTOS)

A modular embedded Human-Machine Interface (HMI) built on the **Riverdi 5.0" STM32U5A9** (ARM Cortex-M33 @ 160 MHz) demonstrating production-oriented **FreeRTOS** architecture, deterministic ISR-to-task signaling, thread-safe synchronization, static allocation, and real-time hardware CPU profiling (**3–4% CPU load at 60 FPS**).

> **Note:** The GUI is intentionally minimal and is not the focus of this project; it serves as a lightweight live interface to exercise and visualize the underlying FreeRTOS architecture.

<!-- ![EdgeSense HMI Demo](docs/demo.gif) -->

---

## Hardware & Toolchain

* **Board:** Riverdi 5.0" STM32U5 (`STM32U5A9NJHXQ`, ARM Cortex-M33 @ 160 MHz, Hardware FPU, NemaGFX/DMA2D 2D GPU, 4 MB Internal Flash, `MX25LM51245G` 64 MB External OSPI Flash)
* **RTOS:** FreeRTOS V10.5.1 (`heap_4` dynamic memory management + `xTaskCreateStatic` static allocation, native FreeRTOS APIs alongside CMSIS-RTOS v2)
* **GUI Framework:** TouchGFX 4.27.0 (Model–View–Presenter pattern, C++ frontend bridged to C RTOS backend via `extern "C"`)
* **Tools:** STM32CubeIDE, TouchGFX Designer, STM32CubeProgrammer

---

## RTOS Architecture

```mermaid
flowchart LR
    ISR["10 Hz SysTick ISR (vApplicationTickHook)"] -->|vTaskNotifyGiveFromISR| ST["SensorTask (Prio +2, 10 Hz)"]
    ST -->|xQueueSend| SQ(["xSensorQueue (len 10)"])
    ST -->|xStreamBufferSend| SB(["xLogStreamBuffer (256 B)"])
    ST -->|Set / Clear Bit| EG(["xSystemEvents (Event Group)"])
    ST <-->|Take / Give| MX(["xConfigMutex (Priority Inheritance)"])

    SB -->|xStreamBufferReceive| LT["LoggerTask (Prio +1)"]
    LT <-->|Take / Give| UM(["xUartMutex"])
    UM -->|HAL_UART_Transmit| UART["USART1 (115200 baud)"]
    EG -->|xEventGroupWaitBits| AT["AlarmTask (Prio +3, Event-Driven)"]

    HT["1 Hz Software Timer (Tmr Svc + DWT->CYCCNT)"] -->|xQueueOverwrite| HQ(["xHealthQueue (1-Slot Mailbox)"])

    SQ -->|Non-blocking Receive| UI["TouchGFX_Task (MVP Model::tick, 60 FPS)"]
    EG -->|Non-blocking GetBits| UI
    HQ -->|Non-blocking Receive| UI
    UI <-->|Take / Give| MX

    HB["HeartbeatTask (Static Alloc .bss, Prio +1, 2 Hz)"]
```

---

## FreeRTOS Concepts Implemented

| Concept | Implementation | Engineering Rationale |
| :--- | :--- | :--- |
| **Tasks & Priority Preemption** | `AlarmTask` (+3), `SensorTask` (+2), `HeartbeatTask` (+1), `LoggerTask` (+1), `TouchGFX_Task` | Safety-critical alarm handling preempts sensor sampling and logging; all tasks yield via blocking RTOS calls rather than busy-waiting. |
| **Static Task Allocation** | `HeartbeatTask` via `xTaskCreateStatic()` (`xHeartbeatStack[256]` + `xHeartbeatTCB`) | Places task stack and TCB directly in `.bss` (0 bytes from `heap_4`) for compile-time RAM determinism, matching safety-critical embedded standards. |
| **Direct-to-Task Notifications (`FromISR`)** | `vApplicationTickHook()` → `vTaskNotifyGiveFromISR()` + `portYIELD_FROM_ISR()` → `ulTaskNotifyTake()` | Triggers `SensorTask` at deterministic, zero-drift 10 Hz from ISR context with zero extra heap RAM and ~45% lower latency than a Binary Semaphore. |
| **Queues (Producer–Consumer)** | `xSensorQueue` (`SensorData_t`, depth 10) | Decouples 10 Hz sensor acquisition from the 60 FPS UI task without shared global state. UI polls with `0`-tick timeout so rendering never stalls. |
| **Stream Buffers** | `xLogStreamBuffer` (256 B, trigger level 16) → `LoggerTask` | Efficiently streams variable-length CSV telemetry bytes from `SensorTask` to `LoggerTask` without blocking real-time sampling. |
| **Event Groups** | `xSystemEvents` (`EVT_TEMP_HIGH`) | Thread-safe bitmask for system state. `AlarmTask` blocks at 0% CPU via `xEventGroupWaitBits(..., xClearOnExit = pdFALSE)` so the UI can observe the active state concurrently. |
| **Mutexes (Priority Inheritance)** | `xConfigMutex` (`g_system_config`) & `xUartMutex` (`USART1`) | Protects shared alarm threshold config between UI and `SensorTask`, and serializes `HAL_UART_Transmit()` so concurrent tasks cannot interleave serial logs. |
| **Critical Sections** | `taskENTER_CRITICAL()` / `taskEXIT_CRITICAL()` | Protects the sub-microsecond 32-byte `g_last_log` snapshot copy inside `HealthTimerCallback()` without blocking the Timer Service Daemon. |
| **Software Timers** | 1 Hz auto-reload `xTimerCreate()` (`configTIMER_TASK_STACK_DEPTH = 256`) | Samples system health and CPU load once per second inside `Tmr Svc` without allocating a dedicated task stack. |
| **Mailbox Pattern** | `xHealthQueue` (depth 1) + `xQueueOverwrite()` | Retains the latest `RtosHealth_t` snapshot and never overflows even when the Diagnostics screen is not active. |
| **Live CPU Profiling (`DWT->CYCCNT`)** | `configGENERATE_RUN_TIME_STATS` + Cortex-M33 `DWT->CYCCNT` (160 MHz) + `uxTaskGetSystemState()` | Measures real-time CPU load (**3–4% at 60 FPS**) using unsigned 32-bit wrap-around-safe deltas and `uint64_t` math with zero extra timer peripherals. |
| **Runtime Diagnostics & Safety Hooks** | `xPortGetFreeHeapSize()`, `xPortGetMinimumEverFreeHeapSize()`, `uxTaskGetStackHighWaterMark()`, `StackOverflow` (Level 2) & `MallocFailed` hooks | Monitors live `heap_4` usage, leak detection (min-ever heap), per-task stack headroom, and traps any stack overflow or allocation failure immediately. |

---

## Application Screens

1. **Telemetry & Alarm Dashboard (`Screen1`):**
   * Live simulated Temperature, RPM, and scrolling `DynamicGraph` waveform (`GraphScroll`, 100 samples = 10 s history) fed via `xSensorQueue`.
   * Real-time High-Temperature Alarm banner driven by `xSystemEvents`.
   * Interactive `+` / `-` threshold controls (`35.0°C` – `60.0°C`) written through reverse-MVP (`View → Presenter → Model`) protected by `xConfigMutex`.
2. **RTOS Health Diagnostics (`HealthScreen`):**
   * Live **CPU Load %** (measured via Cortex-M33 `DWT->CYCCNT`), **Free Heap (KB)**, **Minimum Ever Free Heap (KB)**, **`SensorTask` & `AlarmTask` Stack High-Water Marks (Bytes)**, **`HH:MM:SS` Uptime**, and the latest **Stream Buffer CSV telemetry log line** (converted via `Unicode::fromUTF8()`), updated every second by the FreeRTOS Software Timer.

---

## Build & Flash

Because TouchGFX stores font/graphic assets in the board's external OSPI NOR Flash (`MX25LM51245G`):

1. **Full Flash (Internal + External Flash):** Open the `.touchgfx` project in **TouchGFX Designer** and click **Run Target** (requires **STM32CubeProgrammer** installed; uses `gcc/MX25LM51245G_STM32U599J-DK.stldr`).
2. **Firmware Debug (Internal Flash):** Open the project in **STM32CubeIDE** to build, set breakpoints, and inspect RTOS variables via **Live Expressions**.

---

## Key Engineering Takeaways

* **C / C++ Linkage Boundary:** Shared RTOS handles and data contracts live in `Core/Inc/app_telemetry.h` wrapped in `#ifdef __cplusplus extern "C"` guards to bridge C tasks (`Core/Src/app_freertos.c`) with TouchGFX's C++ MVP layer.
* **Event Group Ownership:** Setting `xClearOnExit = pdFALSE` in `AlarmTask` prevented a race where the higher-priority alarm task cleared `EVT_TEMP_HIGH` before `TouchGFX_Task` could read it, while `vTaskDelay(500)` prevented priority starvation.
* **Non-Blocking UI Contract:** All FreeRTOS reads inside `Model::tick()` use a `0`-tick (or bounded 5 ms) timeout so the 60 FPS display loop never deadlocks or drops frames.
* **Embedded Memory & Stack Discipline:** Avoiding `%f` in `snprintf()` (using integer tenths under `nano.specs`), moving `TaskStatus_t tasks[12]` to `static` `.bss`, and sizing `configTIMER_TASK_STACK_DEPTH = 256` prevented Flash bloat and `Tmr Svc` stack overflows.