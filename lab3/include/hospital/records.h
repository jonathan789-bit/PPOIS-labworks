#pragma once
#include <string>
#include <vector>

namespace hospital {

class Diagnosis {
public:
    Diagnosis();
    Diagnosis(int id, const std::string& code, const std::string& name,
              const std::string& severity, bool chronic);

    int getId() const;
    const std::string& getCode() const;
    const std::string& getName() const;
    const std::string& getSeverity() const;
    bool isChronic() const;

    void setSeverity(const std::string& severity);
    // A code is valid when it matches the pattern "A00": letter plus two digits.
    bool hasValidCode() const;
    // True for severe or critical severity levels.
    bool requiresHospitalization() const;
    std::string describe() const;

private:
    int id_;
    std::string code_;
    std::string name_;
    std::string severity_;
    bool chronic_;
};

class Allergy {
public:
    Allergy();
    Allergy(const std::string& name, const std::string& reaction, const std::string& severityLevel);

    const std::string& getName() const;
    const std::string& getReaction() const;
    const std::string& getSeverityLevel() const;

    void setReaction(const std::string& reaction);
    // True for "severe" or "anaphylactic" severity levels.
    bool isLifeThreatening() const;
    // True when this allergy matches the given substance name (case-sensitive).
    bool matchesSubstance(const std::string& substanceName) const;
    std::string describe() const;

private:
    std::string name_;
    std::string reaction_;
    std::string severityLevel_;
};

class MedicalRecord {
public:
    MedicalRecord();
    MedicalRecord(int id, int patientId, int doctorId, const std::string& createdDate,
                  const std::string& complaints, const std::string& treatmentPlan);

    int getId() const;
    int getPatientId() const;
    int getDoctorId() const;
    const std::string& getCreatedDate() const;
    const std::string& getComplaints() const;
    const std::string& getTreatmentPlan() const;

    void setTreatmentPlan(const std::string& treatmentPlan);
    void addDiagnosis(const Diagnosis& diagnosis);
    const std::vector<Diagnosis>& getDiagnoses() const;
    void addPrescriptionId(int prescriptionId);
    const std::vector<int>& getPrescriptionIds() const;
    // True when at least one diagnosis on the record is chronic.
    bool hasChronicCondition() const;
    int getDiagnosisCount() const;
    std::string describe() const;

private:
    int id_;
    int patientId_;
    int doctorId_;
    std::string createdDate_;
    std::string complaints_;
    std::string treatmentPlan_;
    std::vector<Diagnosis> diagnoses_;
    std::vector<int> prescriptionIds_;
};

class Prescription {
public:
    Prescription();
    Prescription(int id, int patientId, int doctorId, const std::string& issuedDate);

    int getId() const;
    int getPatientId() const;
    int getDoctorId() const;
    const std::string& getIssuedDate() const;

    void addMedicationLine(const std::string& medicineName, int dailyDoses, int days);
    const std::vector<std::string>& getMedicineNames() const;
    int getTotalDailyDoses() const;
    // A prescription is valid when at least one medication line was added.
    bool isValid() const;
    // True when the patient is not allergic to any listed medicine.
    bool isSafeForPatient(const std::vector<std::string>& patientAllergies) const;
    std::string describe() const;

private:
    int id_;
    int patientId_;
    int doctorId_;
    std::string issuedDate_;
    std::vector<std::string> medicineNames_;
    std::vector<int> dailyDoses_;
    std::vector<int> durationDays_;
};

class LabResult {
public:
    LabResult();
    LabResult(int id, const std::string& testName, const std::string& measuredValue,
              const std::string& referenceRange, const std::string& unit, const std::string& resultDate);

    int getId() const;
    const std::string& getTestName() const;
    const std::string& getMeasuredValue() const;
    const std::string& getReferenceRange() const;
    const std::string& getUnit() const;
    const std::string& getResultDate() const;

    void setMeasuredValue(const std::string& measuredValue);
    // True when the measured value is not empty and a result date exists.
    bool isComplete() const;
    // Very simple interpretation: abnormal markers inside the measured value string.
    bool isAbnormal() const;
    std::string describe() const;

private:
    int id_;
    std::string testName_;
    std::string measuredValue_;
    std::string referenceRange_;
    std::string unit_;
    std::string resultDate_;
};

}  // namespace hospital
