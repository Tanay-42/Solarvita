# Solarvita – Solar Farm Management System

---

## Overview

**Solarvita** is a **C++17** console application for managing solar farm devices, recording readings, and checking for faults.

### Key Features

- Sensor Readings – Enter readings manually through the console
- Data Management – Save and load device settings, status, and current readings in a 20-column CSV file
- Performance Metrics – Calculate panel live efficiency from current output versus rated maximum, inverter output as a fraction of capacity, and grid voltage deviation from rated voltage. Displayed efficiencies are capped at 100%.
- Device Management – Monitor solar panels, inverters, grid-tie meters, and weather stations
- Predictive Maintenance – Run fault rules on current values to create prioritized maintenance tickets
- Analytics Dashboard – Device summary, performance metrics, and under-performance detection
- Object-Oriented Design – One class per device type with a shared abstract base class

### Supported Farms

The included `devices.csv` lists devices across four farms.

| Farm (City) | Panels | Inverters | Weather Stations | Grid-Tie Meters | Total |
|-------------|--------|-----------|------------------|-----------------|-------|
| Ambattur | 2 | 1 | 1 | 0 | 4 |
| Coimbatore | 2 | 1 | 1 | 1 | 5 |
| Madurai | 1 | 1 | 0 | 1 | 3 |
| Mumbai | 0 | 1 | 0 | 0 | 1 |
| **Total** | **5** | **4** | **2** | **2** | **13** |

> **Note:** To add a farm, enter a new farm name when using "Add new device".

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
├── devices.csv              # Device settings, status, and current readings (20 columns)
├── tests/test_solarvita.cpp # Regression tests
├── .gitignore               # Git ignore rules
└── README.md                # Project documentation
```

---

## Getting Started

### Prerequisites

- Verified compilers and operating systems – MinGW g++ 6.3 on Windows and g++ 13 on Linux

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
| 2. Ingest Sensor Reading | Enter a reading for a device manually |
| 3. Generate Analytics | View dashboard with performance metrics |
| 4. Predictive Maintenance | Check current readings and create tickets for new faults |
| 5. Generate Reports | View the console report or export device data to CSV |
| 6. Save / Load CSV | Save or load device data |
| 0. Exit | Exit the application |

### Sample Output

Startup with the included `devices.csv`

```
Welcome to Solarvita : Solar Farm Management System
Loaded 13 devices from devices.csv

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
- Option 4 – Check devices that are not already marked faulty and create a ticket for each detected fault unless the device already has one
- Option 5 – View the dashboard, tickets, and last 10 readings in the console or export device data to CSV
- Option 6 – Save or load data from CSV files. At startup, Solarvita loads `devices.csv` or keeps the built-in defaults if the file is missing or fails to load. After adding a device, use **Save / Load CSV** to save it to `devices.csv` for the next session.
- Option 0 – Exit the application

---

## CSV Format

Device status is saved to CSV. Maintenance tickets and the reading log exist only while the program runs and are never saved to CSV.

CSV loading is all-or-nothing. If any line is invalid, nothing is loaded and the current data is kept.

Device files use a **20-column CSV format**. The header occupies one line, shown wrapped below.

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
| SolarPanel | Stores area, rated efficiency, degradation, and current output and calculates live efficiency |
| Inverter | Capacity, temperature threshold, current temperature, output power |
| WeatherStation | Irradiance, temperature, wind speed monitoring |
| GridTieMeter | Capacity, grid voltage, rated voltage monitoring |
| SensorReading | Device ID, parameter, value, timestamp (stored in std::deque) |
| SolarFarmManager | Central manager with device map, reading log, maintenance ticket queue |
| FileManager | CSV save/load with exact 20-column format |
| Utils | Input validation, date validation, status string conversion |

### Design Overview

| Component | How it works |
|-----------|------------------|
| Device interface | Each device class implements the virtual methods of `SolarDevice` |
| Farm manager | `SolarFarmManager` creates concrete devices, uses type-specific casts for readings, and manages reports and tickets |
| Helpers | `FileManager` handles CSV files and `Utils` provides input and date validation |

---

## Fault Detection Logic

| Device Type | Fault Condition |
|-------------|-----------------|
| SolarPanel | Efficiency < 60% OR negative output |
| Inverter | Current temperature > temperature threshold |
| WeatherStation | Irradiance < 0 OR temperature > 75°C OR wind speed > 25 m/s |
| GridTieMeter | Voltage deviation > 10% from rated voltage |

Values exactly on a boundary do not trigger that fault.

---

## Future Improvements

- [ ] Add GUI interface using Qt
- [ ] Implement database support (SQLite)
- [ ] Test on macOS

---

## Contact

**Tanay Verma**  
GitHub: [@Tanay-42](https://github.com/Tanay-42)  
Project Link: [https://github.com/Tanay-42/Solarvita](https://github.com/Tanay-42/Solarvita)

---

## Show Your Support

If you found this project helpful, please give it a star on GitHub.
