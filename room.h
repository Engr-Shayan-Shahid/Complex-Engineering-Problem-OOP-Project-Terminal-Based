#ifndef ROOM_H
#define ROOM_H

#include "ElectricalDevice.h"
#include <string>

using namespace std;

class Room {
private:
    int roomId;
    string roomName;
    double currentTemp;
    double comfortMin;
    double comfortMax;

    ElectricalDevice** devices;
    int deviceCount;
    int deviceCapacity;

    void validateTempRange(double minC, double maxC) const;
    void validateTemperature(double tempC) const;
    void resizeArray(int newCapacity);
    void freeDevices();

public:
    public:
    Room();
    Room(int id, const string& name, double tempC, double minC, double maxC);
    Room(const Room& other);
    Room& operator=(const Room& other);
    ~Room();

    int getRoomId() const;
    string getRoomName() const;
    double getCurrentTemp() const;
    double getComfortMin() const;
    double getComfortMax() const;
    int getDeviceCount() const;

    void setCurrentTemp(double tempC);
    void setComfortRange(double minC, double maxC);

    void addDevice(ElectricalDevice* device);
    bool removeDeviceById(int id);

    double getTotalPowerWatts() const;
    bool isComfortable() const;

    ElectricalDevice* getDeviceAt(int index) const;
};

#endif