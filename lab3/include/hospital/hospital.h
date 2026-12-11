#pragma once
#include <string>
#include <vector>

#include "hospital/analytics.h"
#include "hospital/appointments.h"
#include "hospital/billing.h"
#include "hospital/emergency.h"
#include "hospital/equipment.h"
#include "hospital/hr.h"
#include "hospital/laboratory.h"
#include "hospital/people.h"
#include "hospital/pharmacy.h"
#include "hospital/records.h"
#include "hospital/wards.h"

namespace hospital {

class Referral {
public:
    Referral();
    Referral(int id, int patientId, int fromDoctorId, const std::string& targetSpecialization,
             const std::string& reason);

    int getId() const;
    int getPatientId() const;
    int getFromDoctorId() const;
    const std::string& getTargetSpecialization() const;
    const std::string& getReason() const;

    // A referral is valid when both ids are positive and the target is not empty.
    bool isValid() const;
    std::string describe() const;

private:
    int id_;
    int patientId_;
    int fromDoctorId_;
    std::string targetSpecialization_;
    std::string reason_;
};

class VisitorPass {
public:
    VisitorPass();
    VisitorPass(int id, int patientId, const std::string& visitorName,
                const std::string& visitDate, int maxVisitors);

    int getId() const;
    int getPatientId() const;
    const std::string& getVisitorName() const;
    const std::string& getVisitDate() const;
    int getVisitorCount() const;

    void addVisitor();
    // True when more visitors can join the visit.
    bool hasVisitorSlots() const;
    std::string describe() const;

private:
    int id_;
    int patientId_;
    std::string visitorName_;
    std::string visitDate_;
    int visitorCount_;
    int maxVisitors_;
};

// Facade of the whole Hospital Management System: owns the domain collections
// and provides the high-level operations used by the CLI.
class Hospital {
public:
    Hospital();

    // People
    int registerPatient(const std::string& firstName, const std::string& lastName, int birthYear,
                        const std::string& gender, const ContactInfo& contact,
                        const std::string& bloodType);
    int hireDoctor(const std::string& firstName, const std::string& lastName,
                   const std::string& specialization, const std::string& licenseNumber,
                   double consultationFee);
    int hireNurse(const std::string& firstName, const std::string& lastName, int assignedWardId);
    Patient& getPatientById(int patientId);
    const Patient& getPatientByIdConst(int patientId) const;
    std::vector<std::string> getPatientOverviews() const;

    // Appointments
    int bookAppointment(int patientId, int doctorId, const std::string& date,
                        const std::string& reason, bool urgent);
    void cancelAppointment(int appointmentId);
    const AppointmentManager& getAppointmentManager() const;
    Schedule& getScheduleOfDoctor(int doctorId);
    void addSlotToDoctorSchedule(int doctorId, const std::string& date, int startHour, int endHour);

    // Wards
    WardManager& getWardManager();

    // Admission and discharge
    int admitPatient(int patientId);
    bool dischargePatient(int patientId);

    // Billing
    int createInvoiceForPatient(int patientId, const std::string& issuedDate);
    BillingService& getBillingService();
    const BillingService& getBillingServiceConst() const;

    // Records
    int createMedicalRecord(int patientId, int doctorId, const std::string& date,
                            const std::string& complaints);
    MedicalRecord& getMedicalRecordById(int recordId);
    const std::vector<MedicalRecord>& getMedicalRecords() const;

    // Staff
    std::vector<Doctor>& getDoctors();
    const std::vector<Doctor>& getDoctorsConst() const;
    std::vector<Nurse>& getNurses();
    const Doctor* findDoctorById(int doctorId) const;

    // Laboratory and pharmacy
    Laboratory& getLaboratory();
    PharmacyInventory& getPharmacy();

    // Emergency
    EmergencyDispatcher& getEmergencyDispatcher();

    // Equipment
    EquipmentManager& getEquipmentManager();

    // HR
    PayrollService& getPayrollService();

    // Referrals and visits
    int issueReferral(int patientId, int fromDoctorId, const std::string& targetSpecialization,
                      const std::string& reason);
    int issueVisitorPass(int patientId, const std::string& visitorName, const std::string& date);
    const std::vector<Referral>& getReferrals() const;

    // Analytics
    HospitalStatistics& getStatistics();
    NotificationService& getNotificationService();

    // Full textual summary used by the CLI report command.
    std::string buildHospitalSummary() const;

private:
    Doctor& getDoctorById(int doctorId);

    std::vector<Patient> patients_;
    std::vector<Doctor> doctors_;
    std::vector<Nurse> nurses_;
    std::vector<Schedule> doctorSchedules_;
    std::vector<MedicalRecord> medicalRecords_;
    std::vector<Referral> referrals_;
    std::vector<VisitorPass> visitorPasses_;

    AppointmentManager appointmentManager_;
    WardManager wardManager_;
    BillingService billingService_;
    Laboratory laboratory_;
    PharmacyInventory pharmacy_;
    EmergencyDispatcher emergencyDispatcher_;
    EquipmentManager equipmentManager_;
    PayrollService payrollService_;
    HospitalStatistics statistics_;
    NotificationService notificationService_;

    int nextPatientId_;
    int nextDoctorId_;
    int nextNurseId_;
    int nextRecordId_;
    int nextReferralId_;
    int nextVisitorPassId_;
};

}  // namespace hospital
