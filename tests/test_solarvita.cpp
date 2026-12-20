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
    testTickets();
    testUtils();
    testInstallDates();
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed != 0;
}
