#ifndef FAN_H
#define FAN_H

#include "ElectricalDevice.h"

class Fan : public ElectricalDevice {
    private:
        int speed;

    public:
        Fan(int id, string name, double powerrating, int speed = 1)
        : ElectricalDevice(id, name, powerrating) {
            if (speed < 1 || speed > 3)
                throw invalid_argument("Fan speed must be 1, 2 , or 3.");
            this->speed = speed;
        }

        double calculatepower() const override {
            if (!ison) return 0.0;
            if (speed == 1) return powerrating * 0.4;
            if (speed == 2) return powerrating * 0.7;
            return powerrating;
        }

        void updatebehavior() override {
            if (speed > 1) speed = 1;
        }

        void display() const override {
            cout << *this << " | Speed: Level " << speed << endl;
        }

        ElectricalDevice* clone() const override {
            return new Fan(*this);
        }

        string getDeviceType() const override {
            return "FAN";
        }

        int getspeed() const { return speed; }

        void setspeed(int s) {
            if (s < 1 || s > 3) {
                throw invalid_argument("Fan speed must be 1, 2, or 3.");
            }
            speed = s;
        }
};

#endif