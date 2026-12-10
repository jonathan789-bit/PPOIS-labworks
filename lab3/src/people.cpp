#include "hospital/people.h"

namespace hospital {

Person::Person() : id_(0), birthYear_(0) {}

Person::Person(int id, const std::string& firstName, const std::string& lastName,
               int birthYear, const std::string& gender, const ContactInfo& contact)
    : id_(id), firstName_(firstName), lastName_(lastName), birthYear_(birthYear),
      gender_(gender), contact_(contact) {}

int Person::getId() const { return id_; }
const std::string& Person::getFirstName() const { return firstName_; }
const std::string& Person::getLastName() const { return lastName_; }
int Person::getBirthYear() const { return birthYear_; }
const std::string& Person::getGender() const { return gender_; }
const ContactInfo& Person::getContact() const { return contact_; }

void Person::setFirstName(const std::string& firstName) { firstName_ = firstName; }
void Person::setLastName(const std::string& lastName) { lastName_ = lastName; }
void Person::setContact(const ContactInfo& contact) { contact_ = contact; }

std::string Person::getFullName() const { return firstName_ + " " + lastName_; }

int Person::getAge(int currentYear) const {
    if (!isValidPerson() || currentYear < birthYear_) {
        return 0;
    }
    return currentYear - birthYear_;
}

bool Person::isValidPerson() const {
    return !firstName_.empty() && !lastName_.empty() && birthYear_ > 1900 && birthYear_ <= 2100;
}

std::string Person::describe() const {
    return "Person #" + std::to_string(id_) + ": " + getFullName();
}

Employee::Employee() : baseSalary_(0.0) {}

Employee::Employee(int id, const std::string& firstName, const std::string& lastName,
                   int birthYear, const std::string& gender, const ContactInfo& contact,
                   const std::string& position, double baseSalary, const std::string& hiredDate)
    : Person(id, firstName, lastName, birthYear, gender, contact),
      position_(position), baseSalary_(baseSalary), hiredDate_(hiredDate) {}

const std::string& Employee::getPosition() const { return position_; }
double Employee::getBaseSalary() const { return baseSalary_; }
const std::string& Employee::getHiredDate() const { return hiredDate_; }
const std::vector<int>& Employee::getAssignedShiftIds() const { return shiftIds_; }

void Employee::setPosition(const std::string& position) { position_ = position; }
void Employee::setBaseSalary(double baseSalary) { baseSalary_ = baseSalary; }

void Employee::assignShift(int shiftId) {
    if (!hasShift(shiftId)) {
        shiftIds_.push_back(shiftId);
    }
}

void Employee::removeShift(int shiftId) {
    for (std::size_t index = 0; index < shiftIds_.size(); ++index) {
        if (shiftIds_[index] == shiftId) {
            shiftIds_.erase(shiftIds_.begin() + static_cast<long>(index));
            return;
        }
    }
}

bool Employee::hasShift(int shiftId) const {
    for (int existing : shiftIds_) {
        if (existing == shiftId) {
            return true;
        }
    }
    return false;
}

void Employee::applyRaise(double percent) {
    if (percent < 0.0) {
        percent = 0.0;
    }
    baseSalary_ += baseSalary_ * percent / 100.0;
}

std::string Employee::describe() const {
    return "Employee #" + std::to_string(id_) + ": " + getFullName() + " (" + position_ + ")";
}

Patient::Patient() : insurancePolicyId_(0), admitted_(false), outstandingBalance_(0.0) {}

Patient::Patient(int id, const std::string& firstName, const std::string& lastName,
                 int birthYear, const std::string& gender, const ContactInfo& contact,
                 const std::string& bloodType, int insurancePolicyId)
    : Person(id, firstName, lastName, birthYear, gender, contact),
      bloodType_(bloodType), insurancePolicyId_(insurancePolicyId),
      admitted_(false), outstandingBalance_(0.0) {}

const std::string& Patient::getBloodType() const { return bloodType_; }
int Patient::getInsurancePolicyId() const { return insurancePolicyId_; }
const std::vector<std::string>& Patient::getAllergyNames() const { return allergyNames_; }
const std::vector<int>& Patient::getMedicalRecordIds() const { return medicalRecordIds_; }
double Patient::getOutstandingBalance() const { return outstandingBalance_; }
bool Patient::isAdmitted() const { return admitted_; }

void Patient::setBloodType(const std::string& bloodType) { bloodType_ = bloodType; }
void Patient::setAdmitted(bool admitted) { admitted_ = admitted; }
void Patient::setInsurancePolicyId(int policyId) { insurancePolicyId_ = policyId; }

void Patient::addAllergy(const std::string& allergyName) {
    if (!isAllergicTo(allergyName)) {
        allergyNames_.push_back(allergyName);
    }
}

bool Patient::isAllergicTo(const std::string& allergyName) const {
    for (const std::string& existing : allergyNames_) {
        if (existing == allergyName) {
            return true;
        }
    }
    return false;
}

void Patient::addMedicalRecord(int recordId) { medicalRecordIds_.push_back(recordId); }

void Patient::addCharge(double amount) {
    if (amount > 0.0) {
        outstandingBalance_ += amount;
    }
}

void Patient::applyPayment(double amount) {
    if (amount <= 0.0) {
        return;
    }
    outstandingBalance_ -= amount;
    if (outstandingBalance_ < 0.0) {
        outstandingBalance_ = 0.0;
    }
}

bool Patient::validatePatient() const {
    if (!isValidPerson()) {
        return false;
    }
    return !bloodType_.empty();
}

std::string Patient::describe() const {
    std::string status = admitted_ ? "admitted" : "outpatient";
    return "Patient #" + std::to_string(id_) + ": " + getFullName() + " [" + status + "]";
}

Doctor::Doctor() : consultationFee_(0.0), maxPatientsPerDay_(0) {}

Doctor::Doctor(int id, const std::string& firstName, const std::string& lastName,
               int birthYear, const std::string& gender, const ContactInfo& contact,
               const std::string& position, double baseSalary, const std::string& hiredDate,
               const std::string& specialization, const std::string& licenseNumber,
               double consultationFee, int maxPatientsPerDay)
    : Employee(id, firstName, lastName, birthYear, gender, contact, position, baseSalary, hiredDate),
      specialization_(specialization), licenseNumber_(licenseNumber),
      consultationFee_(consultationFee), maxPatientsPerDay_(maxPatientsPerDay) {}

const std::string& Doctor::getSpecialization() const { return specialization_; }
const std::string& Doctor::getLicenseNumber() const { return licenseNumber_; }
double Doctor::getConsultationFee() const { return consultationFee_; }
int Doctor::getMaxPatientsPerDay() const { return maxPatientsPerDay_; }
const std::vector<int>& Doctor::getPatientIds() const { return patientIds_; }

void Doctor::setSpecialization(const std::string& specialization) { specialization_ = specialization; }
void Doctor::setConsultationFee(double fee) { consultationFee_ = fee; }

void Doctor::addPatient(int patientId) {
    if (!treatsPatient(patientId)) {
        patientIds_.push_back(patientId);
    }
}

void Doctor::removePatient(int patientId) {
    for (std::size_t index = 0; index < patientIds_.size(); ++index) {
        if (patientIds_[index] == patientId) {
            patientIds_.erase(patientIds_.begin() + static_cast<long>(index));
            return;
        }
    }
}

bool Doctor::treatsPatient(int patientId) const {
    for (int existing : patientIds_) {
        if (existing == patientId) {
            return true;
        }
    }
    return false;
}

bool Doctor::hasMoreCapacity() const {
    return static_cast<int>(patientIds_.size()) < maxPatientsPerDay_;
}

bool Doctor::hasValidLicense() const {
    if (licenseNumber_.rfind("LIC-", 0) != 0) {
        return false;
    }
    for (std::size_t index = 4; index < licenseNumber_.size(); ++index) {
        if (licenseNumber_[index] >= '0' && licenseNumber_[index] <= '9') {
            return true;
        }
    }
    return false;
}

double Doctor::feeWithUrgency(bool urgent) const {
    return urgent ? consultationFee_ * 1.5 : consultationFee_;
}

std::string Doctor::describe() const {
    return "Doctor #" + std::to_string(id_) + ": " + getFullName() + " [" + specialization_ + "]";
}

Nurse::Nurse() : assignedWardId_(0) {}

Nurse::Nurse(int id, const std::string& firstName, const std::string& lastName,
             int birthYear, const std::string& gender, const ContactInfo& contact,
             const std::string& position, double baseSalary, const std::string& hiredDate,
             const std::string& qualificationLevel, int assignedWardId)
    : Employee(id, firstName, lastName, birthYear, gender, contact, position, baseSalary, hiredDate),
      qualificationLevel_(qualificationLevel), assignedWardId_(assignedWardId) {}

const std::string& Nurse::getQualificationLevel() const { return qualificationLevel_; }
int Nurse::getAssignedWardId() const { return assignedWardId_; }
const std::vector<std::string>& Nurse::getCertifications() const { return certifications_; }

void Nurse::setQualificationLevel(const std::string& level) { qualificationLevel_ = level; }
void Nurse::assignToWard(int wardId) { assignedWardId_ = wardId; }

void Nurse::addCertification(const std::string& certification) {
    if (!hasCertification(certification)) {
        certifications_.push_back(certification);
    }
}

bool Nurse::hasCertification(const std::string& certification) const {
    for (const std::string& existing : certifications_) {
        if (existing == certification) {
            return true;
        }
    }
    return false;
}

bool Nurse::isSeniorNurse() const { return certifications_.size() >= 3; }

std::string Nurse::describe() const {
    return "Nurse #" + std::to_string(id_) + ": " + getFullName() + " [" + qualificationLevel_ + "]";
}

Administrator::Administrator() : accessLevel_(0) {}

Administrator::Administrator(int id, const std::string& firstName, const std::string& lastName,
                             int birthYear, const std::string& gender, const ContactInfo& contact,
                             const std::string& position, double baseSalary, const std::string& hiredDate,
                             int accessLevel)
    : Employee(id, firstName, lastName, birthYear, gender, contact, position, baseSalary, hiredDate),
      accessLevel_(accessLevel) {}

int Administrator::getAccessLevel() const { return accessLevel_; }
const std::vector<int>& Administrator::getManagedDepartmentIds() const { return managedDepartmentIds_; }

void Administrator::setAccessLevel(int accessLevel) { accessLevel_ = accessLevel; }

void Administrator::manageDepartment(int departmentId) {
    if (!managesDepartment(departmentId)) {
        managedDepartmentIds_.push_back(departmentId);
    }
}

void Administrator::stopManagingDepartment(int departmentId) {
    for (std::size_t index = 0; index < managedDepartmentIds_.size(); ++index) {
        if (managedDepartmentIds_[index] == departmentId) {
            managedDepartmentIds_.erase(managedDepartmentIds_.begin() + static_cast<long>(index));
            return;
        }
    }
}

bool Administrator::managesDepartment(int departmentId) const {
    for (int existing : managedDepartmentIds_) {
        if (existing == departmentId) {
            return true;
        }
    }
    return false;
}

bool Administrator::canApproveFinance() const { return accessLevel_ >= 3; }

std::string Administrator::describe() const {
    return "Administrator #" + std::to_string(id_) + ": " + getFullName();
}

Receptionist::Receptionist() : deskNumber_(0), handledAppointments_(0) {}

Receptionist::Receptionist(int id, const std::string& firstName, const std::string& lastName,
                           int birthYear, const std::string& gender, const ContactInfo& contact,
                           const std::string& position, double baseSalary, const std::string& hiredDate,
                           int deskNumber)
    : Employee(id, firstName, lastName, birthYear, gender, contact, position, baseSalary, hiredDate),
      deskNumber_(deskNumber), handledAppointments_(0) {}

int Receptionist::getDeskNumber() const { return deskNumber_; }
int Receptionist::getHandledAppointmentCount() const { return handledAppointments_; }
void Receptionist::setDeskNumber(int deskNumber) { deskNumber_ = deskNumber; }

void Receptionist::registerHandledAppointment() { ++handledAppointments_; }

void Receptionist::resetDailyCounters() { handledAppointments_ = 0; }

bool Receptionist::reachedDailyTarget(int target) const { return handledAppointments_ >= target; }

std::string Receptionist::describe() const {
    return "Receptionist #" + std::to_string(id_) + ": " + getFullName() + " at desk " +
           std::to_string(deskNumber_);
}

}  // namespace hospital
