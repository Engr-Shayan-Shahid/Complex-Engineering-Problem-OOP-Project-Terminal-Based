#ifndef DATALOGGER_H
#define DATALOGGER_H

#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <ctime>

#include "Building.h"
#include "Light.h"
#include "Fan.h"
#include "AirConditioner.h"
#include "Heater.h"

using namespace std;

class DataLogger {
private:
    string buildingFile;
    string devicesFile;
    string resultsFile;

    static const int MAX_FIELDS = 10;

    string trim(const string& str) const {
        size_t start = 0;
        while (start < str.length() &&
               (str[start] == ' ' || str[start] == '\t' ||
                str[start] == '\r' || str[start] == '\n'))
            start++;

        size_t end = str.length();
        while (end > start &&
               (str[end - 1] == ' ' || str[end - 1] == '\t' ||
                str[end - 1] == '\r' || str[end - 1] == '\n'))
            end--;

        return str.substr(start, end - start);
    }

    bool parseInt(const string& str, int& outVal) const {
        string s = trim(str);
        if (s.empty()) return false;
        stringstream ss(s);
        int num = 0;
        char leftover;
        if (!(ss >> num) || (ss >> leftover)) return false;
        outVal = num;
        return true;
    }

    bool parseDouble(const string& str, double& outVal) const {
        string s = trim(str);
        if (s.empty()) return false;
        stringstream ss(s);
        double num = 0.0;
        char leftover;
        if (!(ss >> num) || (ss >> leftover)) return false;
        outVal = num;
        return true;
    }

    int splitLine(const string& line, string fields[]) const {
        stringstream ss(line);
        string token;
        int count = 0;
        while (getline(ss, token, ',')) {
            if (count < MAX_FIELDS) fields[count] = trim(token);
            count++;
        }
        return count;
    }

    ElectricalDevice* createDevice(const string& type, int id, const string& name,
                                   double power, bool on, double setting) const {
        ElectricalDevice* dev = nullptr;

        if (type == "LIGHT")       dev = new Light(id, name, power, (int)setting);
        else if (type == "FAN")    dev = new Fan(id, name, power, (int)setting);
        else if (type == "AC")     dev = new AirConditioner(id, name, power, setting);
        else if (type == "HEATER") dev = new Heater(id, name, power, setting);
        else throw invalid_argument("Unknown device type '" + type + "'.");

        if (on) dev->turnOn();
        return dev;
    }

    void loadDevicesForRoom(Room& room) const {
        ifstream dIn(devicesFile.c_str());
        if (!dIn.is_open()) {
            cout << "[Warning] " << devicesFile << " not found.\n";
            return;
        }

        string line;
        int lineNumber = 0;

        while (getline(dIn, line)) {
            lineNumber++;
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            string f[MAX_FIELDS];
            int count = splitLine(line, f);

            if (count != 8) {
                cout << "[Warning] Skipping malformed line " << lineNumber
                     << " in " << devicesFile << ".\n";
                continue;
            }

            int deviceId = 0, roomId = 0, isOnInt = 0;
            double power = 0.0, setting = 0.0;

            if (f[0].empty() || f[3].empty() ||
                !parseInt(f[1], deviceId) ||
                !parseInt(f[2], roomId)   ||
                !parseDouble(f[4], power) ||
                !parseInt(f[5], isOnInt)  ||
                !parseDouble(f[7], setting) ||
                power < 0.0 || (isOnInt != 0 && isOnInt != 1)) {
                cout << "[Warning] Skipping invalid device data on line "
                     << lineNumber << " in " << devicesFile << ".\n";
                continue;
            }

            if (roomId != room.getRoomId()) continue;

            bool duplicate = false;
            for (int i = 0; i < room.getDeviceCount(); i++) {
                if (room.getDeviceAt(i)->getDeviceId() == deviceId) duplicate = true;
            }
            if (duplicate) {
                cout << "[Warning] Duplicate device ID " << deviceId << " on line "
                     << lineNumber << " in " << devicesFile << " - skipped.\n";
                continue;
            }

            try {
                room.addDevice(createDevice(f[0], deviceId, f[3], power,
                                            isOnInt == 1, setting));
            } catch (const exception& e) {
                cout << "[Warning] Line " << lineNumber << " in " << devicesFile
                     << ": " << e.what() << "\n";
            }
        }
        dIn.close();
    }

    void describeDevice(ElectricalDevice* d, string& type,
                        string& settingName, double& value) const {
        if (Light* l = dynamic_cast<Light*>(d)) {
            type = "LIGHT";  settingName = "brightnessPercent";
            value = l->getbrightness();
        } else if (Fan* f = dynamic_cast<Fan*>(d)) {
            type = "FAN";    settingName = "speedLevel";
            value = f->getspeed();
        } else if (AirConditioner* a = dynamic_cast<AirConditioner*>(d)) {
            type = "AC";     settingName = "targetTemperatureC";
            value = a->gettargettemp();
        } else if (Heater* h = dynamic_cast<Heater*>(d)) {
            type = "HEATER"; settingName = "targetTemperatureC";
            value = h->gettargettemp();
        } else {
            throw runtime_error("Unknown device type.");
        }
    }

    string timestamp() const {
        time_t now = time(nullptr);
        char buf[32];
        strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M", localtime(&now));
        return string(buf);
    }

public:
    DataLogger(const string& bFile = "building.txt",
               const string& dFile = "devices.txt",
               const string& rFile = "simulation_results.txt") {
        buildingFile = bFile;
        devicesFile  = dFile;
        resultsFile  = rFile;
    }

    void saveBuilding(const Building& building) const {
        ofstream bOut(buildingFile.c_str());
        ofstream dOut(devicesFile.c_str());

        if (!bOut.is_open() || !dOut.is_open())
            throw runtime_error("Could not open building or devices file for saving.");

        bOut << "# BUILDING,buildingId,buildingName,electricityRatePerKWh,roomCount\n"
             << "BUILDING," << building.getBuildingId() << ","
             << building.getBuildingName() << ","
             << building.getElectricityRatePerKWh() << ","
             << building.getRoomCount() << "\n\n"
             << "# ROOM,roomId,roomName,currentTemperatureC,minComfortC,maxComfortC,deviceCount\n";

        dOut << "# deviceType,deviceId,roomId,name,powerWatts,isOn,settingName,settingValue\n";

        for (int i = 0; i < building.getRoomCount(); i++) {
            const Room& room = building.getRoomAt(i);

            bOut << "ROOM," << room.getRoomId() << ","
                 << room.getRoomName() << ","
                 << room.getCurrentTemp() << ","
                 << room.getComfortMin() << ","
                 << room.getComfortMax() << ","
                 << room.getDeviceCount() << "\n";

            for (int j = 0; j < room.getDeviceCount(); j++) {
                ElectricalDevice* d = room.getDeviceAt(j);
                if (d == nullptr) continue;

                string type, settingName;
                double value = 0.0;
                describeDevice(d, type, settingName, value);

                dOut << type                  << ","
                     << d->getDeviceId()      << ","
                     << room.getRoomId()      << ","
                     << d->getName()          << ","
                     << d->getPowerRating()   << ","
                     << (d->getIsOn() ? 1 : 0) << ","
                     << settingName           << ","
                     << value                 << "\n";
            }
        }

        bOut.close();
        dOut.close();
    }

    Building loadBuilding() const {
        ifstream bIn(buildingFile.c_str());
        if (!bIn.is_open())
            throw runtime_error("Could not open " + buildingFile);

        string line;
        int lineNumber = 0;

        int buildingId = 0, declaredRooms = 0;
        double rate = 0.0;
        string buildingName;
        bool foundBuilding = false;
        streampos afterBuilding = 0;

        while (getline(bIn, line)) {
            lineNumber++;
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            string f[MAX_FIELDS];
            int count = splitLine(line, f);

            if (f[0] != "BUILDING") continue;

            if (count != 5 || f[2].empty() ||
                !parseInt(f[1], buildingId) ||
                !parseDouble(f[3], rate)    ||
                !parseInt(f[4], declaredRooms) ||
                buildingId <= 0 || rate < 0.0) {
                throw runtime_error("Invalid BUILDING record on line " +
                                    to_string(lineNumber) + " of " + buildingFile);
            }
            buildingName  = f[2];
            foundBuilding = true;
            afterBuilding = bIn.tellg();
            break;
        }

        if (!foundBuilding)
            throw runtime_error("No BUILDING record found in " + buildingFile);

        Building building(buildingId, buildingName, rate);

        bIn.clear();
        bIn.seekg(afterBuilding);

        while (getline(bIn, line)) {
            lineNumber++;
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            string f[MAX_FIELDS];
            int count = splitLine(line, f);

            if (f[0] != "ROOM") {
                cout << "[Warning] Unknown record on line " << lineNumber
                     << " in " << buildingFile << " - skipped.\n";
                continue;
            }

            int roomId = 0, declaredDevices = 0;
            double temp = 0.0, cMin = 0.0, cMax = 0.0;

            if (count != 7 || f[2].empty() ||
                !parseInt(f[1], roomId)       ||
                !parseDouble(f[3], temp)      ||
                !parseDouble(f[4], cMin)      ||
                !parseDouble(f[5], cMax)      ||
                !parseInt(f[6], declaredDevices)) {
                cout << "[Warning] Skipping malformed room on line " << lineNumber
                     << " in " << buildingFile << ".\n";
                continue;
            }

            try {
                Room room(roomId, f[2], temp, cMin, cMax);
                loadDevicesForRoom(room);

                if (room.getDeviceCount() != declaredDevices)
                    cout << "[Warning] Room " << roomId << " declares " << declaredDevices
                         << " devices but " << room.getDeviceCount() << " were loaded.\n";

                building.addRoom(room);
            } catch (const exception& e) {
                cout << "[Warning] Skipping room on line " << lineNumber
                     << " in " << buildingFile << ": " << e.what() << "\n";
            }
        }
        bIn.close();

        if (building.getRoomCount() != declaredRooms)
            cout << "[Warning] Building declares " << declaredRooms << " rooms but "
                 << building.getRoomCount() << " were loaded.\n";

        return building;
    }

    void clearResults() const {
        ofstream out(resultsFile.c_str());
        if (!out.is_open())
            throw runtime_error("Could not open " + resultsFile + " for writing.");
        out << "# scenario,timestamp,roomId,deviceId,powerWatts,energyKWh,cost,roomTemperatureC,isComfortable\n";
        out.close();
    }

    void appendScenario(const Building& building, const string& scenario,
                        double runtimeHours = 1.0) const {
        if (runtimeHours < 0.0)
            throw invalid_argument("Runtime hours cannot be negative.");

        ofstream out(resultsFile.c_str(), ios::app);
        if (!out.is_open())
            throw runtime_error("Could not open " + resultsFile + " for writing.");

        string ts = timestamp();
        for (int i = 0; i < building.getRoomCount(); i++) {
            const Room& room = building.getRoomAt(i);
            for (int j = 0; j < room.getDeviceCount(); j++) {
                const ElectricalDevice* d = room.getDeviceAt(j);
                if (d == nullptr) continue;

                double watts  = d->calculatePower();
                double energy = watts / 1000.0 * runtimeHours;
                double cost   = energy * building.getElectricityRatePerKWh();

                out << scenario << "," << ts << ","
                    << room.getRoomId() << "," << d->getDeviceId() << ","
                    << watts << "," << energy << "," << cost << ","
                    << room.getCurrentTemp() << ","
                    << (room.isComfortable() ? 1 : 0) << "\n";
            }
        }
        out.close();
    }

    void exportSummary(const Building& building, double runtimeHours = 1.0) const {
        ofstream out(resultsFile.c_str(), ios::app);
        if (!out.is_open())
            throw runtime_error("Could not open " + resultsFile + " for writing.");

        double baseline  = building.getBaselinePower();
        double optimized = building.getOptimizedPower();
        double rate      = building.getElectricityRatePerKWh();

        out << "# === Smart Building Energy Optimization Report ===\n"
            << "# Baseline Power (W):  " << baseline  << "\n"
            << "# Optimized Power (W): " << optimized << "\n"
            << "# Power Saved (W):     " << (baseline - optimized) << "\n"
            << "# Baseline Cost:       " << baseline  / 1000.0 * runtimeHours * rate << "\n"
            << "# Optimized Cost:      " << optimized / 1000.0 * runtimeHours * rate << "\n"
            << "# Comfortable Rooms:   " << building.getComfortableRoomCount()
            << " / " << building.getRoomCount() << "\n";
        out.close();
    }
};

#endif