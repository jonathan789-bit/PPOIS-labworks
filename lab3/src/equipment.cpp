#include "hospital/equipment.h"

namespace hospital {

MedicalDevice::MedicalDevice()
    : id_(0), condition_(Condition::Operational), maintenanceIntervalDays_(0) {}

MedicalDevice::MedicalDevice(int id, const std::string& name, const std::string& serialNumber,
                             const std::string& locationRoom, int maintenanceIntervalDays)
    : id_(id), name_(name), serialNumber_(serialNumber), locationRoom_(locationRoom),
      condition_(Condition::Operational), maintenanceIntervalDays_(maintenanceIntervalDays) {}

int MedicalDevice::getId() const { return id_; }
const std::string& MedicalDevice::getName() const { return name_; }
const std::string& MedicalDevice::getSerialNumber() const { return serialNumber_; }
const std::string& MedicalDevice::getLocationRoom() const { return locationRoom_; }
MedicalDevice::Condition MedicalDevice::getCondition() const { return condition_; }
int MedicalDevice::getMaintenanceIntervalDays() const { return maintenanceIntervalDays_; }

void MedicalDevice::setCondition(Condition condition) { condition_ = condition; }
void MedicalDevice::moveToRoom(const std::string& room) { locationRoom_ = room; }

bool MedicalDevice::isUsable() const { return condition_ != Condition::Broken; }

bool MedicalDevice::isMaintenanceOverdue(int daysSinceLastMaintenance) const {
    return daysSinceLastMaintenance > maintenanceIntervalDays_;
}

std::string MedicalDevice::conditionToString(Condition condition) {
    switch (condition) {
        case Condition::Operational:
            return "operational";
        case Condition::NeedsCalibration:
            return "needs calibration";
        case Condition::Broken:
            return "broken";
    }
    return "unknown";
}

std::string MedicalDevice::describe() const {
    return "Device #" + std::to_string(id_) + ": " + name_ + " [" + conditionToString(condition_) +
           "]";
}

MaintenanceRecord::MaintenanceRecord() : id_(0), deviceId_(0), cost_(0.0) {}

MaintenanceRecord::MaintenanceRecord(int id, int deviceId, const std::string& date,
                                     const std::string& description,
                                     const std::string& technicianName, double cost)
    : id_(id), deviceId_(deviceId), date_(date), description_(description),
      technicianName_(technicianName), cost_(cost) {}

int MaintenanceRecord::getId() const { return id_; }
int MaintenanceRecord::getDeviceId() const { return deviceId_; }
const std::string& MaintenanceRecord::getDate() const { return date_; }
const std::string& MaintenanceRecord::getDescription() const { return description_; }
const std::string& MaintenanceRecord::getTechnicianName() const { return technicianName_; }
double MaintenanceRecord::getCost() const { return cost_; }

bool MaintenanceRecord::isRepair() const {
    return description_.find("repair") != std::string::npos;
}

std::string MaintenanceRecord::describe() const {
    return "Maintenance #" + std::to_string(id_) + " on device " + std::to_string(deviceId_);
}

EquipmentManager::EquipmentManager() : nextRecordId_(1) {}

void EquipmentManager::registerDevice(const MedicalDevice& device) { devices_.push_back(device); }

std::vector<MedicalDevice>& EquipmentManager::getDevices() { return devices_; }

const std::vector<MedicalDevice>& EquipmentManager::getDevices() const { return devices_; }

const MedicalDevice* EquipmentManager::findDevice(int deviceId) const {
    for (const MedicalDevice& device : devices_) {
        if (device.getId() == deviceId) {
            return &device;
        }
    }
    return nullptr;
}

bool EquipmentManager::addMaintenanceRecord(const MaintenanceRecord& record, bool repaired) {
    MedicalDevice* targetDevice = nullptr;
    for (MedicalDevice& device : devices_) {
        if (device.getId() == record.getDeviceId()) {
            targetDevice = &device;
        }
    }
    if (targetDevice == nullptr) {
        // Reject before storing so a failed record is not counted anywhere.
        throw EquipmentUnavailableException("Unknown device " + std::to_string(record.getDeviceId()));
    }
    const MaintenanceRecord storedRecord(record.getId(), record.getDeviceId(), record.getDate(),
                                         record.getDescription(), record.getTechnicianName(),
                                         record.getCost());
    records_.push_back(storedRecord);
    if (repaired) {
        targetDevice->setCondition(MedicalDevice::Condition::Operational);
        return true;
    }
    return false;
}

int EquipmentManager::getOperationalDeviceCount() const {
    int operational = 0;
    for (const MedicalDevice& device : devices_) {
        if (device.isUsable()) {
            ++operational;
        }
    }
    return operational;
}

double EquipmentManager::getTotalMaintenanceCost() const {
    double total = 0.0;
    for (const MaintenanceRecord& record : records_) {
        total += record.getCost();
    }
    return total;
}

int EquipmentManager::getMaintenanceRecordCount() const {
    return static_cast<int>(records_.size());
}

int EquipmentManager::calibrateAllDevices() {
    int calibrated = 0;
    for (MedicalDevice& device : devices_) {
        if (device.getCondition() == MedicalDevice::Condition::NeedsCalibration) {
            device.setCondition(MedicalDevice::Condition::Operational);
            ++calibrated;
        }
    }
    return calibrated;
}

}  // namespace hospital
