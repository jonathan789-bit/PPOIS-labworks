#pragma once
#include <string>
#include <vector>

#include "hospital/contact.h"

namespace hospital {

class Person {
public:
    Person();
    Person(int id, const std::string& firstName, const std::string& lastName,
           int birthYear, const std::string& gender, const ContactInfo& contact);

    int getId() const;
    const std::string& getFirstName() const;
    const std::string& getLastName() const;
    int getBirthYear() const;
    const std::string& getGender() const;
    const ContactInfo& getContact() const;

    void setFirstName(const std::string& firstName);
    void setLastName(const std::string& lastName);
    void setContact(const ContactInfo& contact);

    // Full name "First Last".
    std::string getFullName() const;
    // Age in full years for a given current year.
    int getAge(int currentYear) const;
    // True when the name is not empty and the birth year is realistic.
    bool isValidPerson() const;
    virtual std::string describe() const;
    virtual ~Person() = default;

protected:
    int id_;
    std::string firstName_;
    std::string lastName_;
    int birthYear_;
    std::string gender_;
    ContactInfo contact_;
};

class Employee : public Person {
public:
    Employee();
    Employee(int id, const std::string& firstName, const std::string& lastName,
             int birthYear, const std::string& gender, const ContactInfo& contact,
             const std::string& position, double baseSalary, const std::string& hiredDate);

    const std::string& getPosition() const;
    double getBaseSalary() const;
    const std::string& getHiredDate() const;
    const std::vector<int>& getAssignedShiftIds() const;

    void setPosition(const std::string& position);
    void setBaseSalary(double baseSalary);
    void assignShift(int shiftId);
    void removeShift(int shiftId);
    bool hasShift(int shiftId) const;
    // Raises the base salary by the given percent, minimum 0 percent.
    void applyRaise(double percent);
    virtual std::string describe() const;

protected:
    std::string position_;
    double baseSalary_;
    std::string hiredDate_;
    std::vector<int> shiftIds_;
};

class Patient : public Person {
public:
    Patient();
    Patient(int id, const std::string& firstName, const std::string& lastName,
            int birthYear, const std::string& gender, const ContactInfo& contact,
            const std::string& bloodType, int insurancePolicyId);

    const std::string& getBloodType() const;
    int getInsurancePolicyId() const;
    const std::vector<std::string>& getAllergyNames() const;
    const std::vector<int>& getMedicalRecordIds() const;
    double getOutstandingBalance() const;
    bool isAdmitted() const;

    void setBloodType(const std::string& bloodType);
    void setAdmitted(bool admitted);
    void setInsurancePolicyId(int policyId);
    void addAllergy(const std::string& allergyName);
    bool isAllergicTo(const std::string& allergyName) const;
    void addMedicalRecord(int recordId);
    void addCharge(double amount);
    void applyPayment(double amount);
    // Validates name, birth year and blood type of the patient.
    bool validatePatient() const;
    std::string describe() const;

private:
    std::string bloodType_;
    int insurancePolicyId_;
    bool admitted_;
    double outstandingBalance_;
    std::vector<std::string> allergyNames_;
    std::vector<int> medicalRecordIds_;
};

class Doctor : public Employee {
public:
    Doctor();
    Doctor(int id, const std::string& firstName, const std::string& lastName,
           int birthYear, const std::string& gender, const ContactInfo& contact,
           const std::string& position, double baseSalary, const std::string& hiredDate,
           const std::string& specialization, const std::string& licenseNumber,
           double consultationFee, int maxPatientsPerDay);

    const std::string& getSpecialization() const;
    const std::string& getLicenseNumber() const;
    double getConsultationFee() const;
    int getMaxPatientsPerDay() const;
    const std::vector<int>& getPatientIds() const;

    void setSpecialization(const std::string& specialization);
    void setConsultationFee(double fee);
    void addPatient(int patientId);
    void removePatient(int patientId);
    bool treatsPatient(int patientId) const;
    bool hasMoreCapacity() const;
    // A license is valid when it starts with "LIC-" and has digits after the prefix.
    bool hasValidLicense() const;
    // Fee with an urgency surcharge applied.
    double feeWithUrgency(bool urgent) const;
    std::string describe() const;

private:
    std::string specialization_;
    std::string licenseNumber_;
    double consultationFee_;
    int maxPatientsPerDay_;
    std::vector<int> patientIds_;
};

class Nurse : public Employee {
public:
    Nurse();
    Nurse(int id, const std::string& firstName, const std::string& lastName,
          int birthYear, const std::string& gender, const ContactInfo& contact,
          const std::string& position, double baseSalary, const std::string& hiredDate,
          const std::string& qualificationLevel, int assignedWardId);

    const std::string& getQualificationLevel() const;
    int getAssignedWardId() const;
    const std::vector<std::string>& getCertifications() const;

    void setQualificationLevel(const std::string& level);
    void assignToWard(int wardId);
    void addCertification(const std::string& certification);
    bool hasCertification(const std::string& certification) const;
    // Senior nurses have at least three certifications.
    bool isSeniorNurse() const;
    std::string describe() const;

private:
    std::string qualificationLevel_;
    int assignedWardId_;
    std::vector<std::string> certifications_;
};

class Administrator : public Employee {
public:
    Administrator();
    Administrator(int id, const std::string& firstName, const std::string& lastName,
                  int birthYear, const std::string& gender, const ContactInfo& contact,
                  const std::string& position, double baseSalary, const std::string& hiredDate,
                  int accessLevel);

    int getAccessLevel() const;
    const std::vector<int>& getManagedDepartmentIds() const;

    void setAccessLevel(int accessLevel);
    void manageDepartment(int departmentId);
    void stopManagingDepartment(int departmentId);
    bool managesDepartment(int departmentId) const;
    // True when the administrator may approve financial operations.
    bool canApproveFinance() const;
    std::string describe() const;

private:
    int accessLevel_;
    std::vector<int> managedDepartmentIds_;
};

class Receptionist : public Employee {
public:
    Receptionist();
    Receptionist(int id, const std::string& firstName, const std::string& lastName,
                 int birthYear, const std::string& gender, const ContactInfo& contact,
                 const std::string& position, double baseSalary, const std::string& hiredDate,
                 int deskNumber);

    int getDeskNumber() const;
    int getHandledAppointmentCount() const;
    void setDeskNumber(int deskNumber);
    void registerHandledAppointment();
    void resetDailyCounters();
    // True when the receptionist handled the daily target or more.
    bool reachedDailyTarget(int target) const;
    std::string describe() const;

private:
    int deskNumber_;
    int handledAppointments_;
};

}  // namespace hospital
