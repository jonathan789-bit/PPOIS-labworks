#pragma once
#include <string>
#include <vector>

#include "hospital/exceptions.h"

namespace hospital {

class Ambulance {
public:
    enum class Status { Available, OnCall, InMaintenance };

    Ambulance();
    Ambulance(int id, const std::string& callSign, const std::string& vehicleModel, int crewSize);

    int getId() const;
    const std::string& getCallSign() const;
    const std::string& getVehicleModel() const;
    int getCrewSize() const;
    Status getStatus() const;
    const std::string& getCurrentLocation() const;

    void setStatus(Status status);
    void updateLocation(const std::string& location);
    bool isReadyForDispatch() const;
    // Calculates the approximate response time in minutes given a distance in kilometers
    // and an average speed in km/h.
    int estimateResponseTimeMinutes(double distanceKm, double averageSpeedKmh) const;
    static std::string statusToString(Status status);
    std::string describe() const;

private:
    int id_;
    std::string callSign_;
    std::string vehicleModel_;
    int crewSize_;
    Status status_;
    std::string currentLocation_;
};

class EmergencyCase {
public:
    enum class Severity { Low, Medium, High, Critical };

    EmergencyCase();
    EmergencyCase(int id, int patientId, const std::string& complaint, Severity severity);

    int getId() const;
    int getPatientId() const;
    const std::string& getComplaint() const;
    Severity getSeverity() const;
    bool isResolved() const;
    int getAssignedAmbulanceId() const;

    void assignAmbulance(int ambulanceId);
    void escalate();
    // Escalates to Critical and returns true; returns false when already Critical.
    bool escalateToCritical();
    void markResolved();
    // True when the case must be attended before any other unresolved case.
    bool isHighestPriority() const;
    static std::string severityToString(Severity severity);
    std::string describe() const;

private:
    int id_;
    int patientId_;
    std::string complaint_;
    Severity severity_;
    bool resolved_;
    int assignedAmbulanceId_;
};

class EmergencyDispatcher {
public:
    EmergencyDispatcher();

    void registerAmbulance(const Ambulance& ambulance);
    int createCase(int patientId, const std::string& complaint, EmergencyCase::Severity severity);
    // Dispatches the most suitable available ambulance to the case.
    // Throws EquipmentUnavailableException when no ambulance is available.
    int dispatchAmbulance(int caseId);
    void closeCase(int caseId);
    const std::vector<EmergencyCase>& getCases() const;
    const std::vector<Ambulance>& getAmbulances() const;
    int getAvailableAmbulanceCount() const;
    int getUnresolvedCaseCount() const;

private:
    EmergencyCase& getCaseById(int caseId);

    std::vector<Ambulance> ambulances_;
    std::vector<EmergencyCase> cases_;
    int nextCaseId_;
};

}  // namespace hospital
