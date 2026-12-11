#ifndef BUILDING_H
#define BUILDING_H

#include "Room.h"
#include <string>

using namespace std;

class Building {
private:
    int buildingId;
    string buildingName;
    double electricityRatePerKWh;
    double baselinePowerWatts;
    double optimizedPowerWatts;

    Room* rooms;
    int roomCount;
    int roomCapacity;

    void resizeRooms(int newCapacity);
    void freeRooms();

public:
    Building(int id, const string& name, double ratePerKWh);
    Building(const Building& other);
    Building& operator=(const Building& other);
    ~Building();

    int getBuildingId() const;
    string getBuildingName() const;
    double getElectricityRatePerKWh() const;
    int getRoomCount() const;

    void setElectricityRatePerKWh(double ratePerKWh);
    void addRoom(const Room& room);

    double getTotalPowerWatts() const;
    double getTotalPowerKW() const;
    double calculateEnergyKWh(double runtimeHours = 1.0) const;
    double calculateCost(double runtimeHours = 1.0) const;

    int getComfortableRoomCount() const;
    void runOptimization(double runtimeHours = 1.0);
    void printComparisonSummary(double runtimeHours = 1.0) const;

    double getBaselinePower() const;
    double getOptimizedPower() const;

    Room& getRoomAt(int index);
    const Room& getRoomAt(int index) const;
};

#endif