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
    bool isValidDate(const std::string& date);
    std::string readNonEmptyLine(const std::string& prompt);
    int readIntInRange(const std::string& prompt, int minVal, int maxVal);
    double readNonNegativeDouble(const std::string& prompt);
    void clearCin();
    std::string getStatusString(int status);
    std::string getCurrentTimestamp();
}

#endif