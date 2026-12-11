#include "hospital/wards.h"

namespace hospital {

Bed::Bed() : id_(0), dailyRate_(0.0), occupied_(false), occupantPatientId_(0) {}

Bed::Bed(int id, const std::string& bedType, double dailyRate)
    : id_(id), bedType_(bedType), dailyRate_(dailyRate), occupied_(false), occupantPatientId_(0) {}

int Bed::getId() const { return id_; }
const std::string& Bed::getBedType() const { return bedType_; }
double Bed::getDailyRate() const { return dailyRate_; }
bool Bed::isOccupied() const { return occupied_; }
int Bed::getOccupantPatientId() const { return occupantPatientId_; }

void Bed::occupy(int patientId) {
    occupied_ = true;
    occupantPatientId_ = patientId;
}

int Bed::release() {
    const int previousOccupant = occupantPatientId_;
    occupied_ = false;
    occupantPatientId_ = 0;
    return previousOccupant;
}

std::string Bed::describe() const {
    return "Bed #" + std::to_string(id_) + " (" + bedType_ + ")" +
           (occupied_ ? " occupied" : " free");
}

Room::Room() : id_(0), floorNumber_(0) {}

Room::Room(int id, const std::string& roomNumber, int floorNumber, const std::string& roomClass)
    : id_(id), roomNumber_(roomNumber), floorNumber_(floorNumber), roomClass_(roomClass) {}

int Room::getId() const { return id_; }
const std::string& Room::getRoomNumber() const { return roomNumber_; }
int Room::getFloorNumber() const { return floorNumber_; }
const std::string& Room::getRoomClass() const { return roomClass_; }

void Room::addBed(const Bed& bed) { beds_.push_back(bed); }

std::vector<Bed>& Room::getBeds() { return beds_; }
const std::vector<Bed>& Room::getBeds() const { return beds_; }

int Room::getFreeBedCount() const {
    int freeBeds = 0;
    for (const Bed& bed : beds_) {
        if (!bed.isOccupied()) {
            ++freeBeds;
        }
    }
    return freeBeds;
}

Bed& Room::occupyFreeBed(int patientId) {
    for (Bed& bed : beds_) {
        if (!bed.isOccupied()) {
            bed.occupy(patientId);
            return bed;
        }
    }
    throw BedNotAvailableException("No free bed in room " + roomNumber_);
}

bool Room::hasFreeBed() const { return getFreeBedCount() > 0; }

double Room::getMinimumDailyRate() const {
    if (beds_.empty()) {
        return 0.0;
    }
    double minimum = beds_[0].getDailyRate();
    for (const Bed& bed : beds_) {
        if (bed.getDailyRate() < minimum) {
            minimum = bed.getDailyRate();
        }
    }
    return minimum;
}

std::string Room::describe() const {
    return "Room " + roomNumber_ + " (floor " + std::to_string(floorNumber_) + ")";
}

Ward::Ward() : id_(0), floorNumber_(0), maxRooms_(0) {}

Ward::Ward(int id, const std::string& name, int floorNumber, int maxRooms)
    : id_(id), name_(name), floorNumber_(floorNumber), maxRooms_(maxRooms) {}

int Ward::getId() const { return id_; }
const std::string& Ward::getName() const { return name_; }
int Ward::getFloorNumber() const { return floorNumber_; }
int Ward::getMaxRooms() const { return maxRooms_; }

void Ward::addRoom(const Room& room) {
    if (static_cast<int>(rooms_.size()) >= maxRooms_) {
        throw WardFullException("Ward " + name_ + " cannot hold more than " +
                                std::to_string(maxRooms_) + " rooms");
    }
    rooms_.push_back(room);
}

std::vector<Room>& Ward::getRooms() { return rooms_; }
const std::vector<Room>& Ward::getRooms() const { return rooms_; }

int Ward::getTotalBedCount() const {
    int total = 0;
    for (const Room& room : rooms_) {
        total += static_cast<int>(room.getBeds().size());
    }
    return total;
}

int Ward::getOccupiedBedCount() const {
    int occupied = 0;
    for (const Room& room : rooms_) {
        for (const Bed& bed : room.getBeds()) {
            if (bed.isOccupied()) {
                ++occupied;
            }
        }
    }
    return occupied;
}

double Ward::getOccupancyPercent() const {
    const int total = getTotalBedCount();
    if (total == 0) {
        return 0.0;
    }
    return 100.0 * getOccupiedBedCount() / total;
}

std::string Ward::describe() const {
    return "Ward #" + std::to_string(id_) + ": " + name_;
}

WardManager::WardManager() = default;

void WardManager::registerWard(const Ward& ward) { wards_.push_back(ward); }

const std::vector<Ward>& WardManager::getWards() const { return wards_; }

int WardManager::admitPatient(int patientId) {
    for (Ward& ward : wards_) {
        for (Room& room : ward.getRooms()) {
            if (room.hasFreeBed()) {
                return room.occupyFreeBed(patientId).getId();
            }
        }
    }
    throw WardFullException("All wards of the hospital are full");
}

bool WardManager::dischargePatient(int patientId) {
    for (Ward& ward : wards_) {
        for (Room& room : ward.getRooms()) {
            for (Bed& bed : room.getBeds()) {
                if (bed.isOccupied() && bed.getOccupantPatientId() == patientId) {
                    bed.release();
                    return true;
                }
            }
        }
    }
    return false;
}

int WardManager::getWardCount() const { return static_cast<int>(wards_.size()); }

double WardManager::getAverageOccupancyPercent() const {
    if (wards_.empty()) {
        return 0.0;
    }
    double sum = 0.0;
    for (const Ward& ward : wards_) {
        sum += ward.getOccupancyPercent();
    }
    return sum / static_cast<int>(wards_.size());
}

}  // namespace hospital
