#include "hospital/emergency.h"

namespace hospital {

Ambulance::Ambulance() : id_(0), crewSize_(0), status_(Status::Available) {}

Ambulance::Ambulance(int id, const std::string& callSign, const std::string& vehicleModel,
                     int crewSize)
    : id_(id), callSign_(callSign), vehicleModel_(vehicleModel), crewSize_(crewSize),
      status_(Status::Available) {}

int Ambulance::getId() const { return id_; }
const std::string& Ambulance::getCallSign() const { return callSign_; }
const std::string& Ambulance::getVehicleModel() const { return vehicleModel_; }
int Ambulance::getCrewSize() const { return crewSize_; }
Ambulance::Status Ambulance::getStatus() const { return status_; }
const std::string& Ambulance::getCurrentLocation() const { return currentLocation_; }

void Ambulance::setStatus(Status status) { status_ = status; }
void Ambulance::updateLocation(const std::string& location) { currentLocation_ = location; }

bool Ambulance::isReadyForDispatch() const { return status_ == Status::Available && crewSize_ > 0; }

int Ambulance::estimateResponseTimeMinutes(double distanceKm, double averageSpeedKmh) const {
    if (averageSpeedKmh <= 0.0) {
        return 0;
    }
    const double hours = distanceKm / averageSpeedKmh;
    return static_cast<int>(hours * 60.0 + 0.5);
}

std::string Ambulance::statusToString(Status status) {
    switch (status) {
        case Status::Available:
            return "available";
        case Status::OnCall:
            return "on call";
        case Status::InMaintenance:
            return "in maintenance";
    }
    return "unknown";
}

std::string Ambulance::describe() const {
    return "Ambulance " + callSign_ + " [" + statusToString(status_) + "]";
}

EmergencyCase::EmergencyCase()
    : id_(0), patientId_(0), severity_(Severity::Low), resolved_(false), assignedAmbulanceId_(0) {}

EmergencyCase::EmergencyCase(int id, int patientId, const std::string& complaint, Severity severity)
    : id_(id), patientId_(patientId), complaint_(complaint), severity_(severity),
      resolved_(false), assignedAmbulanceId_(0) {}

int EmergencyCase::getId() const { return id_; }
int EmergencyCase::getPatientId() const { return patientId_; }
const std::string& EmergencyCase::getComplaint() const { return complaint_; }
EmergencyCase::Severity EmergencyCase::getSeverity() const { return severity_; }
bool EmergencyCase::isResolved() const { return resolved_; }
int EmergencyCase::getAssignedAmbulanceId() const { return assignedAmbulanceId_; }

void EmergencyCase::assignAmbulance(int ambulanceId) { assignedAmbulanceId_ = ambulanceId; }

void EmergencyCase::escalate() {
    if (severity_ == Severity::Low) {
        severity_ = Severity::Medium;
    } else if (severity_ == Severity::Medium) {
        severity_ = Severity::High;
    } else if (severity_ == Severity::High) {
        severity_ = Severity::Critical;
    }
}

bool EmergencyCase::escalateToCritical() {
    if (severity_ == Severity::Critical) {
        return false;
    }
    while (severity_ != Severity::Critical) {
        escalate();
    }
    return true;
}

void EmergencyCase::markResolved() { resolved_ = true; }

bool EmergencyCase::isHighestPriority() const { return !resolved_ && severity_ == Severity::Critical; }

std::string EmergencyCase::severityToString(Severity severity) {
    switch (severity) {
        case Severity::Low:
            return "low";
        case Severity::Medium:
            return "medium";
        case Severity::High:
            return "high";
        case Severity::Critical:
            return "critical";
    }
    return "unknown";
}

std::string EmergencyCase::describe() const {
    return "Emergency case #" + std::to_string(id_) + " [" + severityToString(severity_) + "]";
}

EmergencyDispatcher::EmergencyDispatcher() : nextCaseId_(1) {}

void EmergencyDispatcher::registerAmbulance(const Ambulance& ambulance) {
    ambulances_.push_back(ambulance);
}

int EmergencyDispatcher::createCase(int patientId, const std::string& complaint,
                                    EmergencyCase::Severity severity) {
    EmergencyCase newCase(nextCaseId_, patientId, complaint, severity);
    cases_.push_back(newCase);
    return nextCaseId_++;
}

EmergencyCase& EmergencyDispatcher::getCaseById(int caseId) {
    for (EmergencyCase& emergencyCase : cases_) {
        if (emergencyCase.getId() == caseId) {
            return emergencyCase;
        }
    }
    throw InvalidAppointmentDataException("No emergency case with id " + std::to_string(caseId));
}

int EmergencyDispatcher::dispatchAmbulance(int caseId) {
    EmergencyCase& emergencyCase = getCaseById(caseId);
    for (Ambulance& ambulance : ambulances_) {
        if (ambulance.isReadyForDispatch()) {
            ambulance.setStatus(Ambulance::Status::OnCall);
            emergencyCase.assignAmbulance(ambulance.getId());
            return ambulance.getId();
        }
    }
    throw EquipmentUnavailableException("No ambulance available for case " + std::to_string(caseId));
}

void EmergencyDispatcher::closeCase(int caseId) { getCaseById(caseId).markResolved(); }

const std::vector<EmergencyCase>& EmergencyDispatcher::getCases() const { return cases_; }
const std::vector<Ambulance>& EmergencyDispatcher::getAmbulances() const { return ambulances_; }

int EmergencyDispatcher::getAvailableAmbulanceCount() const {
    int available = 0;
    for (const Ambulance& ambulance : ambulances_) {
        if (ambulance.isReadyForDispatch()) {
            ++available;
        }
    }
    return available;
}

int EmergencyDispatcher::getUnresolvedCaseCount() const {
    int unresolved = 0;
    for (const EmergencyCase& emergencyCase : cases_) {
        if (!emergencyCase.isResolved()) {
            ++unresolved;
        }
    }
    return unresolved;
}

}  // namespace hospital
