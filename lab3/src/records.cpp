#include "hospital/records.h"

#include <algorithm>

namespace hospital {

Diagnosis::Diagnosis() : id_(0), chronic_(false) {}

Diagnosis::Diagnosis(int id, const std::string& code, const std::string& name,
                     const std::string& severity, bool chronic)
    : id_(id), code_(code), name_(name), severity_(severity), chronic_(chronic) {}

int Diagnosis::getId() const { return id_; }
const std::string& Diagnosis::getCode() const { return code_; }
const std::string& Diagnosis::getName() const { return name_; }
const std::string& Diagnosis::getSeverity() const { return severity_; }
bool Diagnosis::isChronic() const { return chronic_; }

void Diagnosis::setSeverity(const std::string& severity) { severity_ = severity; }

bool Diagnosis::hasValidCode() const {
    if (code_.size() != 3) {
        return false;
    }
    const bool letter = (code_[0] >= 'A' && code_[0] <= 'Z');
    const bool digit1 = (code_[1] >= '0' && code_[1] <= '9');
    const bool digit2 = (code_[2] >= '0' && code_[2] <= '9');
    return letter && digit1 && digit2;
}

bool Diagnosis::requiresHospitalization() const {
    return severity_ == "severe" || severity_ == "critical";
}

std::string Diagnosis::describe() const {
    return code_ + " " + name_ + " (" + severity_ + ")";
}

Allergy::Allergy() = default;

Allergy::Allergy(const std::string& name, const std::string& reaction, const std::string& severityLevel)
    : name_(name), reaction_(reaction), severityLevel_(severityLevel) {}

const std::string& Allergy::getName() const { return name_; }
const std::string& Allergy::getReaction() const { return reaction_; }
const std::string& Allergy::getSeverityLevel() const { return severityLevel_; }
void Allergy::setReaction(const std::string& reaction) { reaction_ = reaction; }

bool Allergy::isLifeThreatening() const {
    return severityLevel_ == "severe" || severityLevel_ == "anaphylactic";
}

bool Allergy::matchesSubstance(const std::string& substanceName) const { return name_ == substanceName; }

std::string Allergy::describe() const { return name_ + " -> " + reaction_; }

MedicalRecord::MedicalRecord() : id_(0), patientId_(0), doctorId_(0) {}

MedicalRecord::MedicalRecord(int id, int patientId, int doctorId, const std::string& createdDate,
                             const std::string& complaints, const std::string& treatmentPlan)
    : id_(id), patientId_(patientId), doctorId_(doctorId), createdDate_(createdDate),
      complaints_(complaints), treatmentPlan_(treatmentPlan) {}

int MedicalRecord::getId() const { return id_; }
int MedicalRecord::getPatientId() const { return patientId_; }
int MedicalRecord::getDoctorId() const { return doctorId_; }
const std::string& MedicalRecord::getCreatedDate() const { return createdDate_; }
const std::string& MedicalRecord::getComplaints() const { return complaints_; }
const std::string& MedicalRecord::getTreatmentPlan() const { return treatmentPlan_; }
const std::vector<Diagnosis>& MedicalRecord::getDiagnoses() const { return diagnoses_; }
const std::vector<int>& MedicalRecord::getPrescriptionIds() const { return prescriptionIds_; }

void MedicalRecord::setTreatmentPlan(const std::string& treatmentPlan) { treatmentPlan_ = treatmentPlan; }

void MedicalRecord::addDiagnosis(const Diagnosis& diagnosis) { diagnoses_.push_back(diagnosis); }

void MedicalRecord::addPrescriptionId(int prescriptionId) { prescriptionIds_.push_back(prescriptionId); }

bool MedicalRecord::hasChronicCondition() const {
    for (const Diagnosis& diagnosis : diagnoses_) {
        if (diagnosis.isChronic()) {
            return true;
        }
    }
    return false;
}

int MedicalRecord::getDiagnosisCount() const { return static_cast<int>(diagnoses_.size()); }

std::string MedicalRecord::describe() const {
    return "Medical record #" + std::to_string(id_) + " for patient " + std::to_string(patientId_);
}

Prescription::Prescription() : id_(0), patientId_(0), doctorId_(0) {}

Prescription::Prescription(int id, int patientId, int doctorId, const std::string& issuedDate)
    : id_(id), patientId_(patientId), doctorId_(doctorId), issuedDate_(issuedDate) {}

int Prescription::getId() const { return id_; }
int Prescription::getPatientId() const { return patientId_; }
int Prescription::getDoctorId() const { return doctorId_; }
const std::string& Prescription::getIssuedDate() const { return issuedDate_; }
const std::vector<std::string>& Prescription::getMedicineNames() const { return medicineNames_; }

void Prescription::addMedicationLine(const std::string& medicineName, int dailyDoses, int days) {
    medicineNames_.push_back(medicineName);
    dailyDoses_.push_back(dailyDoses);
    durationDays_.push_back(days);
}

int Prescription::getTotalDailyDoses() const {
    int total = 0;
    for (int doses : dailyDoses_) {
        total += doses;
    }
    return total;
}

bool Prescription::isValid() const { return !medicineNames_.empty(); }

bool Prescription::isSafeForPatient(const std::vector<std::string>& patientAllergies) const {
    for (const std::string& medicineName : medicineNames_) {
        if (std::find(patientAllergies.begin(), patientAllergies.end(), medicineName) !=
            patientAllergies.end()) {
            return false;
        }
    }
    return true;
}

std::string Prescription::describe() const {
    return "Prescription #" + std::to_string(id_) + " (" + std::to_string(medicineNames_.size()) +
           " medications)";
}

LabResult::LabResult() : id_(0) {}

LabResult::LabResult(int id, const std::string& testName, const std::string& measuredValue,
                     const std::string& referenceRange, const std::string& unit,
                     const std::string& resultDate)
    : id_(id), testName_(testName), measuredValue_(measuredValue), referenceRange_(referenceRange),
      unit_(unit), resultDate_(resultDate) {}

int LabResult::getId() const { return id_; }
const std::string& LabResult::getTestName() const { return testName_; }
const std::string& LabResult::getMeasuredValue() const { return measuredValue_; }
const std::string& LabResult::getReferenceRange() const { return referenceRange_; }
const std::string& LabResult::getUnit() const { return unit_; }
const std::string& LabResult::getResultDate() const { return resultDate_; }

void LabResult::setMeasuredValue(const std::string& measuredValue) { measuredValue_ = measuredValue; }

bool LabResult::isComplete() const { return !measuredValue_.empty() && !resultDate_.empty(); }

bool LabResult::isAbnormal() const {
    return measuredValue_.find("high") != std::string::npos ||
           measuredValue_.find("low") != std::string::npos;
}

std::string LabResult::describe() const {
    return testName_ + ": " + measuredValue_ + " " + unit_;
}

}  // namespace hospital
