# Project Solarvita - Solar Farm Management System

A production-ready, object-oriented C++17 console application for managing solar farms.

## Overview

Solarvita manages 12 devices across 3 farms:
- **Ambattur**: 2 Panels, 1 Inverter, 1 WeatherStation
- **Coimbatore**: 2 Panels, 1 Inverter, 1 WeatherStation, 1 GridTieMeter
- **Madurai**: 1 Panel, 1 Inverter, 1 GridTieMeter

## Architecture

### Class Hierarchy
```
SolarDevice (abstract base)
├── SolarPanel
├── Inverter
├── WeatherStation
└── GridTieMeter
```

### Key Classes
- **SolarDevice**: Abstract base with pure virtual functions for efficiency calculation, fault detection, display, and CSV serialization
- **SolarPanel**: Panel area, rated efficiency, degradation, current output
- **Inverter**: Capacity, temperature threshold, current temperature, current output
- **WeatherStation**: Irradiance, temperature, wind speed
- **GridTieMeter**: Capacity, grid voltage, rated voltage
- **SensorReading**: Device ID, parameter, value, timestamp (stored in std::deque)
- **SolarFarmManager**: Central manager with device map, reading log, maintenance ticket queue
- **FileManager**: CSV save/load with exact 20-column format
- **Utils**: Input validation helpers

## Features

1. **Manage Devices**: List, search, filter by farm/type, update status, add new devices
2. **Ingest Sensor Reading**: Record real-time sensor data for any device
3. **Analytics Dashboard**: Device summary, direct yield, under-performance detection, farm breakdown
4. **Predictive Maintenance**: Auto-detect faults, create prioritized tickets, mark devices faulty
5. **Reports**: Console reports and CSV export
6. **CSV Persistence**: Exact 20-column format compatible with Excel

## Building

```bash
g++ -std=c++17 -Wall -Wextra -O2 *.cpp -o solarvita
```

## Running

```bash
./solarvita
```

## CSV Format

The CSV uses exactly 20 columns in this order:
```
deviceId,deviceType,farm,location,installDate,status,
panelArea,efficiency,degradation,currentOutput,
capacityKW,tempThreshold,currentTemp,currentOutputKW,
irradiance,temperature,windSpeed,
gridVoltage,ratedVoltage,capacity
```

- Unused fields for a device type are written as `0`
- Status: 0=Active, 1=Faulty, 2=Maintenance
- Device types: Panel, Inverter, WeatherStation, GridTieMeter

## Input Validation

- Device type must be exactly one of the four allowed values (case-sensitive)
- Date format: YYYY-MM-DD (year < 2027, month 01-12, day 01-31)
- Numeric inputs reject non-numbers and negative values where inappropriate
- Device ID and Farm must be entered in CAPS

## Display Format

Each device type displays as a single continuous bordered table row with all fields visible:
- Units appear only in header row
- No truncation or overlapping text
- Clear `|` separators

## Requirements

- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 19.1+)
- Standard library only (no external dependencies)

## Status Codes

```cpp
#define STATUS_ACTIVE  0
#define STATUS_FAULTY  1
#define STATUS_MAINT   2
```