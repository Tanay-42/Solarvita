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
#include <limits>
#include <map>
#include <queue>
#include <sstream>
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

std::string uniquePath() {
    return "tests/tmp_" + std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count());
}

void testCsv() {
    const std::string path = uniquePath() + ".csv";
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

void testReplacementAndPrecision() {
    const std::string path = uniquePath() + ".csv";
    std::ofstream(path) << "old data\n";
    Inverter inv("Hot", "West", "Shed", "2024-03-01", 0, 25, 60, 60.00001, 18.5);
    CHECK(inv.detectFault());
    CHECK(FileManager::saveToCSV({{"Hot", &inv}}, path));
    CHECK(!std::ifstream(path + ".tmp"));
    CHECK(!std::ifstream(path + ".bak"));
    std::map<std::string, SolarDevice*> loaded;
    CHECK(FileManager::loadFromCSV(loaded, path));
    auto copy = dynamic_cast<Inverter*>(loaded["Hot"]);
    CHECK(copy && copy->detectFault());
    CHECK(copy && std::abs(copy->getCurrentTemp() - 60.00001) < 1e-9);
    for (const auto& entry : loaded) delete entry.second;
    CHECK(std::remove(path.c_str()) == 0);
}

void testStrictCsv() {
    const std::string path = uniquePath() + ".csv";
    CHECK(FileManager::saveToCSV({}, path));
    std::string header;
    std::ifstream input(path);
    std::getline(input, header);
    input.close();
    const std::string panel = ",Panel,West,Roof,2024-03-01,";
    const std::string tail = ",0,0,0,0,0,0,0,0,0,0";
    const std::string grid = ",GridTieMeter,West,Gate,2024-03-01,2,0,0,0,0,0,0,0,0,0,0,0,700,";
    for (const char* ending : {"\n", "\r\n"}) {
        std::ofstream out(path, std::ios::binary);
        out << header << ending
            << "P" << panel << "0,2,0.2,0,-1" << tail << ending
            << "G" << grid << "100,500" << ending;
        out.close();
        std::map<std::string, SolarDevice*> loaded;
        CHECK(FileManager::loadFromCSV(loaded, path));
        CHECK(loaded.size() == 2);
        auto p = dynamic_cast<SolarPanel*>(loaded["P"]);
        auto g = dynamic_cast<GridTieMeter*>(loaded["G"]);
        CHECK(p && p->getCurrentOutput() == -1);
        CHECK(g && g->getGridVoltage() == 700 && g->getCapacity() == 500);
        for (const auto& entry : loaded) delete entry.second;
    }

    std::ofstream out(path);
    const std::string valid = panel + "1,2,0.2,0,350" + tail;
    out << header << '\n'
        << "NaN" << panel << "0,2,0.2,0,nan" << tail << '\n'
        << "Inf" << panel << "0,2,0.2,0,inf" << tail << '\n'
        << "Bad" << panel << "9xyz,2,0.2,0,350" << tail << '\n'
        << "Suffix" << panel << "1abc,2,0.2,0,350" << tail << '\n'
        << "Output" << panel << "0,2,0.2,0,350xyz" << tail << '\n'
        << valid << '\n'
        << "Status" << panel << "3,2,0.2,0,350" << tail << '\n'
        << "Extra" << valid << ",\n"
        << "Area" << panel << "0,0,0.2,0,350" << tail << '\n'
        << "Eff" << panel << "0,2,0.26,0,350" << tail << '\n'
        << "Deg" << panel << "0,2,0.2,6,350" << tail << '\n'
        << "Volt" << grid << "0,100\n"
        << "Cap" << grid << "230,501\n"
        << "Limit,Inverter,West,Shed,2024-03-01,0,0,0,0,0,25,29,42,18,0,0,0,0,0,0\n"
        << "Small,Inverter,West,Shed,2024-03-01,0,0,0,0,0,0,60,42,18,0,0,0,0,0,0\n"
        << "Date,Panel,West,Roof,2024-02-30,1,2,0.2,0,350" << tail << '\n'
        << "Type,Unknown,West,Roof,2024-03-01,1,2,0.2,0,350" << tail << '\n'
        << "Good" << valid << '\n';
    out.close();
    std::map<std::string, SolarDevice*> loaded;
    std::ostringstream warnings;
    auto original = std::cerr.rdbuf(warnings.rdbuf());
    const bool success = FileManager::loadFromCSV(loaded, path);
    std::cerr.rdbuf(original);
    CHECK(!success);
    CHECK(loaded.empty());
    CHECK(warnings.str().find("Load cancelled: 17 invalid lines in " + path) != std::string::npos);
    for (const auto& entry : loaded) delete entry.second;
    std::ofstream(path) << header << '\n'
        << "W,WeatherStation,West,Tower,2024-03-02,0,0,0,0,0,0,0,0,0,-1e-310,32,4.5,0,0,0\n";
    SolarFarmManager manager;
    CHECK(!manager.loadData(path));
    CHECK(std::remove(path.c_str()) == 0);
}

void testRounding() {
    SolarPanel panel("P", "West", "Roof", "2024-03-01", 0, 1.1, 0.14, 0, 92.4);
    GridTieMeter meter("G", "West", "Gate", "2024-03-01", 0, 100, 110.11, 100.1);
    CHECK(!panel.detectFault());
    CHECK(!meter.detectFault());
    panel.setCurrentOutput(92.3);
    meter.setGridVoltage(110.12);
    CHECK(panel.detectFault());
    CHECK(meter.detectFault());

    SolarPanel dev001("DEV001", "Ambattur", "Block-A", "2023-01-15", 0, 2.5, 0.18, 0.5, 269.9999999);
    GridTieMeter dev009("DEV009", "Coimbatore", "Grid Connection Point", "2023-04-15", 0, 100, 253.0000001, 230);
    CHECK(dev001.detectFault());
    CHECK(dev009.detectFault());
}

struct RedirectInput {
    std::istringstream stream;
    std::streambuf* original;
    explicit RedirectInput(const std::string& data)
        : stream(data), original(std::cin.rdbuf(stream.rdbuf())) {}
    ~RedirectInput() { std::cin.rdbuf(original); }
};

struct RedirectOutput {
    std::ostringstream stream;
    std::streambuf* original = std::cout.rdbuf(stream.rdbuf());
    std::ios::fmtflags flags = std::cout.flags();
    std::streamsize precision = std::cout.precision();

    ~RedirectOutput() {
        std::cout.rdbuf(original);
        std::cout.flags(flags);
        std::cout.precision(precision);
    }
};

void testManagerFaults() {
    const std::string path = uniquePath() + ".csv";
    SolarFarmManager manager;
    {
        const double hot = std::nextafter(60.0, 100.0);
        manager.applyReading({"DEV003", "currentTemp", hot, ""});
        RedirectOutput out;
        manager.predictiveMaintenance();
        const std::string temperature = Utils::formatDouble(hot);
        CHECK(temperature != "60" && out.stream.str().find(
            "Reason: Overheating: " + temperature + "C > 60C\n") != std::string::npos);
    }
    SolarPanel panel("P", "West", "Roof", "2024-03-01", 0, 0.6, 0.07, 0, 25.2);
    GridTieMeter meter("G", "West", "Gate", "2024-03-01", 0, 100, 110.11, 100.1);
    CHECK(!panel.detectFault());
    CHECK(FileManager::saveToCSV({{"P", &panel}, {"G", &meter}}, path));
    CHECK(manager.loadData(path));
    {
        RedirectOutput out;
        manager.generateAnalytics();
        CHECK(out.stream.str().find("Panels under 60% efficiency: 0\n") != std::string::npos);
        manager.predictiveMaintenance();
        CHECK(out.stream.str().find("No new faults detected.") != std::string::npos);
    }
    panel.setCurrentOutput(25.1);
    CHECK(panel.detectFault());
    meter.setGridVoltage(110.12);
    CHECK(FileManager::saveToCSV({{"P", &panel}, {"G", &meter}}, path));
    CHECK(manager.loadData(path));
    {
        RedirectOutput out;
        manager.generateAnalytics();
        CHECK(out.stream.str().find("Panels under 60% efficiency: 1\n") != std::string::npos);
        manager.predictiveMaintenance();
        CHECK(out.stream.str().find("Reason: Low efficiency: 59.") != std::string::npos);
        CHECK(out.stream.str().find("Reason: Voltage deviation: 10.") != std::string::npos);
    }
    manager.updateStatus("P", STATUS_ACTIVE);
    panel.setCurrentOutput(-1);
    CHECK(FileManager::saveToCSV({{"P", &panel}}, path));
    CHECK(manager.loadData(path));
    RedirectOutput out;
    manager.predictiveMaintenance();
    CHECK(out.stream.str().find("Reason: Negative output") != std::string::npos);
    CHECK(std::remove(path.c_str()) == 0);
}

void testManagerTickets() {
    const std::string path = uniquePath() + ".csv";
    Devices d;
    d.inverter.setCurrentTemp(70);
    CHECK(FileManager::saveToCSV({{"I", &d.inverter}, {"P", &d.panel}}, path));
    SolarFarmManager manager;
    CHECK(manager.loadData(path));
    manager.predictiveMaintenance();
    std::string tickets;
    {
        RedirectOutput out;
        manager.displayMaintenanceTickets();
        tickets = out.stream.str();
        CHECK(tickets.find("Priority: 2 | Device: I | Overheating:") != std::string::npos);
        CHECK(tickets.find("Priority:") == tickets.rfind("Priority:"));
    }
    CHECK(manager.saveData(path));
    std::ifstream saved(path);
    std::string header, inverter, panel;
    std::getline(saved, header);
    std::getline(saved, inverter);
    std::getline(saved, panel);
    CHECK(inverter.find("I,Inverter,West,Shed,2024-03-01,1,") == 0);
    CHECK(panel.find("P,Panel,West,Roof,2024-02-29,0,") == 0);
    saved.close();
    {
        RedirectOutput out;
        manager.predictiveMaintenance();
        CHECK(out.stream.str().find("No new faults detected.") != std::string::npos);
    }
    RedirectOutput out;
    manager.displayMaintenanceTickets();
    CHECK(out.stream.str() == tickets);
    CHECK(std::remove(path.c_str()) == 0);
}

void testFixedDates() {
    CHECK(Utils::isValidDate("2026-06-15", 2026, 6, 15));
    CHECK(!Utils::isValidDate("2026-06-16", 2026, 6, 15));
    CHECK(!Utils::isValidDate("2026-07-01", 2026, 6, 15));
    CHECK(Utils::isValidDate("2026-05-31", 2026, 6, 15));
    CHECK(Utils::isValidDate("2025-12-31", 2026, 6, 15));
    CHECK(!Utils::isValidDate("2027-01-01", 2026, 6, 15));
    CHECK(!Utils::isValidDate("202a-01-01", 2026, 6, 15));
    CHECK(!Utils::isValidDate("2024-1x-01", 2026, 6, 15));
    CHECK(!Utils::isValidDate("2024-01-1x", 2026, 6, 15));
}

std::string consoleReport(const SolarFarmManager& manager) {
    RedirectInput input("1\n");
    RedirectOutput output;
    manager.generateReports();
    return output.stream.str();
}

void testTicketResolution() {
    const std::string path = uniquePath() + ".csv";
    Inverter inv("I", "West", "Shed", "2024-03-01", 0, 3, 60, 42, 2.4);
    CHECK(FileManager::saveToCSV({{"I", &inv}}, path));
    SolarFarmManager manager;
    CHECK(manager.loadData(path));
    CHECK(consoleReport(manager).find("Inverters under 80% efficiency: 0\n") != std::string::npos);
    {
        RedirectInput input("I\ncurrentTemp\n70\n");
        manager.ingestSensorReading();
    }
    auto oneTicket = [&] {
        const auto report = consoleReport(manager);
        return report.find("[2] I - Overheating") != std::string::npos &&
               report.find("[2]") == report.rfind("[2]");
    };
    manager.predictiveMaintenance();
    CHECK(oneTicket());
    manager.updateStatus("I", STATUS_MAINT);
    CHECK(oneTicket());
    manager.predictiveMaintenance();
    CHECK(oneTicket());
    CHECK(consoleReport(manager).find("Faulty: 1 | Maintenance: 0") != std::string::npos);
    {
        RedirectOutput output;
        manager.updateStatus("I", STATUS_ACTIVE);
        CHECK(output.stream.str().find("1 maintenance ticket resolved for I.") != std::string::npos);
    }
    CHECK(consoleReport(manager).find("No maintenance tickets.") != std::string::npos);
    manager.predictiveMaintenance();
    CHECK(oneTicket());
    SolarPanel panel("I", "West", "Roof", "2024-03-01", 0, 2, 0.2, 0, 350);
    CHECK(FileManager::saveToCSV({{"I", &panel}}, path));
    CHECK(manager.loadData(path));
    const auto report = consoleReport(manager);
    CHECK(report.find("No readings recorded.") != std::string::npos);
    CHECK(report.find("No maintenance tickets.") != std::string::npos);
    CHECK(std::remove(path.c_str()) == 0);
}

void testReadingValues() {
    SensorReading reading;
    CHECK(reading.getValue() == 0.0);
    CHECK(!Utils::isValidDate("2024-03-0\xfe", 2026, 6, 15));
    SolarFarmManager manager;
    const auto before = consoleReport(manager);
    for (double value : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
        manager.applyReading({"DEV001", "currentOutput", value, ""});
        CHECK(consoleReport(manager) == before);
    }
    {
        RedirectInput input("DEV001\ncurrentOutput\n-5\nDEV004\nirradiance\n-8\n0\n");
        manager.ingestSensorReading();
        manager.ingestSensorReading();
    }
    const auto report = consoleReport(manager);
    CHECK(report.find(" | DEV001 | currentOutput = -5.00") != std::string::npos);
    CHECK(report.find(" | DEV004 | irradiance = -8.00") != std::string::npos);
    RedirectInput input("P\n1\nWest\nRoof\n2024-03-01\n0\n2\nb\n");
    RedirectOutput output;
    manager.addNewDevice();
    CHECK(output.stream.str().find("Rated Efficiency (0.05-0.25)") != std::string::npos);
}

void testRecentReadings() {
    SolarFarmManager manager;
    std::ostringstream data;
    for (int i = 1; i <= 1005; ++i) data << "DEV001\ncurrentOutput\n" << i << "\n";
    {
        RedirectInput input(data.str());
        RedirectOutput output;
        for (int i = 1; i <= 1005; ++i) manager.ingestSensorReading();
    }
    std::istringstream report(consoleReport(manager));
    std::string line;
    int count = 0;
    while (std::getline(report, line)) {
        auto pos = line.find(" | DEV001 | ");
        if (pos == std::string::npos) continue;
        CHECK(line.substr(pos) == " | DEV001 | currentOutput = " + std::to_string(1005 - count) + ".00");
        ++count;
    }
    CHECK(count == 10);
}

void testReloadHistory() {
    const std::string path = uniquePath() + ".csv";
    const std::string next = uniquePath() + "_next.csv";
    Devices d;
    CHECK(FileManager::saveToCSV({{"I", &d.inverter}, {"P", &d.panel}}, path));
    CHECK(FileManager::saveToCSV({{"P", &d.panel}}, next));
    SolarFarmManager manager;
    CHECK(manager.loadData(path));
    {
        RedirectInput input("I\ncurrentTemp\n70\nP\ncurrentOutput\n15\n");
        manager.ingestSensorReading();
        manager.ingestSensorReading();
    }
    manager.predictiveMaintenance();
    const std::string before = consoleReport(manager);
    CHECK(before.find(" | I | currentTemp = 70.00") != std::string::npos);
    CHECK(before.find("[2] I - Overheating") != std::string::npos);
    CHECK(before.find(" | P | currentOutput = 15.00") != std::string::npos);
    CHECK(before.find("[1] P - Low efficiency") != std::string::npos);
    CHECK(!manager.loadData(path + ".missing"));
    CHECK(consoleReport(manager) == before);
    CHECK(manager.loadData(next));
    const std::string after = consoleReport(manager);
    CHECK(after.find(" | I | ") == std::string::npos);
    CHECK(after.find("[2] I - ") == std::string::npos);
    CHECK(after.find(" | P | currentOutput = 15.00") != std::string::npos);
    CHECK(after.find("[1] P - Low efficiency") != std::string::npos);
    CHECK(std::remove(path.c_str()) == 0);
    CHECK(std::remove(next.c_str()) == 0);
}

template<typename F>
bool throwsInputClosed(F read) {
    RedirectInput input("");
    try {
        read();
    } catch (const Utils::InputClosed&) {
        return true;
    }
    return false;
}

void testInput() {
    CHECK(throwsInputClosed([] { Utils::readNonEmptyLine(""); }));
    CHECK(throwsInputClosed([] { Utils::readIntInRange("", 0, 2); }));
    CHECK(throwsInputClosed([] { Utils::readNonNegativeDouble(""); }));
    CHECK(throwsInputClosed([] { Utils::readSignedDouble(""); }));
    RedirectInput input("-5\n");
    CHECK(Utils::readSignedDouble("") == -5);
}

void testFiniteNumbers() {
    double value = 0;
    for (const char* invalid : {"-1e-310", "-1e-400", "1e400", "nan", "inf", "12abc", "", "12 "})
        CHECK(!Utils::parseFiniteNumber(invalid, value));
    CHECK(Utils::parseFiniteNumber("0", value) && value == 0);
    CHECK(Utils::parseFiniteNumber("-0", value) && value == 0 && std::signbit(value));
    CHECK(Utils::parseFiniteNumber("0.0", value) && value == 0);
    CHECK(Utils::parseFiniteNumber("0e5", value) && value == 0);
    CHECK(Utils::parseFiniteNumber("-5", value) && value == -5);
    CHECK(Utils::parseFiniteNumber("60.00001", value) && value == 60.00001);
    CHECK(Utils::parseFiniteNumber(" 12", value) && value == 12);
    {
        RedirectInput input("-1e-400\n-5\n");
        CHECK(Utils::readSignedDouble("") == -5);
    }
    {
        RedirectInput input("1e-400\n5\n");
        CHECK(Utils::readNonNegativeDouble("") == 5);
    }
    SolarFarmManager manager;
    RedirectInput input("W\n3\nWest\nTower\n2024-03-01\n0\n1e-400\nb\n");
    RedirectOutput output;
    manager.addNewDevice();
    CHECK(output.stream.str().find("Invalid value. Enter a number between 0 and 1500.") != std::string::npos);
}

void testDeviceInput() {
    SolarFarmManager manager;
    const auto count = manager.getDeviceCount();
    const std::string path = uniquePath() + ".csv";
    {
        RedirectInput input("Bad\rID\nb\n");
        RedirectOutput output;
        manager.addNewDevice();
        CHECK(output.stream.str().find("Select Device Type") == std::string::npos);
    }
    try {
        RedirectInput input(
            "Skip\n1\nWest\nRoof\n2024-03-01\n0\n2\n0.2\nb\n"
            "back\n"
            "bad,id\nP\n1\nbad\"farm\nWest\nbad,place\nRoof\n2024-03-01\n1abc\n1\n2\n0.2\n0\n0\n"
            "W\n3\nWest\nTower\n2024-03-01\n0\n0\n-5\n0\n"
            "I\n2\nWest\nShed\n2024-03-01\n0\n25\n60\n0\n0\n"
            "W\ntemperature\n-12\n");
        manager.addNewDevice();
        CHECK(manager.getDeviceCount() == count);
        manager.addNewDevice();
        CHECK(manager.getDeviceCount() == count);
        manager.addNewDevice();
        manager.addNewDevice();
        manager.addNewDevice();
        CHECK(manager.getDeviceCount() == count + 3);
        CHECK(manager.saveData(path));
        std::ifstream saved(path);
        std::string row;
        bool panel = false, weather = false, inverter = false;
        while (std::getline(saved, row)) {
            if (row.find("P,Panel,West,Roof,2024-03-01,1,2,0.2,0,0,") == 0) panel = true;
            if (row.find("W,WeatherStation,") == 0 && row.find(",0,-5,0,") != std::string::npos) weather = true;
            if (row.find("I,Inverter,") == 0 && row.find(",25,60,0,0,") != std::string::npos) inverter = true;
        }
        CHECK(panel);
        CHECK(weather);
        CHECK(inverter);
        saved.close();
        manager.ingestSensorReading();
        CHECK(manager.saveData(path));
        std::map<std::string, SolarDevice*> loaded;
        CHECK(FileManager::loadFromCSV(loaded, path));
        auto station = dynamic_cast<WeatherStation*>(loaded["W"]);
        CHECK(station && station->getTemperature() == -12);
        for (const auto& entry : loaded) delete entry.second;
    } catch (const Utils::InputClosed&) {
        CHECK(false);
    }
    CHECK(std::remove(path.c_str()) == 0);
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
    CHECK(!FileManager::loadFromCSV(loaded, path));
    CHECK(loaded.empty());
    CHECK(!loaded.count("P"));
    for (const auto& entry : loaded) delete entry.second;
    CHECK(std::remove(path.c_str()) == 0);
}

std::string fileContents(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    std::ostringstream contents;
    contents << input.rdbuf();
    return contents.str();
}

void testAtomicLoad() {
    const std::string path = uniquePath() + ".csv";
    const std::string snapshot = path + ".snapshot";
    SolarFarmManager manager;
    const auto count = manager.getDeviceCount();
    CHECK(manager.saveData(snapshot));
    const std::string before = fileContents(snapshot);
    std::string quoted = before;
    quoted.insert(quoted.find("Ambattur") + 3, "\"");
    std::ofstream(path, std::ios::binary) << quoted;
    CHECK(!manager.loadData(path));
    CHECK(manager.saveData(snapshot));
    CHECK(fileContents(snapshot) == before);
    Devices d;
    for (bool mixed : {false, true}) {
        std::map<std::string, SolarDevice*> rows;
        if (mixed) rows.emplace("P", &d.panel);
        CHECK(FileManager::saveToCSV(rows, path));
        std::ofstream(path, std::ios::app) << "broken\n";
        CHECK(!manager.loadData(path));
        CHECK(manager.getDeviceCount() == count);
        CHECK(manager.saveData(snapshot));
        CHECK(fileContents(snapshot) == before);
    }
    CHECK(FileManager::saveToCSV({}, path));
    std::ofstream(path, std::ios::app) << "\n";
    std::map<std::string, SolarDevice*> occupied{{"I", &d.inverter}};
    CHECK(!FileManager::loadFromCSV(occupied, path));
    CHECK(occupied.size() == 1 && occupied.at("I") == &d.inverter);
    CHECK(manager.loadData(path) && manager.getDeviceCount() == 0);
    CHECK(std::remove(snapshot.c_str()) == 0);
    CHECK(std::remove(path.c_str()) == 0);
}

void testSafeSave() {
    const std::string path = uniquePath() + ".csv";
    CHECK(!FileManager::saveToCSV({{"I", nullptr}}, path));
    CHECK(!std::ifstream(path));
    bool noTemps = !std::ifstream(path + ".tmp");
    for (int i = 1; i < 100; ++i) {
        if (std::ifstream(path + ".tmp" + std::to_string(i))) noTemps = false;
    }
    CHECK(noTemps);
    std::ofstream(path) << "old";
    std::ofstream(path + ".tmp") << "unrelated";
    std::ofstream(path + ".bak") << "keep";
    const double hot = std::nextafter(60.0, 100.0);
    Inverter inv("I", "West", "Shed", "2024-03-01", 0, 25, 60, hot, 18.5);
    CHECK(Utils::formatDouble(0.2) == "0.2");
    CHECK(Utils::formatDouble(18.5) == "18.5");
    CHECK(FileManager::saveToCSV({{"I", &inv}}, path));
    CHECK(fileContents(path + ".tmp") == "unrelated");
    CHECK(fileContents(path + ".bak") == "keep");
    CHECK(!std::ifstream(path + ".tmp1"));
    std::map<std::string, SolarDevice*> loaded;
    CHECK(FileManager::loadFromCSV(loaded, path));
    auto copy = dynamic_cast<Inverter*>(loaded["I"]);
    CHECK(copy && copy->getCurrentTemp() == hot && copy->detectFault());
    for (const auto& entry : loaded) delete entry.second;
    const std::string before = fileContents(path);
    for (const char* location : {"Roof, East", "Roof\"", "Roof\r", "Roof\n"}) {
        inv.setCommonFields("I", "West", location, "2024-03-01", 0);
        CHECK(!FileManager::saveToCSV({{"I", &inv}}, path));
        CHECK(fileContents(path) == before);
    }
    inv.setCommonFields("I,", "West", "Roof", "2024-03-01", 0);
    CHECK(!FileManager::saveToCSV({{"I", &inv}}, path));
    inv.setCommonFields("I", "West\"", "Roof", "2024-03-01", 0);
    CHECK(!FileManager::saveToCSV({{"I", &inv}}, path));
    inv.setCommonFields("I", "West", "Roof", "2024-03-01\r", 0);
    CHECK(!FileManager::saveToCSV({{"I", &inv}}, path));
    CHECK(fileContents(path) == before);
    for (int i = 1; i < 100; ++i) std::ofstream(path + ".tmp" + std::to_string(i)) << "keep";
    CHECK(!FileManager::saveToCSV({}, path));
    CHECK(fileContents(path) == before);
    bool intact = true;
    for (int i = 1; i < 100; ++i) {
        const auto temp = path + ".tmp" + std::to_string(i);
        if (fileContents(temp) != "keep" || std::remove(temp.c_str()) != 0) intact = false;
    }
    CHECK(intact);
    CHECK(std::remove((path + ".tmp").c_str()) == 0);
    CHECK(std::remove((path + ".bak").c_str()) == 0);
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
    const std::tm today = *std::localtime(&now);
    std::tm tomorrow = today;
    ++tomorrow.tm_mday;
    tomorrow.tm_isdst = -1;
    std::mktime(&tomorrow);
    char todayDate[11] = {};
    char tomorrowDate[11] = {};
    std::strftime(todayDate, sizeof todayDate, "%Y-%m-%d", &today);
    std::strftime(tomorrowDate, sizeof tomorrowDate, "%Y-%m-%d", &tomorrow);
    CHECK(Utils::isValidDate(todayDate));
    CHECK(!Utils::isValidDate(tomorrowDate));
    CHECK(!Utils::isValidDate("2999-01-01"));
}

void testUtils() {
    for (char c : {',', '"', '\r', '\n'})
        CHECK(!Utils::isCsvSafeText(std::string(1, c)));
    CHECK(Utils::isCsvSafeText("Block-A"));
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
    testAtomicLoad();
    testSafeSave();
    testTickets();
    testUtils();
    testInstallDates();
    testReplacementAndPrecision();
    testStrictCsv();
    testRounding();
    testInput();
    testFiniteNumbers();
    testDeviceInput();
    testManagerFaults();
    testManagerTickets();
    testFixedDates();
    testReloadHistory();
    testTicketResolution();
    testReadingValues();
    testRecentReadings();
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed != 0;
}
