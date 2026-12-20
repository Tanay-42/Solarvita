# Solarvita – Solar Farm Management System

---

## Overview

**Solarvita** is a complete console-based **C++17** Solar Farm Management System designed to monitor, manage, and optimize solar power generation. This project simulates real-world solar farm operations using object-oriented programming principles.

### Key Features

- Real-time Monitoring – Track solar panel performance, inverter efficiency, and weather conditions
- Data Management – Read/Write operational data using CSV files with 20-column format
- Power Calculation – Calculate energy output based on irradiance, temperature, and device specifications
- Device Management – Monitor solar panels, inverters, grid-tie meters, and weather stations
- Predictive Maintenance – Auto-detect faults and generate prioritized maintenance tickets
- Analytics Dashboard – Device summary, performance metrics, and under-performance detection
- Object-Oriented Design – Clean, modular, and extensible architecture

### Supported Farms

The system supports multiple farms across different cities. Users can add new farms and devices dynamically through the application.

| Farm (City) | Panels | Inverters | Weather Stations | Grid-Tie Meters | Total |
|-------------|--------|-----------|------------------|-----------------|-------|
| Ambattur | 2 | 1 | 1 | 0 | 4 |
| Coimbatore | 2 | 1 | 1 | 1 | 5 |
| Madurai | 1 | 1 | 0 | 1 | 3 |
| Mumbai | 0 | 1 | 0 | 0 | 1 |
| **Total** | **5** | **4** | **2** | **2** | **13** |

> **Note:** Users can add new farms and devices using the "Add new device" option in the application.

---

## Project Structure

```
Solarvita/
├── main.cpp                 # Entry point of the application
├── SolarFarmManager.cpp/h   # Central management logic
├── SolarDevice.cpp/h        # Abstract base class for all devices
├── SolarPanel.cpp/h         # Solar panel monitoring & calculations
├── Inverter.cpp/h           # Inverter management
├── WeatherStation.cpp/h     # Weather data collection
├── GridTieMeter.cpp/h       # Grid-tie meter monitoring
├── SensorReading.cpp/h      # Sensor data handling
├── FileManager.cpp/h        # CSV file I/O operations
├── Utils.cpp/h              # Utility functions & input validation
├── devices.csv              # Device configuration data (20 columns)
└── README.md                # Project documentation
```

---

## Getting Started

### Prerequisites

- Compiler: C++17 compatible (g++ 7+, MSVC 2019+, or MinGW)
- OS: Windows (can be adapted for Linux/macOS)

### Installation & Setup

1. Clone the repository
   ```bash
   git clone https://github.com/Tanay-42/Solarvita.git
   cd Solarvita
   ```

2. Compile the project
   ```bash
   g++ -std=c++17 -Wall -Wextra -O2 *.cpp -o solarvita
   ```
   For Windows (MinGW):
   ```bash
   g++ -std=c++17 -Wall -Wextra -O2 *.cpp -o solarvita.exe
   ```

3. Run the application
   ```bash
   ./solarvita
   ```

### Quick Start

```bash
# Navigate to project folder
cd Solarvita

# Compile
g++ -std=c++17 *.cpp -o solarvita

# Run
./solarvita
```

---

## Running Tests

From the repository root, build and run the tests with C++17.

```sh
g++ -std=c++17 -Wall -Wextra -O2 -I. tests/test_solarvita.cpp SolarDevice.cpp SolarPanel.cpp Inverter.cpp WeatherStation.cpp GridTieMeter.cpp SensorReading.cpp FileManager.cpp Utils.cpp SolarFarmManager.cpp -o tests/test_solarvita
./tests/test_solarvita
```

On Windows, run `.\tests\test_solarvita.exe` instead.

---

## Usage Guide

### Main Menu Options

| Option | Description |
|--------|-------------|
| 1. Manage Devices | List, search, filter, update status, add new devices |
| 2. Ingest Sensor Reading | Record real-time sensor data for any device |
| 3. Generate Analytics | View dashboard with performance metrics |
| 4. Predictive Maintenance | Auto-detect faults and create maintenance tickets |
| 5. Generate Reports | Console reports or CSV export |
| 6. Save / Load CSV | Persist data to/from CSV files |
| 0. Exit | Exit the application |

### Sample Output

When you run the program, this is what you'll see:

```
Welcome to Solarvita : Solar Farm Management System

========== Solarvita : Solar Farm Management System ==========
1. Manage Devices
2. Ingest Sensor Reading
3. Generate Analytics / Dashboard
4. Predictive Maintenance
5. Generate Reports
6. Save / Load CSV
0. Exit
==============================================================
Enter choice:
```

From here, you can:

- Option 1 – List all devices with formatted tables displaying device details
- Option 2 – Ingest sensor readings for any device
- Option 3 – View analytics dashboard with device summary, performance metrics, and farm breakdown
- Option 4 – Run predictive maintenance to auto-detect faults and create tickets
- Option 5 – Generate reports (console or CSV export)
- Option 6 – Save or load data from CSV files. At startup, Solarvita loads `devices.csv` or keeps the built-in defaults if the file is missing or fails to load. After adding a device, use **Save / Load CSV** to save it to `devices.csv` for the next session.
- Option 0 – Exit the application

---

## CSV Format

The system uses a **20-column CSV format** compatible with Excel:

```
deviceId,deviceType,farm,location,installDate,status,
panelArea,efficiency,degradation,currentOutput,
capacityKW,tempThreshold,currentTemp,currentOutputKW,
irradiance,temperature,windSpeed,
gridVoltage,ratedVoltage,capacity
```

### Column Mapping by Device Type

| Columns | Device Type | Fields |
|---------|-------------|--------|
| 0-5 | All | deviceId, deviceType, farm, location, installDate, status |
| 6-9 | Panel | panelArea, efficiency, degradation, currentOutput |
| 10-13 | Inverter | capacityKW, tempThreshold, currentTemp, currentOutputKW |
| 14-16 | WeatherStation | irradiance, temperature, windSpeed |
| 17-19 | GridTieMeter | gridVoltage, ratedVoltage, capacity |

> Note: Unused fields for a device type are written as `0`.

### Status Codes

| Code | Status |
|------|--------|
| 0 | Active |
| 1 | Faulty |
| 2 | Maintenance |

---

## Technical Architecture

### Class Hierarchy

```
SolarDevice (Abstract Base)
├── SolarPanel
├── Inverter
├── WeatherStation
└── GridTieMeter
```

### Key Classes & Responsibilities

| Class | Responsibility |
|-------|---------------|
| SolarDevice | Abstract base with pure virtual functions for efficiency, fault detection, display, and CSV serialization |
| SolarPanel | Panel area, rated efficiency, degradation, current output calculations |
| Inverter | Capacity, temperature threshold, current temperature, output power |
| WeatherStation | Irradiance, temperature, wind speed monitoring |
| GridTieMeter | Capacity, grid voltage, rated voltage monitoring |
| SensorReading | Device ID, parameter, value, timestamp (stored in std::deque) |
| SolarFarmManager | Central manager with device map, reading log, maintenance ticket queue |
| FileManager | CSV save/load with exact 20-column format |
| Utils | Input validation, date validation, status string conversion |

### SOLID Principles Implemented

| Principle | How it's Applied |
|-----------|------------------|
| Single Responsibility | Each class has one clear purpose (FileManager handles files, Utils handles validation, each device type handles its own logic) |
| Open/Closed | Base class SolarDevice is open for extension (adding new device types) but closed for modification |
| Liskov Substitution | All derived classes (SolarPanel, Inverter, etc.) can be used interchangeably wherever SolarDevice is expected |
| Interface Segregation | Pure virtual functions in SolarDevice are specific and focused (no bloated interfaces) |
| Dependency Inversion | High-level SolarFarmManager depends on abstractions (SolarDevice), not concrete implementations |

---

## Fault Detection Logic

| Device Type | Fault Condition |
|-------------|-----------------|
| SolarPanel | Efficiency < 60% OR negative output |
| Inverter | Current temperature > temperature threshold |
| WeatherStation | Irradiance < 0 OR temperature > 75°C OR wind speed > 25 m/s |
| GridTieMeter | Voltage deviation > 10% from rated voltage |

---

## Future Improvements

- [ ] Add GUI interface using Qt
- [ ] Implement database support (SQLite)
- [ ] Support for Linux and macOS

---

## Contact

**Tanay Verma**  
GitHub: [@Tanay-42](https://github.com/Tanay-42)  
Project Link: [https://github.com/Tanay-42/Solarvita](https://github.com/Tanay-42/Solarvita)

---

## Show Your Support

If you found this project helpful, please give it a star on GitHub.
