#pragma once
#include <string>
#include <vector>

#include "hospital/exceptions.h"

namespace hospital {

class MedicalDevice {
public:
    enum class Condition { Operational, NeedsCalibration, Broken };

    MedicalDevice();
    MedicalDevice(int id, const std::string& name, const std::string& serialNumber,
                  const std::string& locationRoom, int maintenanceIntervalDays);

    int getId() const;
    const std::string& getName() const;
    const std::string& getSerialNumber() const;
    const std::string& getLocationRoom() const;
    Condition getCondition() const;
    int getMaintenanceIntervalDays() const;

    void setCondition(Condition condition);
    void moveToRoom(const std::string& room);
    bool isUsable() const;
    // Days since the last maintenance exceed the interval.
    bool isMaintenanceOverdue(int daysSinceLastMaintenance) const;
    static std::string conditionToString(Condition condition);
    std::string describe() const;

private:
    int id_;
    std::string name_;
    std::string serialNumber_;
    std::string locationRoom_;
    Condition condition_;
    int maintenanceIntervalDays_;
};

class MaintenanceRecord {
public:
    MaintenanceRecord();
    MaintenanceRecord(int id, int deviceId, const std::string& date,
                      const std::string& description, const std::string& technicianName,
                      double cost);

    int getId() const;
    int getDeviceId() const;
    const std::string& getDate() const;
    const std::string& getDescription() const;
    const std::string& getTechnicianName() const;
    double getCost() const;

    // True when the record describes a repair rather than routine service.
    bool isRepair() const;
    std::string describe() const;

private:
    int id_;
    int deviceId_;
    std::string date_;
    std::string description_;
    std::string technicianName_;
    double cost_;
};

class EquipmentManager {
public:
    EquipmentManager();

    void registerDevice(const MedicalDevice& device);
    std::vector<MedicalDevice>& getDevices();
    const std::vector<MedicalDevice>& getDevices() const;
    const MedicalDevice* findDevice(int deviceId) const;
    // Adds a maintenance record; returns true when the device became operational afterwards.
    bool addMaintenanceRecord(const MaintenanceRecord& record, bool repaired);
    int getOperationalDeviceCount() const;
    double getTotalMaintenanceCost() const;
    int getMaintenanceRecordCount() const;
    // Marks every device needing calibration as operational (calibration action).
    int calibrateAllDevices();

private:
    std::vector<MedicalDevice> devices_;
    std::vector<MaintenanceRecord> records_;
    int nextRecordId_;
};

}  // namespace hospital
