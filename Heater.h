#ifndef HEATER_H
#define HEATER_H

#include "ElectricalDevice.h"

class Heater : public ElectricalDevice {
    private:
        double targettemp;
        double hoursruntime;

    public:
        Heater(int id, string name, double powerrating,
            double targettemp = 22.0, double hoursruntime = 1.0)
        : ElectricalDevice(id, name, powerrating) {
            if (targettemp < 15.0 || targettemp > 35.0) {
                throw invalid_argument("Heat Temperature must be 15-35 C.");
            }
            if (hoursruntime < 0) {
                throw invalid_argument("Runtime Cannot be negative.");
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
            cout << *this << " | Target: " << targettemp
                 << " C | Runtime: " << hoursruntime << "h" << endl;
        }

        ElectricalDevice* clone() const override {
            return new Heater(*this);
        }

        string getDeviceType() const override {
            return "HEATER";
        }

        double gettargettemp() const { return targettemp; }
        double gethoursruntime() const { return hoursruntime; }

        void settargettemp(double t) {
            if (t < 15.0 || t > 35.0) {
                throw invalid_argument("Heater temprature must be 15-35 C");
            }
            targettemp = t;
        }

        void sethoursruntime(double h) {
            if (h < 0) {
                throw invalid_argument("Runtime cannot be negative");
            }
            hoursruntime = h;
        }
};

#endif