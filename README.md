# embedded-cron-scheduler
Lightweight cron-based task scheduling library designed for low-memory microcontrollers
This project provides a flexible cron expression scheduler for embedded systems and can be used as an alternative to traditional timer-based scheduling approaches.

The scheduler supports Quartz-style cron expressions and is designed to run efficiently on MCU platforms such as **STM32, ESP32 and other RTOS-based systems**.

---

## Design Goals

- Low RAM footprint
- Deterministic execution
- O(1) runtime matching using bitmask structures
- RTOS-friendly architecture
- Portable across MCU platforms
- Flexible cron-based scheduling

---

## Features

- 5-field cron expression support


minute hour day-of-month month day-of-week


- Range / List / Step expressions
- Named months and weekdays


JAN-DEC
MON-SUN


- Advanced Quartz-like extensions


L → last day of month
LW → last weekday of month
nW → nearest weekday to day n
x#n → nth weekday of month
? → ignore DOM or DOW field


---

## Example Cron Expressions

| Expression | Description |
|------------|-------------|
| `30 9 ? * MON-FRI` | Every weekday at 09:30 |
| `0 23 L * ?` | Last day of month at 23:00 |
| `0 18 LW * ?` | Last weekday of month at 18:00 |
| `15 21 ? * FRI#3` | Third Friday of month at 21:15 |

---

## Architecture Overview

The scheduler is composed of the following components:


Cron Expression
│
▼
Cron Parser
│
▼
Bitmask Representation
│
▼
cron_match() Engine
│
▼
Cron Job Scheduler
│
▼
Callback Execution
