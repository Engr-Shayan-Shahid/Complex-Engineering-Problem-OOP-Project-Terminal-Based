#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <cmath>
#include "DataLogger.h"

using namespace std;

struct InputClosed {};

class App {
private:
    Building* building;
    Building* snapshot;
    double runtimeHours;
    string buildingFile;
    string devicesFile;
    string resultsFile;

    App(const App&);
    App& operator=(const App&);

    static string trimText(const string& s) {
        size_t start = 0;
        while (start < s.length() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n'))
            start++;
        size_t end = s.length();
        while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n'))
            end--;
        return s.substr(start, end - start);
    }

    static string readLine(const string& prompt) {
        cout << prompt;
        string s;
        if (!getline(cin, s)) throw InputClosed();
        return trimText(s);
    }

    static string readLineDefault(const string& prompt, const string& def) {
        string s = readLine(prompt + " [" + def + "]: ");
        return s.empty() ? def : s;
    }

    static int readInt(const string& prompt, int minV, int maxV) {
        while (true) {
            string s = readLine(prompt);
            stringstream ss(s);
            int num = 0;
            char extra;
            if (!s.empty() && (ss >> num) && !(ss >> extra) && num >= minV && num <= maxV)
                return num;
            cout << "[Invalid] Enter a whole number between " << minV << " and " << maxV << ".\n";
        }
    }

    static double readDouble(const string& prompt, double minV, double maxV) {
        while (true) {
            string s = readLine(prompt);
            stringstream ss(s);
            double num = 0.0;
            char extra;
            if (!s.empty() && (ss >> num) && !(ss >> extra) && num >= minV && num <= maxV)
                return num;
            cout << "[Invalid] Enter a number between " << minV << " and " << maxV << ".\n";
        }
    }

    static string readName(const string& prompt) {
        while (true) {
            string s = readLine(prompt);
            if (s.empty()) {
                cout << "[Invalid] Name cannot be empty.\n";
            } else if (s.find(',') != string::npos || s.find('#') != string::npos) {
                cout << "[Invalid] Name cannot contain ',' or '#'.\n";
            } else {
                return s;
            }
        }
    }

    static bool readYesNo(const string& prompt) {
        while (true) {
            string s = readLine(prompt + " (y/n): ");
            if (s == "y" || s == "Y" || s == "yes" || s == "YES") return true;
            if (s == "n" || s == "N" || s == "no" || s == "NO") return false;
            cout << "[Invalid] Enter y or n.\n";
        }
    }

    static string bar(double value, double maxValue, int width = 40) {
        if (maxValue <= 0.0 || value <= 0.0) return "";
        int n = (int)(value / maxValue * width + 0.5);
        if (n < 1) n = 1;
        if (n > width) n = width;
        return string(n, '#');
    }

    void requireBuilding() const {
        if (building == nullptr)
            throw runtime_error("No building loaded. Use option 1 or 2 first.");
    }

    void clearSnapshot(bool announce) {
        if (snapshot != nullptr) {
            delete snapshot;
            snapshot = nullptr;
            if (announce)
                cout << "[Note] Previous optimization comparison cleared because the building was modified.\n";
        }
    }

    int findRoomIndex(int roomId) const {
        for (int i = 0; i < building->getRoomCount(); i++) {
            if (building->getRoomAt(i).getRoomId() == roomId) return i;
        }
        return -1;
    }

    bool deviceIdExists(int id) const {
        for (int i = 0; i < building->getRoomCount(); i++) {
            const Room& room = building->getRoomAt(i);
            for (int j = 0; j < room.getDeviceCount(); j++) {
                if (room.getDeviceAt(j)->getDeviceId() == id) return true;
            }
        }
        return false;
    }

    int chooseRoom() const {
        if (building->getRoomCount() == 0)
            throw runtime_error("Building has no rooms. Add a room first.");
        cout << "\nRooms:\n";
        for (int i = 0; i < building->getRoomCount(); i++) {
            const Room& r = building->getRoomAt(i);
            cout << "  " << r.getRoomId() << " - " << r.getRoomName() << " (" << r.getDeviceCount() << " devices)\n";
        }
        int id = readInt("Room ID (0 to cancel): ", 0, 999999);
        if (id == 0) return -1;
        int idx = findRoomIndex(id);
        if (idx < 0) cout << "[Error] Room " << id << " not found.\n";
        return idx;
    }

    ElectricalDevice* chooseDevice(Room& room) const {
        if (room.getDeviceCount() == 0) {
            cout << "[Note] This room has no devices.\n";
            return nullptr;
        }
        cout << "\nDevices in " << room.getRoomName() << ":\n";
        for (int i = 0; i < room.getDeviceCount(); i++) {
            cout << "  ";
            room.getDeviceAt(i)->display();
        }
        int id = readInt("Device ID (0 to cancel): ", 0, 999999);
        if (id == 0) return nullptr;
        for (int i = 0; i < room.getDeviceCount(); i++) {
            if (room.getDeviceAt(i)->getDeviceId() == id) return room.getDeviceAt(i);
        }
        cout << "[Error] Device " << id << " not found in this room.\n";
        return nullptr;
    }

    void createDeviceInRoom(Room& room) {
        cout << "\nDevice types:\n  1 - Light\n  2 - Fan\n  3 - Air Conditioner\n  4 - Heater\n";
        int type = readInt("Type (1-4): ", 1, 4);

        int id = 0;
        while (true) {
            id = readInt("Device ID: ", 1, 999999);
            if (!deviceIdExists(id)) break;
            cout << "[Invalid] Device ID " << id << " is already used.\n";
        }

        string name = readName("Device name: ");
        double power = readDouble("Power rating (W): ", 0.001, 1000000.0);

        ElectricalDevice* dev = nullptr;
        if (type == 1) {
            int b = readInt("Brightness (0-100 %): ", 0, 100);
            dev = new Light(id, name, power, b);
        } else if (type == 2) {
            int s = readInt("Speed level (1-3): ", 1, 3);
            dev = new Fan(id, name, power, s);
        } else if (type == 3) {
            double t = readDouble("Target temperature (16-30 C): ", 16.0, 30.0);
            dev = new AirConditioner(id, name, power, t);
        } else {
            double t = readDouble("Target temperature (15-35 C): ", 15.0, 35.0);
            dev = new Heater(id, name, power, t);
        }

        if (readYesNo("Switch it on now?")) dev->turnOn();

        room.addDevice(dev);
        clearSnapshot(true);
        cout << "[OK] Added: ";
        dev->display();
    }

    void printMenu() const {
        cout << "\n==============================================\n";
        cout << "   SMART BUILDING ENERGY MANAGEMENT SYSTEM\n";
        cout << "==============================================\n";
        if (building != nullptr) {
            cout << " Building: " << building->getBuildingName() << " | Rooms: " << building->getRoomCount()
                 << " | Runtime: " << runtimeHours << " h" << (snapshot != nullptr ? " | OPTIMIZED" : "") << "\n";
        } else {
            cout << " No building loaded\n";
        }
        cout << "----------------------------------------------\n";
        cout << "  1  Load building from files\n";
        cout << "  2  Create new building\n";
        cout << "  3  Add room\n";
        cout << "  4  Add device to a room\n";
        cout << "  5  Remove device from a room\n";
        cout << "  6  Switch device on / off\n";
        cout << "  7  Adjust device settings\n";
        cout << "  8  Update room temperature / comfort range\n";
        cout << "  9  View building details\n";
        cout << " 10  Energy dashboard\n";
        cout << " 11  Run optimization\n";
        cout << " 12  Compare baseline vs optimized\n";
        cout << " 13  Reset to baseline (undo optimization)\n";
        cout << " 14  Set simulation runtime (hours)\n";
        cout << " 15  Save building to files\n";
        cout << " 16  Export results\n";
        cout << "  0  Exit\n";
        cout << "----------------------------------------------\n";
    }

    void loadFromFiles() {
        string bf = readLineDefault("Building file", buildingFile);
        string df = readLineDefault("Devices file", devicesFile);
        DataLogger logger(bf, df, resultsFile);
        Building loaded = logger.loadBuilding();
        Building* fresh = new Building(loaded);
        clearSnapshot(false);
        delete building;
        building = fresh;
        buildingFile = bf;
        devicesFile = df;

        int devices = 0;
        for (int i = 0; i < building->getRoomCount(); i++) devices += building->getRoomAt(i).getDeviceCount();
        cout << "[OK] Loaded '" << building->getBuildingName() << "': " << building->getRoomCount()
             << " rooms, " << devices << " devices.\n";
    }

    void createBuilding() {
        if (building != nullptr && !readYesNo("This replaces the current building. Continue?")) return;
        int id = readInt("Building ID: ", 1, 999999);
        string name = readName("Building name: ");
        double rate = readDouble("Electricity rate per kWh: ", 0.0, 1000000.0);
        Building* fresh = new Building(id, name, rate);
        clearSnapshot(false);
        delete building;
        building = fresh;
        cout << "[OK] Building '" << name << "' created. Add rooms next (option 3).\n";
    }

    void addRoom() {
        requireBuilding();
        int id = 0;
        while (true) {
            id = readInt("Room ID: ", 1, 999999);
            if (findRoomIndex(id) < 0) break;
            cout << "[Invalid] Room ID " << id << " is already used.\n";
        }
        string name = readName("Room name: ");
        double temp = readDouble("Current temperature (C): ", -50.0, 80.0);
        double minC = readDouble("Comfort minimum (C): ", -50.0, 80.0);
        double maxC = readDouble("Comfort maximum (C): ", minC, 80.0);

        Room room(id, name, temp, minC, maxC);
        building->addRoom(room);
        clearSnapshot(true);
        cout << "[OK] Room '" << name << "' added.\n";

        int idx = building->getRoomCount() - 1;
        while (readYesNo("Add a device to this room now?")) {
            createDeviceInRoom(building->getRoomAt(idx));
        }
    }

    void addDevice() {
        requireBuilding();
        int idx = chooseRoom();
        if (idx < 0) return;
        createDeviceInRoom(building->getRoomAt(idx));
    }

    void removeDevice() {
        requireBuilding();
        int idx = chooseRoom();
        if (idx < 0) return;
        Room& room = building->getRoomAt(idx);
        ElectricalDevice* d = chooseDevice(room);
        if (d == nullptr) return;
        int id = d->getDeviceId();
        if (room.removeDeviceById(id)) {
            clearSnapshot(true);
            cout << "[OK] Device " << id << " removed.\n";
        }
    }

    void toggleDevice() {
        requireBuilding();
        int idx = chooseRoom();
        if (idx < 0) return;
        ElectricalDevice* d = chooseDevice(building->getRoomAt(idx));
        if (d == nullptr) return;
        int choice = readInt("1 = switch ON, 2 = switch OFF: ", 1, 2);
        if (choice == 1) d->turnOn(); else d->turnOff();
        clearSnapshot(true);
        cout << "[OK] ";
        d->display();
    }

    void adjustSettings() {
        requireBuilding();
        int idx = chooseRoom();
        if (idx < 0) return;
        ElectricalDevice* d = chooseDevice(building->getRoomAt(idx));
        if (d == nullptr) return;

        if (Light* l = dynamic_cast<Light*>(d)) {
            l->setbrightness(readInt("New brightness (0-100 %): ", 0, 100));
        } else if (Fan* f = dynamic_cast<Fan*>(d)) {
            f->setspeed(readInt("New speed level (1-3): ", 1, 3));
        } else if (AirConditioner* a = dynamic_cast<AirConditioner*>(d)) {
            a->settargettemp(readDouble("New target temperature (16-30 C): ", 16.0, 30.0));
        } else if (Heater* h = dynamic_cast<Heater*>(d)) {
            h->settargettemp(readDouble("New target temperature (15-35 C): ", 15.0, 35.0));
        }
        clearSnapshot(true);
        cout << "[OK] ";
        d->display();
    }

    void editRoom() {
        requireBuilding();
        int idx = chooseRoom();
        if (idx < 0) return;
        Room& room = building->getRoomAt(idx);
        cout << "  1 - Update current temperature\n  2 - Update comfort range\n";
        int choice = readInt("Choice (1-2): ", 1, 2);
        if (choice == 1) {
            room.setCurrentTemp(readDouble("New temperature (C): ", -50.0, 80.0));
        } else {
            double minC = readDouble("Comfort minimum (C): ", -50.0, 80.0);
            double maxC = readDouble("Comfort maximum (C): ", minC, 80.0);
            room.setComfortRange(minC, maxC);
        }
        clearSnapshot(true);
        cout << "[OK] " << room.getRoomName() << ": " << room.getCurrentTemp() << " C, comfort "
             << room.getComfortMin() << "-" << room.getComfortMax() << " C, "
             << (room.isComfortable() ? "comfortable" : "OUTSIDE comfort range") << ".\n";
    }

    void showDetails() const {
        requireBuilding();
        cout << "\nBuilding " << building->getBuildingId() << ": " << building->getBuildingName()
             << " | Rate: " << building->getElectricityRatePerKWh() << " per kWh\n";
        if (building->getRoomCount() == 0) {
            cout << "  (no rooms)\n";
            return;
        }
        for (int i = 0; i < building->getRoomCount(); i++) {
            const Room& r = building->getRoomAt(i);
            cout << "\n[Room " << r.getRoomId() << "] " << r.getRoomName() << " | Temp: " << r.getCurrentTemp()
                 << " C | Comfort: " << r.getComfortMin() << "-" << r.getComfortMax() << " C | "
                 << (r.isComfortable() ? "Comfortable" : "OUTSIDE comfort range") << "\n";
            if (r.getDeviceCount() == 0) cout << "   (no devices)\n";
            for (int j = 0; j < r.getDeviceCount(); j++) {
                cout << "   ";
                r.getDeviceAt(j)->display();
            }
            cout << "   Room power: " << fixed << setprecision(1) << r.getTotalPowerWatts() << " W\n";
            cout << defaultfloat << setprecision(6);
        }
    }

    void hourlyChart() const {
        int hours = (int)ceil(runtimeHours);
        if (hours > 24) hours = 24;
        double currentKW = building->getTotalPowerKW();
        double baseKW = (snapshot != nullptr) ? snapshot->getTotalPowerKW() : currentKW;
        double maxKW = (baseKW > currentKW) ? baseKW : currentKW;

        cout << "\nHourly energy consumption (kWh)\n";
        for (int h = 1; h <= hours; h++) {
            double frac = runtimeHours - (h - 1);
            if (frac > 1.0) frac = 1.0;
            cout << "  Hour " << setw(2) << setfill('0') << h << setfill(' ') << " ";
            if (snapshot != nullptr) {
                cout << "Baseline  " << left << setw(40) << bar(baseKW, maxKW) << right
                     << " " << fixed << setprecision(3) << baseKW * frac << "\n";
                cout << "          Optimized " << left << setw(40) << bar(currentKW, maxKW) << right
                     << " " << currentKW * frac << "\n";
            } else {
                cout << "Current   " << left << setw(40) << bar(currentKW, maxKW) << right
                     << " " << fixed << setprecision(3) << currentKW * frac << "\n";
            }
        }
    }

    void dashboard() const {
        requireBuilding();
        double watts = building->getTotalPowerWatts();
        double energy = building->calculateEnergyKWh(runtimeHours);
        double cost = building->calculateCost(runtimeHours);

        double tempSum = 0.0;
        for (int i = 0; i < building->getRoomCount(); i++) tempSum += building->getRoomAt(i).getCurrentTemp();

        cout << "\n================= ENERGY DASHBOARD =================\n";
        cout << " Building            : " << building->getBuildingName()
             << (snapshot != nullptr ? " (optimized)" : "") << "\n";
        cout << fixed << setprecision(2);
        cout << " Total power         : " << watts << " W\n";
        cout << setprecision(3);
        cout << " Total energy        : " << energy << " kWh (over " << setprecision(1) << runtimeHours << " h)\n";
        cout << setprecision(2);
        cout << " Estimated cost      : " << cost << " (rate " << building->getElectricityRatePerKWh() << " per kWh)\n";
        if (building->getRoomCount() > 0)
            cout << " Average room temp   : " << tempSum / building->getRoomCount() << " C\n";
        else
            cout << " Average room temp   : N/A\n";
        cout << " Rooms in comfort    : " << building->getComfortableRoomCount() << " / " << building->getRoomCount() << "\n";

        for (int i = 0; i < building->getRoomCount(); i++) {
            const Room& r = building->getRoomAt(i);
            if (!r.isComfortable())
                cout << "   ! " << r.getRoomName() << " is outside its comfort range (" << r.getCurrentTemp() << " C, allowed "
                     << r.getComfortMin() << "-" << r.getComfortMax() << " C)\n";
        }

        double maxRoom = 0.0;
        for (int i = 0; i < building->getRoomCount(); i++) {
            double p = building->getRoomAt(i).getTotalPowerWatts();
            if (p > maxRoom) maxRoom = p;
        }
        cout << "\nPower by room (W)\n";
        for (int i = 0; i < building->getRoomCount(); i++) {
            const Room& r = building->getRoomAt(i);
            cout << "  " << left << setw(18) << r.getRoomName() << right << " "
                 << left << setw(40) << bar(r.getTotalPowerWatts(), maxRoom) << right << " "
                 << setprecision(1) << r.getTotalPowerWatts() << "\n";
        }

        hourlyChart();
        cout << "====================================================\n";
    }

    void optimize() {
        requireBuilding();
        if (building->getRoomCount() == 0) throw runtime_error("Building has no rooms to optimize.");
        if (snapshot != nullptr) {
            cout << "[Note] Already optimized. Use option 13 to reset to baseline first.\n";
            return;
        }
        snapshot = new Building(*building);
        try {
            building->runOptimization(runtimeHours);
        } catch (...) {
            delete snapshot;
            snapshot = nullptr;
            throw;
        }
        cout << "\n[OK] Lights and fans were set to energy-saving levels. AC and heaters are manual and unchanged.\n";
        cout << "     Use option 12 for the full comparison.\n";
    }

    void compare() const {
        requireBuilding();
        if (snapshot == nullptr) {
            cout << "[Note] Run the optimization first (option 11).\n";
            return;
        }
        double baseW = snapshot->getTotalPowerWatts();
        double optW = building->getTotalPowerWatts();
        double rate = building->getElectricityRatePerKWh();
        double baseE = baseW / 1000.0 * runtimeHours;
        double optE = optW / 1000.0 * runtimeHours;
        double pct = (baseW > 0.0) ? (baseW - optW) / baseW * 100.0 : 0.0;

        cout << "\n============ BASELINE vs OPTIMIZED ============\n";
        cout << fixed << setprecision(2);
        cout << left << setw(18) << " " << setw(14) << "Baseline" << setw(14) << "Optimized" << "Saved\n";
        cout << left << setw(18) << "Power (W)" << setw(14) << baseW << setw(14) << optW << (baseW - optW) << "\n";
        cout << left << setw(18) << "Energy (kWh)" << setw(14) << baseE << setw(14) << optE << (baseE - optE) << "\n";
        cout << left << setw(18) << "Cost" << setw(14) << baseE * rate << setw(14) << optE * rate << (baseE - optE) * rate << "\n";
        cout << right << "Reduction: " << pct << " %\n";

        double maxW = (baseW > optW) ? baseW : optW;
        cout << "\n  Baseline  " << left << setw(40) << bar(baseW, maxW) << right << " " << baseW << " W\n";
        cout << "  Optimized " << left << setw(40) << bar(optW, maxW) << right << " " << optW << " W\n";

        cout << "\nPer room (W)\n";
        for (int i = 0; i < building->getRoomCount() && i < snapshot->getRoomCount(); i++) {
            cout << "  " << left << setw(18) << building->getRoomAt(i).getRoomName() << right
                 << setw(10) << snapshot->getRoomAt(i).getTotalPowerWatts() << " -> "
                 << setw(10) << building->getRoomAt(i).getTotalPowerWatts() << "\n";
        }

        cout << "\nDevices changed by the optimization\n";
        bool any = false;
        for (int i = 0; i < building->getRoomCount() && i < snapshot->getRoomCount(); i++) {
            const Room& after = building->getRoomAt(i);
            const Room& before = snapshot->getRoomAt(i);
            for (int j = 0; j < after.getDeviceCount() && j < before.getDeviceCount(); j++) {
                double pb = before.getDeviceAt(j)->calculatePower();
                double pa = after.getDeviceAt(j)->calculatePower();
                if (fabs(pb - pa) > 1e-9) {
                    cout << "  " << after.getRoomName() << " / " << after.getDeviceAt(j)->getName() << ": "
                         << pb << " W -> " << pa << " W\n";
                    any = true;
                }
            }
        }
        if (!any) cout << "  (none)\n";
        cout << "===============================================\n";
    }

    void resetBaseline() {
        requireBuilding();
        if (snapshot == nullptr) {
            cout << "[Note] Nothing to reset.\n";
            return;
        }
        *building = *snapshot;
        delete snapshot;
        snapshot = nullptr;
        cout << "[OK] Building restored to its baseline settings.\n";
    }

    void setRuntime() {
        runtimeHours = readDouble("Simulation runtime in hours (0.1 - 24): ", 0.1, 24.0);
        cout << "[OK] Runtime set to " << runtimeHours << " h.\n";
    }

    void saveFiles() {
        requireBuilding();
        string bf = readLineDefault("Building file", buildingFile);
        string df = readLineDefault("Devices file", devicesFile);
        DataLogger logger(bf, df, resultsFile);
        logger.saveBuilding(*building);
        buildingFile = bf;
        devicesFile = df;
        cout << "[OK] Saved to " << bf << " and " << df << (snapshot != nullptr ? " (current optimized settings)" : "") << ".\n";
    }

    void exportResults() {
        requireBuilding();
        string rf = readLineDefault("Results file", resultsFile);
        DataLogger logger(buildingFile, devicesFile, rf);
        logger.clearResults();
        if (snapshot != nullptr) {
            logger.appendScenario(*snapshot, "BASELINE", runtimeHours);
            logger.appendScenario(*building, "OPTIMIZED", runtimeHours);
            logger.exportSummary(*building, runtimeHours);
        } else {
            logger.appendScenario(*building, "CURRENT", runtimeHours);
        }
        resultsFile = rf;
        cout << "[OK] Results exported to " << rf << ".\n";
    }

public:
    App()
        : building(nullptr),
          snapshot(nullptr),
          runtimeHours(1.0),
          buildingFile("building.txt"),
          devicesFile("devices.txt"),
          resultsFile("simulation_results.txt") {
    }

    ~App() {
        delete snapshot;
        delete building;
    }

    void run() {
        while (true) {
            try {
                cout << defaultfloat << setprecision(6);
                printMenu();
                int choice = readInt("Choose an option: ", 0, 16);
                if (choice == 0) {
                    cout << "Goodbye.\n";
                    return;
                }
                switch (choice) {
                    case 1: loadFromFiles(); break;
                    case 2: createBuilding(); break;
                    case 3: addRoom(); break;
                    case 4: addDevice(); break;
                    case 5: removeDevice(); break;
                    case 6: toggleDevice(); break;
                    case 7: adjustSettings(); break;
                    case 8: editRoom(); break;
                    case 9: showDetails(); break;
                    case 10: dashboard(); break;
                    case 11: optimize(); break;
                    case 12: compare(); break;
                    case 13: resetBaseline(); break;
                    case 14: setRuntime(); break;
                    case 15: saveFiles(); break;
                    case 16: exportResults(); break;
                }
            } catch (const InputClosed&) {
                cout << "\nInput closed. Exiting.\n";
                return;
            } catch (const exception& e) {
                cout << "[Error] " << e.what() << "\n";
            }
        }
    }
};

int main() {
    App app;
    app.run();
    return 0;
}