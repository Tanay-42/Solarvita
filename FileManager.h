#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <vector>
#include <map>
#include "SolarDevice.h"

class FileManager {
public:
    static void saveToCSV(const std::map<std::string, SolarDevice*>& devices, const std::string& filename);
    static void loadFromCSV(std::map<std::string, SolarDevice*>& devices, const std::string& filename);
    static std::vector<std::string> split(const std::string& str, char delimiter);
};

#endif