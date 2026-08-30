#include "Utils.h"
#include <ctime>
#include <cctype>

namespace Utils {

bool isValidDate(const std::string& date) {
    if (date.length() != 10) return false;
    if (date[4] != '-' || date[7] != '-') return false;
    
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(date[i])) return false;
    }
    
    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));
    
    if (year >= 2027) return false;
    if (month < 1 || month > 12) return false;
    if (day < 1 || day > 31) return false;
    
    return true;
}

std::string readNonEmptyLine(const std::string& prompt) {
    std::string input;
    while (true) {
        std::cout << prompt;
        std::getline(std::cin, input);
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
        std::getline(std::cin, input);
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
        std::getline(std::cin, input);
        if (input.empty()) {
            std::cout << "Input cannot be empty. Please enter a non-negative number.\n";
            continue;
        }
        std::stringstream ss(input);
        if (ss >> value && ss.eof()) {
            if (value >= 0) {
                return value;
            }
            std::cout << "Value must be non-negative. Please try again.\n";
        } else {
            std::cout << "Invalid number. Please enter a valid non-negative number.\n";
        }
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