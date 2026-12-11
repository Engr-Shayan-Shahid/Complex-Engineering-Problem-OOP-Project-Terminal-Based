#include "Building.h"
#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace std;

void Building::freeRooms() {
    if (rooms != nullptr) {
        delete[] rooms;
        rooms = nullptr;
    }
    roomCount = 0;
    roomCapacity = 0;
}

void Building::resizeRooms(int newCapacity) {
    if (newCapacity < roomCount) {
        throw invalid_argument("New room capacity cannot be smaller than room count.");
    }

    Room* newArr = nullptr;
    if (newCapacity > 0) {
        newArr = new Room[newCapacity];
        for (int i = 0; i < roomCount; ++i) {
            newArr[i] = rooms[i];
        }
    }

    delete[] rooms;
    rooms = newArr;
    roomCapacity = newCapacity;
}

Building::Building(int id, const string& name, double ratePerKWh)
    : buildingId(id),
      buildingName(name),
      electricityRatePerKWh(ratePerKWh),
      baselinePowerWatts(0.0),
      optimizedPowerWatts(0.0),
      rooms(nullptr),
      roomCount(0),
      roomCapacity(0) {
    if (id <= 0) {
        throw invalid_argument("Building ID must be positive.");
    }
    if (name.empty()) {
        throw invalid_argument("Building name cannot be empty.");
    }
    setElectricityRatePerKWh(ratePerKWh);
}

Building::Building(const Building& other)
    : buildingId(other.buildingId),
      buildingName(other.buildingName),
      electricityRatePerKWh(other.electricityRatePerKWh),
      baselinePowerWatts(other.baselinePowerWatts),
      optimizedPowerWatts(other.optimizedPowerWatts),
      rooms(nullptr),
      roomCount(0),
      roomCapacity(0) {
    if (other.roomCapacity > 0) {
        rooms = new Room[other.roomCapacity];
        roomCapacity = other.roomCapacity;
        for (int i = 0; i < other.roomCount; ++i) {
            rooms[i] = other.rooms[i];
            ++roomCount;
        }
    }
}

Building& Building::operator=(const Building& other) {
    if (this != &other) {
        freeRooms();

        buildingId = other.buildingId;
        buildingName = other.buildingName;
        electricityRatePerKWh = other.electricityRatePerKWh;
        baselinePowerWatts = other.baselinePowerWatts;
        optimizedPowerWatts = other.optimizedPowerWatts;

        if (other.roomCapacity > 0) {
            rooms = new Room[other.roomCapacity];
            roomCapacity = other.roomCapacity;
            for (int i = 0; i < other.roomCount; ++i) {
                rooms[i] = other.rooms[i];
                ++roomCount;
            }
        }
    }
    return *this;
}

Building::~Building() {
    freeRooms();
}

int Building::getBuildingId() const { return buildingId; }
string Building::getBuildingName() const { return buildingName; }
double Building::getElectricityRatePerKWh() const { return electricityRatePerKWh; }
int Building::getRoomCount() const { return roomCount; }

void Building::setElectricityRatePerKWh(double ratePerKWh) {
    if (ratePerKWh < 0.0) {
        throw invalid_argument("Electricity rate cannot be negative.");
    }
    electricityRatePerKWh = ratePerKWh;
}

void Building::addRoom(const Room& room) {
    if (roomCount == roomCapacity) {
        int nextCap = (roomCapacity == 0) ? 4 : roomCapacity * 2;
        resizeRooms(nextCap);
    }
    rooms[roomCount] = room;
    ++roomCount;
}

double Building::getTotalPowerWatts() const {
    double total = 0.0;
    for (int i = 0; i < roomCount; ++i) {
        total += rooms[i].getTotalPowerWatts();
    }
    return total;
}

double Building::getTotalPowerKW() const {
    return getTotalPowerWatts() / 1000.0;
}

double Building::calculateEnergyKWh(double runtimeHours) const {
    if (runtimeHours < 0.0) {
        throw invalid_argument("Runtime hours cannot be negative.");
    }
    return getTotalPowerKW() * runtimeHours;
}

double Building::calculateCost(double runtimeHours) const {
    return calculateEnergyKWh(runtimeHours) * electricityRatePerKWh;
}

int Building::getComfortableRoomCount() const {
    int count = 0;
    for (int i = 0; i < roomCount; ++i) {
        if (rooms[i].isComfortable()) {
            ++count;
        }
    }
    return count;
}

void Building::runOptimization(double runtimeHours) {
    if (runtimeHours < 0.0) {
        throw invalid_argument("Runtime hours cannot be negative.");
    }

    baselinePowerWatts = getTotalPowerWatts();

    for (int r = 0; r < roomCount; ++r) {
        int count = rooms[r].getDeviceCount();
        for (int d = 0; d < count; ++d) {
            ElectricalDevice* dev = rooms[r].getDeviceAt(d);
            if (dev == nullptr) continue;

            string type = dev->getDeviceType();
            if (type == "LIGHT") {
                dev->turnOn();
                dev->updateBehavior();
            } else if (type == "FAN") {
                dev->turnOn();
                dev->updateBehavior();
            }
        }
    }

    optimizedPowerWatts = getTotalPowerWatts();
    printComparisonSummary(runtimeHours);
}

void Building::printComparisonSummary(double runtimeHours) const {
    double baseKW = baselinePowerWatts / 1000.0;
    double optKW = optimizedPowerWatts / 1000.0;
    double baseEnergy = baseKW * runtimeHours;
    double optEnergy = optKW * runtimeHours;
    double baseCost = baseEnergy * electricityRatePerKWh;
    double optCost = optEnergy * electricityRatePerKWh;

    cout << "\n--- Optimization Comparison (" << buildingName << ") ---\n";
    cout << fixed << setprecision(3);
    cout << "Baseline Power : " << baselinePowerWatts << " W (" << baseKW << " kW)\n";
    cout << "Optimized Power: " << optimizedPowerWatts << " W (" << optKW << " kW)\n";
    cout << "Power Saved    : " << (baselinePowerWatts - optimizedPowerWatts) << " W\n";
    cout << setprecision(2);
    cout << "Baseline Cost  : " << baseCost << " | Optimized Cost: " << optCost
         << " | Savings: " << (baseCost - optCost) << "\n";
}

double Building::getBaselinePower() const { return baselinePowerWatts; }
double Building::getOptimizedPower() const { return optimizedPowerWatts; }

Room& Building::getRoomAt(int index) {
    if (index < 0 || index >= roomCount) {
        throw out_of_range("Room index out of range.");
    }
    return rooms[index];
}

const Room& Building::getRoomAt(int index) const {
    if (index < 0 || index >= roomCount) {
        throw out_of_range("Room index out of range.");
    }
    return rooms[index];
}