#include "room.h"
#include <stdexcept>

using namespace std;

Room::Room()
    : roomId(0),
      roomName(""),
      currentTemp(22.0),
      comfortMin(18.0),
      comfortMax(26.0),
      devices(nullptr),
      deviceCount(0),
      deviceCapacity(0) {
}

void Room::validateTempRange(double minC, double maxC) const {
    if (minC > maxC) {
        throw invalid_argument("comfortMin cannot be greater than comfortMax.");
    }
}

void Room::validateTemperature(double tempC) const {
    if (tempC < -50.0 || tempC > 80.0) {
        throw out_of_range("Room temperature is outside valid bounds.");
    }
}

void Room::freeDevices() {
    if (devices != nullptr) {
        for (int i = 0; i < deviceCount; ++i) {
            delete devices[i];
            devices[i] = nullptr;
        }
        delete[] devices;
        devices = nullptr;
    }
    deviceCount = 0;
    deviceCapacity = 0;
}

void Room::resizeArray(int newCapacity) {
    if (newCapacity < deviceCount) {
        throw invalid_argument("New capacity cannot be smaller than current device count.");
    }

    ElectricalDevice** newArr = nullptr;
    if (newCapacity > 0) {
        newArr = new ElectricalDevice*[newCapacity];
        for (int i = 0; i < newCapacity; ++i) {
            newArr[i] = nullptr;
        }
        for (int i = 0; i < deviceCount; ++i) {
            newArr[i] = devices[i];
        }
    }

    delete[] devices;
    devices = newArr;
    deviceCapacity = newCapacity;
}

Room::Room(int id, const string& name, double tempC, double minC, double maxC)
    : roomId(id),
      roomName(name),
      currentTemp(tempC),
      comfortMin(minC),
      comfortMax(maxC),
      devices(nullptr),
      deviceCount(0),
      deviceCapacity(0) {
    if (id <= 0) {
        throw invalid_argument("Room ID must be positive.");
    }
    if (name.empty()) {
        throw invalid_argument("Room name cannot be empty.");
    }
    validateTempRange(minC, maxC);
    validateTemperature(tempC);
}

Room::Room(const Room& other)
    : roomId(other.roomId),
      roomName(other.roomName),
      currentTemp(other.currentTemp),
      comfortMin(other.comfortMin),
      comfortMax(other.comfortMax),
      devices(nullptr),
      deviceCount(0),
      deviceCapacity(0) {
    if (other.deviceCapacity > 0) {
        devices = new ElectricalDevice*[other.deviceCapacity];
        deviceCapacity = other.deviceCapacity;
        for (int i = 0; i < deviceCapacity; ++i) {
            devices[i] = nullptr;
        }
        for (int i = 0; i < other.deviceCount; ++i) {
            if (other.devices[i] != nullptr) {
                devices[i] = other.devices[i]->clone();
                ++deviceCount;
            }
        }
    }
}

Room& Room::operator=(const Room& other) {
    if (this != &other) {
        freeDevices();

        roomId = other.roomId;
        roomName = other.roomName;
        currentTemp = other.currentTemp;
        comfortMin = other.comfortMin;
        comfortMax = other.comfortMax;

        if (other.deviceCapacity > 0) {
            devices = new ElectricalDevice*[other.deviceCapacity];
            deviceCapacity = other.deviceCapacity;
            for (int i = 0; i < deviceCapacity; ++i) {
                devices[i] = nullptr;
            }
            for (int i = 0; i < other.deviceCount; ++i) {
                if (other.devices[i] != nullptr) {
                    devices[i] = other.devices[i]->clone();
                    ++deviceCount;
                }
            }
        }
    }
    return *this;
}

Room::~Room() {
    freeDevices();
}

int Room::getRoomId() const { return roomId; }
string Room::getRoomName() const { return roomName; }
double Room::getCurrentTemp() const { return currentTemp; }
double Room::getComfortMin() const { return comfortMin; }
double Room::getComfortMax() const { return comfortMax; }
int Room::getDeviceCount() const { return deviceCount; }

void Room::setCurrentTemp(double tempC) {
    validateTemperature(tempC);
    currentTemp = tempC;
}

void Room::setComfortRange(double minC, double maxC) {
    validateTempRange(minC, maxC);
    comfortMin = minC;
    comfortMax = maxC;
}

void Room::addDevice(ElectricalDevice* device) {
    if (device == nullptr) {
        throw invalid_argument("Cannot add null device pointer.");
    }
    if (device->getPowerRating() < 0.0) {
        delete device;
        throw invalid_argument("Device power rating cannot be negative.");
    }

    if (deviceCount == deviceCapacity) {
        int nextCap = (deviceCapacity == 0) ? 4 : deviceCapacity * 2;
        resizeArray(nextCap);
    }

    devices[deviceCount] = device;
    ++deviceCount;
}

bool Room::removeDeviceById(int id) {
    for (int i = 0; i < deviceCount; ++i) {
        if (devices[i] != nullptr && devices[i]->getDeviceId() == id) {
            delete devices[i];
            for (int j = i; j < deviceCount - 1; ++j) {
                devices[j] = devices[j + 1];
            }
            devices[deviceCount - 1] = nullptr;
            --deviceCount;
            return true;
        }
    }
    return false;
}

double Room::getTotalPowerWatts() const {
    double total = 0.0;
    for (int i = 0; i < deviceCount; ++i) {
        if (devices[i] != nullptr) {
            total += devices[i]->calculatePower();
        }
    }
    return total;
}

bool Room::isComfortable() const {
    return currentTemp >= comfortMin && currentTemp <= comfortMax;
}

ElectricalDevice* Room::getDeviceAt(int index) const {
    if (index < 0 || index >= deviceCount) {
        throw out_of_range("Device index out of range.");
    }
    return devices[index];
}