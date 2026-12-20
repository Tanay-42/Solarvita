#include "SolarFarmManager.h"
#include "Utils.h"
#include <iostream>
#include <fstream>
#include <iomanip>

void printMainMenu() {
    std::cout << "\n========== Solarvita : Solar Farm Management System ==========\n";
    std::cout << "1. Manage Devices\n";
    std::cout << "2. Ingest Sensor Reading\n";
    std::cout << "3. Generate Analytics / Dashboard\n";
    std::cout << "4. Predictive Maintenance\n";
    std::cout << "5. Generate Reports\n";
    std::cout << "6. Save / Load CSV\n";
    std::cout << "0. Exit\n";
    std::cout << "==============================================================\n";
}

void printDeviceMenu() {
    std::cout << "\n--- Manage Devices ---\n";
    std::cout << "1. List all devices\n";
    std::cout << "2. Search by Device ID\n";
    std::cout << "3. List by Farm (City)\n";
    std::cout << "4. List by Type\n";
    std::cout << "5. Update Status\n";
    std::cout << "6. Add new device\n";
    std::cout << "0. Back to main menu\n";
}

void printSaveLoadMenu() {
    std::cout << "\n--- Save / Load CSV ---\n";
    std::cout << "1. Save to CSV\n";
    std::cout << "2. Load from CSV\n";
    std::cout << "0. Back to main menu\n";
}

int main() {
    SolarFarmManager manager;
    int mainChoice = -1;
    
    std::cout << "Welcome to Solarvita : Solar Farm Management System\n";
    
    if (!std::ifstream("devices.csv") || !manager.loadData("devices.csv")) {
        std::cout << "Using built-in default devices.\n";
    }

    try {
        while (mainChoice != 0) {
            printMainMenu();
            mainChoice = Utils::readIntInRange("Enter choice: ", 0, 6);

            switch (mainChoice) {
                case 1: {
                    int deviceChoice = -1;
                    while (deviceChoice != 0) {
                        printDeviceMenu();
                        deviceChoice = Utils::readIntInRange("Enter choice: ", 0, 6);

                        switch (deviceChoice) {
                            case 1:
                                manager.listAllDevices();
                                break;
                            case 2: {
                                std::string id = Utils::readNonEmptyLine("Enter Device ID: ");
                                manager.searchByDeviceId(id);
                                break;
                            }
                            case 3: {
                                std::string farm = Utils::readNonEmptyLine("Enter Farm (City): ");
                                manager.listByFarm(farm);
                                break;
                            }
                            case 4: {
                                std::cout << "\nSelect Device Type:\n";
                                std::cout << "1. Panel\n";
                                std::cout << "2. Inverter\n";
                                std::cout << "3. WeatherStation\n";
                                std::cout << "4. GridTieMeter\n";
                                int typeChoice = Utils::readIntInRange("Enter choice (1-4): ", 1, 4);
                                std::string type;
                                switch (typeChoice) {
                                    case 1: type = "Panel"; break;
                                    case 2: type = "Inverter"; break;
                                    case 3: type = "WeatherStation"; break;
                                    case 4: type = "GridTieMeter"; break;
                                }
                                manager.listByType(type);
                                break;
                            }
                            case 5: {
                                std::string id = Utils::readNonEmptyLine("Enter Device ID: ");
                                int status = Utils::readIntInRange("Enter new status (0=Active, 1=Faulty, 2=Maintenance): ", 0, 2);
                                manager.updateStatus(id, status);
                                break;
                            }
                            case 6:
                                manager.addNewDevice();
                                break;
                            case 0:
                                break;
                            default:
                                std::cout << "Invalid choice.\n";
                        }
                    }
                    break;
                }
                case 2:
                    manager.ingestSensorReading();
                    break;
                case 3:
                    manager.generateAnalytics();
                    break;
                case 4:
                    manager.predictiveMaintenance();
                    break;
                case 5:
                    manager.generateReports();
                    break;
                case 6: {
                    int slChoice = -1;
                    while (slChoice != 0) {
                        printSaveLoadMenu();
                        slChoice = Utils::readIntInRange("Enter choice: ", 0, 2);
                        switch (slChoice) {
                            case 1: {
                                std::string filename = Utils::readNonEmptyLine("Enter filename to save: ");
                                manager.saveData(filename);
                                break;
                            }
                            case 2: {
                                std::string filename = Utils::readNonEmptyLine("Enter filename to load: ");
                                manager.loadData(filename);
                                break;
                            }
                            case 0:
                                break;
                            default:
                                std::cout << "Invalid choice.\n";
                        }
                    }
                    break;
                }
                case 0:
                    std::cout << "Thank you for using Solarvita. Goodbye!\n";
                    break;
                default:
                    std::cout << "Invalid choice.\n";
            }
        }
    } catch (const Utils::InputClosed&) {
        std::cout << "Input closed. Exiting.\n";
    }

    return 0;
}
