#include "SolarFarmManager.h"
#include "SolarPanel.h"
#include "Inverter.h"
#include "WeatherStation.h"
#include "GridTieMeter.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <string>
#include <chrono>
#include <type_traits>

static_assert(!std::is_copy_constructible<SolarFarmManager>::value, "Manager must not be copied");
static_assert(!std::is_copy_assignable<SolarFarmManager>::value, "Manager must not be copy assigned");

namespace {
int passed = 0;
int failed = 0;

void check(bool ok, const char* file, int line, const char* condition) {
    if (ok) {
        ++passed;
    } else {
        ++failed;
        std::cerr << file << ':' << line << ": failed: " << condition << '\n';
    }
}

#define CHECK(condition) check((condition), __FILE__, __LINE__, #condition)

bool closeTo(double actual, double expected) {
    return std::abs(actual - expected) < 1e-8;
}

struct Devices {
    SolarPanel panel{"P", "West", "Roof", "2024-02-29", STATUS_ACTIVE, 2, 0.2, 0.5, 350};
    Inverter inverter{"I", "West", "Shed", "2024-03-01", STATUS_ACTIVE, 25, 65, 42, 18.5};
    WeatherStation weather{"W", "West", "Tower", "2024-03-02", STATUS_ACTIVE, 850, 32, 4.5};
    GridTieMeter meter{"G", "West", "Gate", "2024-03-03", STATUS_ACTIVE, 100, 228, 230};
};

void testFaults() {
    Devices d;
    CHECK(!d.panel.detectFault());
    CHECK(!d.inverter.detectFault());
    CHECK(!d.weather.detectFault());
    CHECK(!d.meter.detectFault());

    // A 25% rating gives a 500 W maximum and a 300 W fault boundary.
    d.panel.setEfficiency(0.25);
    auto panelFault = [&](double output) {
        d.panel.setCurrentOutput(output);
        return d.panel.detectFault();
    };
    CHECK(panelFault(299.99));
    CHECK(!panelFault(300));
    CHECK(!panelFault(300.01));
    CHECK(panelFault(-0.01) && panelFault(0) && panelFault(0.01));

    d.inverter.setCurrentTemp(64.99);
    CHECK(!d.inverter.detectFault());
    d.inverter.setCurrentTemp(65);
    CHECK(!d.inverter.detectFault());
    d.inverter.setCurrentTemp(65.01);
    CHECK(d.inverter.detectFault());

    auto weatherFault = [&](double light, double temp, double wind) {
        d.weather.setIrradiance(light);
        d.weather.setTemperature(temp);
        d.weather.setWindSpeed(wind);
        return d.weather.detectFault();
    };
    CHECK(weatherFault(-0.01, 32, 4));
    CHECK(!weatherFault(0, 32, 4) && !weatherFault(0.01, 32, 4));
    CHECK(!weatherFault(850, 74.99, 4) && !weatherFault(850, 75, 4));
    CHECK(weatherFault(850, 75.01, 4));
    CHECK(!weatherFault(850, 32, 24.99) && !weatherFault(850, 32, 25));
    CHECK(weatherFault(850, 32, 25.01));

    auto meterFault = [&](double voltage) {
        d.meter.setGridVoltage(voltage);
        return d.meter.detectFault();
    };
    CHECK(meterFault(206.99));
    CHECK(!meterFault(207) && !meterFault(207.01));
    CHECK(!meterFault(252.99) && !meterFault(253));
    CHECK(meterFault(253.01));
}

void testCsv() {
    const std::string path = "tests/tmp_devices.csv";
    const bool available = !std::ifstream(path);
    CHECK(available);
    if (!available) return;
    Devices d;
    std::map<std::string, SolarDevice*> original{
        {"P", &d.panel}, {"I", &d.inverter}, {"W", &d.weather}, {"G", &d.meter}
    };
    FileManager::saveToCSV(original, path);
    std::ifstream input(path);
    std::string row;
    int rows = 0;
    bool allRowsHave20Columns = true;
    while (std::getline(input, row)) {
        ++rows;
        if (std::count(row.begin(), row.end(), ',') != 19) {
            std::cerr << "Unexpected column count on CSV row " << rows << '\n';
            allRowsHave20Columns = false;
        }
    }
    CHECK(allRowsHave20Columns);
    CHECK(rows == 5);
    input.close();

    std::map<std::string, SolarDevice*> loaded;
    FileManager::loadFromCSV(loaded, path);
    CHECK(std::remove(path.c_str()) == 0);
    CHECK(loaded.size() == original.size());
    auto panel = dynamic_cast<SolarPanel*>(loaded["P"]);
    auto inverter = dynamic_cast<Inverter*>(loaded["I"]);
    auto weather = dynamic_cast<WeatherStation*>(loaded["W"]);
    auto meter = dynamic_cast<GridTieMeter*>(loaded["G"]);
    CHECK(panel && panel->getDeviceId() == "P" && closeTo(panel->getPanelArea(), 2)
          && closeTo(panel->getEfficiency(), 0.2) && closeTo(panel->getDegradation(), 0.5)
          && closeTo(panel->getCurrentOutput(), 350));
    CHECK(inverter && inverter->getDeviceId() == "I" && closeTo(inverter->getCapacityKW(), 25)
          && closeTo(inverter->getTempThreshold(), 65) && closeTo(inverter->getCurrentTemp(), 42)
          && closeTo(inverter->getCurrentOutputKW(), 18.5));
    CHECK(weather && weather->getDeviceId() == "W" && closeTo(weather->getIrradiance(), 850)
          && closeTo(weather->getTemperature(), 32) && closeTo(weather->getWindSpeed(), 4.5));
    CHECK(meter && meter->getDeviceId() == "G" && closeTo(meter->getCapacity(), 100)
          && closeTo(meter->getGridVoltage(), 228) && closeTo(meter->getRatedVoltage(), 230));
    for (const auto& entry : loaded) delete entry.second;
}

std::string uniquePath() {
    return "tests/tmp_" + std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count());
}

void testManagerCsv() {
    const std::string base = uniquePath();
    const std::string path = base + ".csv";
    Devices d;
    CHECK(FileManager::saveToCSV({{"P", &d.panel}}, path));
    SolarFarmManager manager;
    CHECK(manager.loadData(path));
    CHECK(manager.getDeviceCount() == 1);
    CHECK(!manager.loadData(base + "_missing.csv"));
    CHECK(manager.getDeviceCount() == 1);

    std::ifstream input(path);
    std::string header, row;
    std::getline(input, header);
    std::getline(input, row);
    input.close();
    std::ofstream(path).close();
    CHECK(!manager.loadData(path));
    CHECK(manager.getDeviceCount() == 1);
    std::ofstream(path) << row << '\n';
    CHECK(!manager.loadData(path));
    CHECK(manager.getDeviceCount() == 1);
    std::ofstream(path, std::ios::binary) << header << "\r\n";
    CHECK(manager.loadData(path));
    CHECK(manager.getDeviceCount() == 0);
    CHECK(std::remove(path.c_str()) == 0);
}

void testDuplicateCsv() {
    const std::string path = uniquePath() + ".csv";
    Devices d;
    CHECK(FileManager::saveToCSV({{"P", &d.panel}, {"I", &d.inverter}}, path));
    SolarPanel duplicate("P", "West", "Roof", "2024-02-29", STATUS_ACTIVE, 9, 0.2, 0.5, 350);
    std::ofstream append(path, std::ios::app);
    duplicate.saveToCSV(append);
    append.close();
    std::map<std::string, SolarDevice*> loaded;
    CHECK(FileManager::loadFromCSV(loaded, path));
    CHECK(loaded.size() == 2);
    auto panel = dynamic_cast<SolarPanel*>(loaded["P"]);
    CHECK(panel && closeTo(panel->getPanelArea(), 2));
    for (const auto& entry : loaded) delete entry.second;
    CHECK(std::remove(path.c_str()) == 0);
}

void testManagerSave() {
    const std::string base = uniquePath();
    const std::string missing = base + "/devices.csv";
    CHECK(!FileManager::saveToCSV({}, missing));
    CHECK(!std::ifstream(missing + ".tmp"));

    const std::string path = base + ".csv";
    SolarFarmManager manager;
    const auto count = manager.getDeviceCount();
    CHECK(FileManager::saveToCSV({}, path));
    SolarFarmManager restored;
    CHECK(restored.loadData(path) && restored.getDeviceCount() == 0);
    CHECK(manager.saveData(path));
    CHECK(!std::ifstream(path + ".tmp"));
    CHECK(restored.loadData(path));
    CHECK(restored.getDeviceCount() == count);
    CHECK(std::remove(path.c_str()) == 0);
}

void testTickets() {
    std::priority_queue<MaintenanceTicket> tickets;
    tickets.emplace("P", "Low output", "10:00", 1);
    tickets.emplace("I", "Overheating", "10:01", 3);
    tickets.emplace("G", "Voltage deviation", "10:02", 2);
    CHECK(tickets.top().deviceId == "I");
    tickets.pop();
    CHECK(tickets.top().deviceId == "G");
}

void testInstallDates() {
    CHECK(Utils::isValidDate("2025-04-30"));
    CHECK(!Utils::isValidDate("2025-04-31"));
    CHECK(Utils::isValidDate("2025-01-31"));
    CHECK(!Utils::isValidDate("2025-02-31"));

    CHECK(Utils::isValidDate("2024-02-29"));
    CHECK(!Utils::isValidDate("2023-02-29"));
    CHECK(Utils::isValidDate("2000-02-29"));
    CHECK(!Utils::isValidDate("1900-02-29"));
    CHECK(!Utils::isValidDate("0000-01-01"));

    const std::time_t now = std::time(nullptr);
    const std::time_t tomorrow = now + 24 * 60 * 60;
    char todayDate[11] = {};
    char tomorrowDate[11] = {};
    std::strftime(todayDate, sizeof todayDate, "%Y-%m-%d", std::localtime(&now));
    std::strftime(tomorrowDate, sizeof tomorrowDate, "%Y-%m-%d", std::localtime(&tomorrow));
    CHECK(Utils::isValidDate(todayDate));
    CHECK(!Utils::isValidDate(tomorrowDate));
    CHECK(!Utils::isValidDate("2999-01-01"));
}

void testUtils() {
    CHECK(Utils::isValidDate("2024-02-29"));
    CHECK(!Utils::isValidDate("2024/02/29"));
    CHECK(!Utils::isValidDate("2024-13-01"));
    CHECK(!Utils::isValidDate("2024-01-00"));
    CHECK(Utils::getStatusString(STATUS_ACTIVE) == "Active");
    CHECK(Utils::getStatusString(STATUS_FAULTY) == "Faulty");
    CHECK(Utils::getStatusString(STATUS_MAINT) == "Maintenance");
    CHECK(Utils::getStatusString(-1) == "Unknown");
}
}

int main() {
    testFaults();
    testCsv();
    testManagerCsv();
    testDuplicateCsv();
    testManagerSave();
    testTickets();
    testUtils();
    testInstallDates();
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed != 0;
}
