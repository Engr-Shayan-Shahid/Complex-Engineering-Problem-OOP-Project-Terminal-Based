#ifndef ELECTRICALDEVICE_H
#define ELECTRICALDEVICE_H

#include <iostream>
#include <string>
#include <stdexcept>

using namespace std;

class ElectricalDevice {
protected:
    int deviceid;
    string name;
    double powerrating;
    bool ison;

    static int& counter() {
        static int c = 0;
        return c;
    }

public:
    ElectricalDevice(int id, const string& name, double powerrating) {
        if (powerrating < 0)
            throw invalid_argument("Power Rating cannot be negative");
        if (name.empty())
            throw invalid_argument("Device name cannot be empty");

        this->deviceid = id;
        this->name = name;
        this->powerrating = powerrating;
        this->ison = false;
        counter()++;
    }

    ElectricalDevice(const ElectricalDevice& other)
        : deviceid(other.deviceid),
          name(other.name),
          powerrating(other.powerrating),
          ison(other.ison) {
        counter()++;
    }

    virtual ~ElectricalDevice() {
        counter()--;
    }

    virtual double calculatepower() const = 0;
    virtual void updatebehavior() = 0;
    virtual void display() const = 0;
    virtual ElectricalDevice* clone() const = 0;
    virtual string getDeviceType() const = 0;

    double calculatePower() const { return calculatepower(); }
    void updateBehavior() { updatebehavior(); }

    void turnon() { ison = true; }
    void turnoff() { ison = false; }
    void turnOn() { turnon(); }
    void turnOff() { turnoff(); }

    int getdeviceid() const { return deviceid; }
    string getname() const { return name; }
    double getpowerrating() const { return powerrating; }
    bool getstatus() const { return ison; }
    static int getdevicecount() { return counter(); }

    int getDeviceId() const { return deviceid; }
    string getName() const { return name; }
    double getPowerRating() const { return powerrating; }
    bool getIsOn() const { return ison; }

    double operator+(const ElectricalDevice& other) const {
        return this->calculatepower() + other.calculatepower();
    }

    friend ostream& operator<<(ostream& os, const ElectricalDevice& d) {
        os << "[" << d.deviceid << "] " << d.name
           << " | Rating: " << d.powerrating << "W"
           << " | Status: " << (d.ison ? "ON" : "OFF")
           << " | Draw: " << d.calculatepower() << "W";
        return os;
    }
};

#endif