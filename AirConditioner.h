#ifndef AIRCONDITIONER_H
#define AIRCONDITIONER_H

#include "ElectricalDevice.h"

class AirConditioner : public ElectricalDevice {
    private:
        double targettemp;
        double hoursruntime;

    public:
        AirConditioner(int id, string name, double powerrating, double targettemp = 22.0, double hoursruntime = 1.0)
        : ElectricalDevice(id, name, powerrating) {
            if (targettemp < 16.0 || targettemp > 30.0) {
                throw invalid_argument("AC temprature must be 16-30 C.");
            }
            if (hoursruntime < 0) {
                throw invalid_argument("Runtime cannot be negative.");
            }
            this->targettemp = targettemp;
            this->hoursruntime = hoursruntime;
        }

        double calculatepower() const override {
            if (!ison) return 0.0;
            return powerrating;
        }

        void updatebehavior() override { }

        void display() const override {
            cout << *this << " | Target: " << targettemp << "C | Runtime: " << hoursruntime << "h" << endl;
        }

        ElectricalDevice* clone() const override {
            return new AirConditioner(*this);
        }

        string getDeviceType() const override {
            return "AC";
        }

        double gettargettemp() const { return targettemp; }
        double gethoursruntime() const { return hoursruntime; }

        void settargettemp(double t) {
            if (t < 16.0 || t > 30.0) {
                throw invalid_argument("AC temprature must be 16-30 C.");
            }
            targettemp = t;
        }

        void sethoursruntime(double h) {
            if (h < 0) {
                throw invalid_argument("Runtime cannot be negative.");
            }
            hoursruntime = h;
        }
};

#endif