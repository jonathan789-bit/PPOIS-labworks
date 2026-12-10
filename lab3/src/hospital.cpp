#include "hospital/hospital.h"

#include "hospital/exceptions.h"

namespace hospital {

Referral::Referral() : id_(0), patientId_(0), fromDoctorId_(0) {}

Referral::Referral(int id, int patientId, int fromDoctorId, const std::string& targetSpecialization,
                   const std::string& reason)
    : id_(id), patientId_(patientId), fromDoctorId_(fromDoctorId),
      targetSpecialization_(targetSpecialization), reason_(reason) {}

int Referral::getId() const { return id_; }
int Referral::getPatientId() const { return patientId_; }
int Referral::getFromDoctorId() const { return fromDoctorId_; }
const std::string& Referral::getTargetSpecialization() const { return targetSpecialization_; }
const std::string& Referral::getReason() const { return reason_; }

bool Referral::isValid() const {
    return patientId_ > 0 && fromDoctorId_ > 0 && !targetSpecialization_.empty();
}

std::string Referral::describe() const {
    return "Referral #" + std::to_string(id_) + " to " + targetSpecialization_;
}

VisitorPass::VisitorPass() : id_(0), patientId_(0), visitorCount_(0), maxVisitors_(0) {}

VisitorPass::VisitorPass(int id, int patientId, const std::string& visitorName,
                         const std::string& visitDate, int maxVisitors)
    : id_(id), patientId_(patientId), visitorName_(visitorName), visitDate_(visitDate),
      visitorCount_(1), maxVisitors_(maxVisitors) {}

int VisitorPass::getId() const { return id_; }
int VisitorPass::getPatientId() const { return patientId_; }
const std::string& VisitorPass::getVisitorName() const { return visitorName_; }
const std::string& VisitorPass::getVisitDate() const { return visitDate_; }
int VisitorPass::getVisitorCount() const { return visitorCount_; }

void VisitorPass::addVisitor() {
    if (visitorCount_ < maxVisitors_) {
        ++visitorCount_;
    }
}

bool VisitorPass::hasVisitorSlots() const { return visitorCount_ < maxVisitors_; }

std::string VisitorPass::describe() const {
    return "Visitor pass #" + std::to_string(id_) + " for " + visitorName_;
}

Hospital::Hospital()
    : nextPatientId_(1), nextDoctorId_(1), nextNurseId_(1), nextRecordId_(1),
      nextReferralId_(1), nextVisitorPassId_(1) {}

int Hospital::registerPatient(const std::string& firstName, const std::string& lastName,
                              int birthYear, const std::string& gender, const ContactInfo& contact,
                              const std::string& bloodType) {
    Patient patient(nextPatientId_, firstName, lastName, birthYear, gender, contact, bloodType, 0);
    if (!patient.validatePatient()) {
        throw InvalidPatientDataException("Patient data is invalid (check name, birth year, blood type)");
    }
    statistics_.recordPatientServed();
    patients_.push_back(patient);
    return nextPatientId_++;
}

int Hospital::hireDoctor(const std::string& firstName, const std::string& lastName,
                         const std::string& specialization, const std::string& licenseNumber,
                         double consultationFee) {
    ContactInfo contact;
    Doctor doctor(nextDoctorId_, firstName, lastName, 1980, "unspecified", contact, "doctor",
                  0.0, "", specialization, licenseNumber, consultationFee, 20);
    if (!doctor.hasValidLicense()) {
        throw InvalidDoctorDataException("Doctor license must look like LIC-12345");
    }
    doctors_.push_back(doctor);
    doctorSchedules_.emplace_back();
    return nextDoctorId_++;
}

int Hospital::hireNurse(const std::string& firstName, const std::string& lastName, int assignedWardId) {
    ContactInfo contact;
    Nurse nurse(nextNurseId_, firstName, lastName, 1990, "unspecified", contact, "nurse", 0.0,
                "", "junior", assignedWardId);
    nurses_.push_back(nurse);
    return nextNurseId_++;
}

Patient& Hospital::getPatientById(int patientId) {
    for (Patient& patient : patients_) {
        if (patient.getId() == patientId) {
            return patient;
        }
    }
    throw PatientNotFoundException("No patient with id " + std::to_string(patientId));
}

const Patient& Hospital::getPatientByIdConst(int patientId) const {
    for (const Patient& patient : patients_) {
        if (patient.getId() == patientId) {
            return patient;
        }
    }
    throw PatientNotFoundException("No patient with id " + std::to_string(patientId));
}

std::vector<std::string> Hospital::getPatientOverviews() const {
    std::vector<std::string> overviews;
    for (const Patient& patient : patients_) {
        overviews.push_back(patient.describe());
    }
    return overviews;
}

Doctor& Hospital::getDoctorById(int doctorId) {
    for (Doctor& doctor : doctors_) {
        if (doctor.getId() == doctorId) {
            return doctor;
        }
    }
    throw InvalidDoctorDataException("No doctor with id " + std::to_string(doctorId));
}

const Doctor* Hospital::findDoctorById(int doctorId) const {
    for (const Doctor& doctor : doctors_) {
        if (doctor.getId() == doctorId) {
            return &doctor;
        }
    }
    return nullptr;
}

Schedule& Hospital::getScheduleOfDoctor(int doctorId) {
    getDoctorById(doctorId);
    return doctorSchedules_[static_cast<std::size_t>(doctorId - 1)];
}

void Hospital::addSlotToDoctorSchedule(int doctorId, const std::string& date, int startHour,
                                       int endHour) {
    getScheduleOfDoctor(doctorId).addSlot(TimeSlot(0, date, startHour, endHour));
}

int Hospital::bookAppointment(int patientId, int doctorId, const std::string& date,
                              const std::string& reason, bool urgent) {
    getPatientById(patientId);
    Doctor& doctor = getDoctorById(doctorId);
    const int appointmentId = appointmentManager_.createAppointment(
        patientId, doctorId, getScheduleOfDoctor(doctorId), date, reason, urgent);
    doctor.addPatient(patientId);
    notificationService_.queueNotification(
        patientId,
        NotificationService::buildAppointmentReminderText(
            getPatientByIdConst(patientId).getFullName(), date),
        Notification::Channel::Sms);
    return appointmentId;
}

void Hospital::cancelAppointment(int appointmentId) {
    appointmentManager_.cancelAppointment(appointmentId);
}

const AppointmentManager& Hospital::getAppointmentManager() const { return appointmentManager_; }

WardManager& Hospital::getWardManager() { return wardManager_; }

int Hospital::admitPatient(int patientId) {
    Patient& patient = getPatientById(patientId);
    const int bedId = wardManager_.admitPatient(patientId);
    patient.setAdmitted(true);
    statistics_.recordAdmission();
    return bedId;
}

bool Hospital::dischargePatient(int patientId) {
    Patient& patient = getPatientById(patientId);
    const bool found = wardManager_.dischargePatient(patientId);
    if (found) {
        patient.setAdmitted(false);
        statistics_.recordDischarge();
    }
    return found;
}

int Hospital::createInvoiceForPatient(int patientId, const std::string& issuedDate) {
    getPatientById(patientId);
    return billingService_.createInvoice(patientId, issuedDate);
}

BillingService& Hospital::getBillingService() { return billingService_; }
const BillingService& Hospital::getBillingServiceConst() const { return billingService_; }

int Hospital::createMedicalRecord(int patientId, int doctorId, const std::string& date,
                                  const std::string& complaints) {
    getPatientById(patientId);
    getDoctorById(doctorId);
    MedicalRecord record(nextRecordId_, patientId, doctorId, date, complaints, "to be defined");
    medicalRecords_.push_back(record);
    Patient& patient = getPatientById(patientId);
    patient.addMedicalRecord(nextRecordId_);
    return nextRecordId_++;
}

MedicalRecord& Hospital::getMedicalRecordById(int recordId) {
    for (MedicalRecord& record : medicalRecords_) {
        if (record.getId() == recordId) {
            return record;
        }
    }
    throw InvalidAppointmentDataException("No medical record with id " + std::to_string(recordId));
}

const std::vector<MedicalRecord>& Hospital::getMedicalRecords() const { return medicalRecords_; }

std::vector<Doctor>& Hospital::getDoctors() { return doctors_; }
const std::vector<Doctor>& Hospital::getDoctorsConst() const { return doctors_; }
std::vector<Nurse>& Hospital::getNurses() { return nurses_; }

Laboratory& Hospital::getLaboratory() { return laboratory_; }
PharmacyInventory& Hospital::getPharmacy() { return pharmacy_; }
EmergencyDispatcher& Hospital::getEmergencyDispatcher() { return emergencyDispatcher_; }
EquipmentManager& Hospital::getEquipmentManager() { return equipmentManager_; }
PayrollService& Hospital::getPayrollService() { return payrollService_; }
HospitalStatistics& Hospital::getStatistics() { return statistics_; }
NotificationService& Hospital::getNotificationService() { return notificationService_; }

int Hospital::issueReferral(int patientId, int fromDoctorId, const std::string& targetSpecialization,
                            const std::string& reason) {
    getPatientById(patientId);
    getDoctorById(fromDoctorId);
    Referral referral(nextReferralId_, patientId, fromDoctorId, targetSpecialization, reason);
    if (!referral.isValid()) {
        throw InvalidReferralException("Referral must reference a patient, a doctor and a specialization");
    }
    referrals_.push_back(referral);
    return nextReferralId_++;
}

int Hospital::issueVisitorPass(int patientId, const std::string& visitorName, const std::string& date) {
    getPatientById(patientId);
    VisitorPass visitorPass(nextVisitorPassId_, patientId, visitorName, date, 2);
    visitorPasses_.push_back(visitorPass);
    return nextVisitorPassId_++;
}

const std::vector<Referral>& Hospital::getReferrals() const { return referrals_; }

std::string Hospital::buildHospitalSummary() const {
    std::string summary;
    summary += "Patients: " + std::to_string(patients_.size()) + "\n";
    summary += "Doctors: " + std::to_string(doctors_.size()) + "\n";
    summary += "Nurses: " + std::to_string(nurses_.size()) + "\n";
    summary += "Medical records: " + std::to_string(medicalRecords_.size()) + "\n";
    summary += "Appointments: " + std::to_string(appointmentManager_.getAppointmentCount()) + "\n";
    summary += "Invoices: " + std::to_string(billingService_.getInvoiceCount()) + "\n";
    summary += "Admissions: " + std::to_string(statistics_.getAdmissionCount()) + "\n";
    return summary;
}

}  // namespace hospital
