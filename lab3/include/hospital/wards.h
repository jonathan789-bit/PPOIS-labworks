#pragma once
#include <string>
#include <vector>

#include "hospital/exceptions.h"

namespace hospital {

class Bed {
public:
    Bed();
    Bed(int id, const std::string& bedType, double dailyRate);

    int getId() const;
    const std::string& getBedType() const;
    double getDailyRate() const;
    bool isOccupied() const;

    void occupy(int patientId);
    // Frees the bed; returns the id of the patient who occupied it (0 when it was free).
    int release();
    int getOccupantPatientId() const;
    std::string describe() const;

private:
    int id_;
    std::string bedType_;
    double dailyRate_;
    bool occupied_;
    int occupantPatientId_;
};

class Room {
public:
    Room();
    Room(int id, const std::string& roomNumber, int floorNumber, const std::string& roomClass);

    int getId() const;
    const std::string& getRoomNumber() const;
    int getFloorNumber() const;
    const std::string& getRoomClass() const;

    void addBed(const Bed& bed);
    std::vector<Bed>& getBeds();
    const std::vector<Bed>& getBeds() const;
    int getFreeBedCount() const;
    // Occupies a free bed for the patient; throws BedNotAvailableException when full.
    Bed& occupyFreeBed(int patientId);
    bool hasFreeBed() const;
    double getMinimumDailyRate() const;
    std::string describe() const;

private:
    int id_;
    std::string roomNumber_;
    int floorNumber_;
    std::string roomClass_;
    std::vector<Bed> beds_;
};

class Ward {
public:
    Ward();
    Ward(int id, const std::string& name, int floorNumber, int maxRooms);

    int getId() const;
    const std::string& getName() const;
    int getFloorNumber() const;
    int getMaxRooms() const;

    // Adds a room; throws WardFullException when the ward already holds maxRooms rooms.
    void addRoom(const Room& room);
    std::vector<Room>& getRooms();
    const std::vector<Room>& getRooms() const;
    int getTotalBedCount() const;
    int getOccupiedBedCount() const;
    // Percentage of occupied beds across all rooms of the ward.
    double getOccupancyPercent() const;
    std::string describe() const;

private:
    int id_;
    std::string name_;
    int floorNumber_;
    int maxRooms_;
    std::vector<Room> rooms_;
};

class WardManager {
public:
    WardManager();

    void registerWard(const Ward& ward);
    const std::vector<Ward>& getWards() const;
    // Admits the patient into the first ward with a free bed; returns the bed id.
    // Throws WardFullException when no bed exists in any ward.
    int admitPatient(int patientId);
    // Discharges the patient from any bed they occupy; returns true when found.
    bool dischargePatient(int patientId);
    int getWardCount() const;
    double getAverageOccupancyPercent() const;

private:
    std::vector<Ward> wards_;
};

}  // namespace hospital
