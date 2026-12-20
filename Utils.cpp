#include "Utils.h"
#include <ctime>
#include <cctype>
#include <cmath>
#include <cerrno>
#include <cstdlib>

namespace Utils {

bool isCsvSafeText(const std::string& text) {
    return text.find_first_of(",\"\r\n") == std::string::npos;
}

bool parseFiniteNumber(const std::string& text, double& value) {
    const char* start = text.c_str();
    char* end;
    errno = 0;
    const double result = std::strtod(start, &end);
    if (end == start || end != start + text.size() || errno == ERANGE ||
        !std::isfinite(result) || std::fpclassify(result) == FP_SUBNORMAL)
        return false;

    // Some runtimes underflow to zero without setting ERANGE.
    if (result == 0 && text.find_first_of("123456789") < text.find_first_of("eE"))
        return false;

    value = result;
    return true;
}

std::string formatDouble(double value) {
    std::ostringstream output;
    output << std::setprecision(15) << value;
    double parsed;
    if (parseFiniteNumber(output.str(), parsed) && parsed == value) return output.str();
    output.str("");
    output << std::setprecision(17) << value;
    return output.str();
}

bool isValidDate(const std::string& date) {
    const std::time_t now = std::time(nullptr);
    if (now == std::time_t(-1)) return false;
    const std::tm* today = std::localtime(&now);
    if (!today) return false;
    return isValidDate(date, today->tm_year + 1900, today->tm_mon + 1, today->tm_mday);
}

bool isValidDate(const std::string& date, int todayYear, int todayMonth, int todayDay) {
    if (date.length() != 10) return false;
    if (date[4] != '-' || date[7] != '-') return false;
    
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) return false;
    }
    
    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));
    
    if (year < 1) return false;
    if (month < 1 || month > 12) return false;

    constexpr int monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = monthDays[month - 1];
    if (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) {
        ++maxDay;
    }
    if (day < 1 || day > maxDay) return false;

    if (year != todayYear) return year < todayYear;
    if (month != todayMonth) return month < todayMonth;
    return day <= todayDay;
}

std::string readNonEmptyLine(const std::string& prompt) {
    std::string input;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, input)) throw InputClosed{};
        if (!input.empty()) {
            return input;
        }
        std::cout << "Input cannot be empty. Please try again.\n";
    }
}

int readIntInRange(const std::string& prompt, int minVal, int maxVal) {
    std::string input;
    int value;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, input)) throw InputClosed{};
        if (input.empty()) {
            std::cout << "Input cannot be empty. Please enter a number between " << minVal << " and " << maxVal << ".\n";
            continue;
        }
        std::stringstream ss(input);
        if (ss >> value && ss.eof()) {
            if (value >= minVal && value <= maxVal) {
                return value;
            }
            std::cout << "Value must be between " << minVal << " and " << maxVal << ". Please try again.\n";
        } else {
            std::cout << "Invalid integer. Please enter a number between " << minVal << " and " << maxVal << ".\n";
        }
    }
}

double readNonNegativeDouble(const std::string& prompt) {
    std::string input;
    double value;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, input)) throw InputClosed{};
        if (input.empty()) {
            std::cout << "Input cannot be empty. Please enter a non-negative number.\n";
            continue;
        }
        if (parseFiniteNumber(input, value)) {
            if (value >= 0) {
                return value;
            }
            std::cout << "Value must be non-negative. Please try again.\n";
        } else {
            std::cout << "Invalid number. Please enter a valid non-negative number.\n";
        }
    }
}

double readSignedDouble(const std::string& prompt) {
    while (true) {
        double value;
        if (parseFiniteNumber(readNonEmptyLine(prompt), value)) return value;
        std::cout << "Invalid number. Please enter a finite number.\n";
    }
}

void clearCin() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

std::string getStatusString(int status) {
    switch (status) {
        case STATUS_ACTIVE: return "Active";
        case STATUS_FAULTY: return "Faulty";
        case STATUS_MAINT:  return "Maintenance";
        default: return "Unknown";
    }
}

std::string getCurrentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);
    std::ostringstream oss;
    oss << std::put_time(localTime, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

}
