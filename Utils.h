#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <iostream>
#include <limits>
#include <sstream>
#include <iomanip>

#define STATUS_ACTIVE  0
#define STATUS_FAULTY  1
#define STATUS_MAINT   2

namespace Utils {
    struct InputClosed {};

    struct Range {
        double min, max;
        bool contains(double value) const { return value >= min && value <= max; }
    };
    constexpr Range panelArea{0.5, 50};
    constexpr Range ratedEfficiency{0.05, 0.25};
    constexpr Range degradation{0, 5};
    constexpr Range capacityKW{1, 500};
    constexpr Range tempThreshold{30, 90};
    constexpr Range ratedVoltage{100, 500};
    constexpr double faultTolerance = 1e-12;

    bool isCsvSafeText(const std::string& text);
    bool parseFiniteNumber(const std::string& text, double& value);
    std::string formatDouble(double value);
    bool isValidDate(const std::string& date);
    bool isValidDate(const std::string& date, int todayYear, int todayMonth, int todayDay);
    std::string readNonEmptyLine(const std::string& prompt);
    int readIntInRange(const std::string& prompt, int minVal, int maxVal);
    double readNonNegativeDouble(const std::string& prompt);
    double readSignedDouble(const std::string& prompt);
    void clearCin();
    std::string getStatusString(int status);
    std::string getCurrentTimestamp();
}

#endif
