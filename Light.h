#ifndef LIGHT_H
#define LIGHT_H

#include "ElectricalDevice.h"

class Light : public ElectricalDevice {
    private:
        int brightness;

    public:
        Light(int id, string name, double powerrating, int brightness = 50)
        : ElectricalDevice(id, name, powerrating) {
            if (brightness < 0 || brightness > 100) {
                throw invalid_argument("Brightness must be 0-100.");
            }
            this->brightness = brightness;
        }

        double calculatepower() const override {
            if (!ison) return 0.0;
            if (brightness > 50)
                return powerrating * (brightness / 100.0) * 1.2;
            return powerrating * (brightness / 100.0);
        }

        void updatebehavior() override {
            if (brightness > 50) brightness = 50;
        }

        void display() const override {
            cout << *this << " | Brightness: " << brightness << "%" << endl;
        }

        ElectricalDevice* clone() const override {
            return new Light(*this);
        }

        string getDeviceType() const override {
            return "LIGHT";
        }

        int getbrightness() const { return brightness; }

        void setbrightness(int b) {
            if (b < 0 || b > 100) {
                throw invalid_argument("Brightness must be 0-100");
            }
            brightness = b;
        }
};

#endif