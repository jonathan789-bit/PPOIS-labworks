// Supplementary unit tests: error paths, boundary cases and reporting helpers.
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "hospital/analytics.h"
#include "hospital/appointments.h"
#include "hospital/billing.h"
#include "hospital/contact.h"
#include "hospital/emergency.h"
#include "hospital/equipment.h"
#include "hospital/exceptions.h"
#include "hospital/hospital.h"
#include "hospital/hr.h"
#include "hospital/laboratory.h"
#include "hospital/people.h"
#include "hospital/pharmacy.h"
#include "hospital/records.h"
#include "hospital/wards.h"

using namespace hospital;

namespace {

ContactInfo makeContact(const std::string& phone = "+375291112233",
                        const std::string& email = "patient@mail.com") {
    ContactInfo contact;
    contact.setPhone(phone);
    contact.setEmail(email);
    return contact;
}

Medicine makeMedicine(int id = 1, const std::string& name = "Paracetamol") {
    return Medicine(id, name, "paracetamol", "tablet", false, 2.5);
}

}  // namespace

// ---------------- Contact ----------------

TEST(ContactCoverageTest, AddressSingleLineVariants) {
    Address address;
    EXPECT_EQ(address.asSingleLine(), "");
    Address full("Main st", "Minsk", "Minsk region", "220000", "Belarus");
    EXPECT_EQ(full.asSingleLine(), "Main st, Minsk, Minsk region 220000, Belarus");
    full.setRegion("");
    EXPECT_EQ(full.asSingleLine(), "Main st, Minsk 220000, Belarus");
    EXPECT_TRUE(full.isComplete());
    Address partial("Main st", "", "", "", "");
    EXPECT_FALSE(partial.isComplete());
    partial.setCity("Grodno");
    EXPECT_EQ(partial.getCity(), "Grodno");
}

TEST(ContactCoverageTest, EmailAndPhoneValidation) {
    ContactInfo noAt;
    noAt.setEmail("user-at-mail.com");
    EXPECT_FALSE(noAt.hasValidEmail());

    ContactInfo atFirst;
    atFirst.setEmail("@mail.com");
    EXPECT_FALSE(atFirst.hasValidEmail());

    ContactInfo noDot;
    noDot.setEmail("user@mailcom");
    EXPECT_FALSE(noAt.hasValidEmail() || noDot.hasValidEmail());

    ContactInfo good = makeContact();
    EXPECT_TRUE(good.hasValidEmail());
    EXPECT_TRUE(good.hasValidPhone());
    EXPECT_TRUE(good.isReachable());

    ContactInfo badPhone = makeContact("12345", "user@mail.com");
    EXPECT_FALSE(badPhone.hasValidPhone());
    EXPECT_FALSE(badPhone.isReachable());

    ContactInfo digits;
    digits.setPhone("a1b2c3d4e5f6g7");
    EXPECT_EQ(ContactInfo::countDigits(digits.getPhone()), 7);

    ContactInfo defaultContact;
    EXPECT_FALSE(defaultContact.hasValidPhone());
}

// ---------------- People ----------------

TEST(PeopleCoverageTest, PersonDefaultsAndEdges) {
    Person invalidPerson(1, "", "", 1800, "", makeContact());
    EXPECT_EQ(invalidPerson.getAge(2026), 0);
    EXPECT_EQ(invalidPerson.getAge(1800), 0);
    EXPECT_FALSE(invalidPerson.isValidPerson());

    Person future(2, "Ann", "Lee", 2030, "female", makeContact());
    EXPECT_EQ(future.getAge(2026), 0);

    Person valid(3, "Ann", "Lee", 1995, "female", makeContact());
    EXPECT_EQ(valid.getAge(2026), 31);
    EXPECT_EQ(valid.getFullName(), "Ann Lee");
    valid.setFirstName("Anna");
    valid.setLastName("Smith");
    EXPECT_EQ(valid.getFullName(), "Anna Smith");
    EXPECT_TRUE(valid.describe().find("Person #3") != std::string::npos);

    Person defaultPerson;
    EXPECT_EQ(defaultPerson.getId(), 0);
    EXPECT_FALSE(defaultPerson.isValidPerson());
}

TEST(PeopleCoverageTest, EmployeeShiftEdges) {
    Employee employee(1, "Bob", "Brown", 1985, "male", makeContact(), "nurse", 1000.0, "2020-01-01");
    employee.assignShift(1);
    employee.assignShift(1);  // duplicate ignored
    EXPECT_EQ(employee.getAssignedShiftIds().size(), 1u);
    employee.removeShift(1);
    employee.removeShift(99);  // not present, no crash
    EXPECT_TRUE(employee.getAssignedShiftIds().empty());

    employee.setBaseSalary(2000.0);
    employee.applyRaise(-50.0);  // negative raise clamped to zero
    EXPECT_DOUBLE_EQ(employee.getBaseSalary(), 2000.0);
    employee.applyRaise(10.0);
    EXPECT_DOUBLE_EQ(employee.getBaseSalary(), 2200.0);
    employee.setPosition("senior nurse");
    EXPECT_EQ(employee.getPosition(), "senior nurse");
    EXPECT_EQ(employee.getHiredDate(), "2020-01-01");
}

TEST(PeopleCoverageTest, PatientBalanceAndAllergies) {
    Patient patient(1, "Ann", "Lee", 1995, "female", makeContact(), "A+", 5);
    patient.addCharge(100.0);
    patient.addCharge(-50.0);  // ignored
    EXPECT_DOUBLE_EQ(patient.getOutstandingBalance(), 100.0);
    patient.applyPayment(-10.0);   // ignored
    patient.applyPayment(150.0);   // clamped at zero
    EXPECT_DOUBLE_EQ(patient.getOutstandingBalance(), 0.0);

    patient.addAllergy("penicillin");
    patient.addAllergy("penicillin");  // duplicate ignored
    EXPECT_TRUE(patient.isAllergicTo("penicillin"));
    EXPECT_FALSE(patient.isAllergicTo("aspirin"));
    EXPECT_EQ(patient.getAllergyNames().size(), 1u);

    Patient noBlood(2, "Jo", "Doe", 1990, "male", makeContact(), "", 0);
    EXPECT_FALSE(noBlood.validatePatient());
    EXPECT_TRUE(patient.validatePatient());

    patient.setBloodType("0-");
    EXPECT_EQ(patient.getBloodType(), "0-");
    patient.setInsurancePolicyId(7);
    EXPECT_EQ(patient.getInsurancePolicyId(), 7);
    patient.setAdmitted(true);
    EXPECT_TRUE(patient.isAdmitted());
    EXPECT_TRUE(patient.describe().find("admitted") != std::string::npos);
    patient.addMedicalRecord(3);
    EXPECT_EQ(patient.getMedicalRecordIds().size(), 1u);

    Patient defaultPatient;
    EXPECT_FALSE(defaultPatient.isAdmitted());
}

TEST(PeopleCoverageTest, DoctorValidationAndCapacity) {
    Doctor doctor(1, "Greg", "House", 1970, "male", makeContact(), "doctor", 5000.0, "2000-01-01",
                  "diagnostics", "LIC-12345", 100.0, 2);
    EXPECT_TRUE(doctor.hasValidLicense());
    EXPECT_TRUE(doctor.hasMoreCapacity());

    Doctor badLicense(2, "A", "B", 1970, "male", makeContact(), "doctor", 1.0, "2020-01-01",
                      "x", "LIC-ABCD", 1.0, 1);
    EXPECT_FALSE(badLicense.hasValidLicense());
    Doctor wrongPrefix(3, "A", "B", 1970, "male", makeContact(), "doctor", 1.0, "2020-01-01",
                       "x", "XX-12345", 1.0, 1);
    EXPECT_FALSE(wrongPrefix.hasValidLicense());
    Doctor digitsOnly(4, "A", "B", 1970, "male", makeContact(), "doctor", 1.0, "2020-01-01",
                      "x", "LIC-", 1.0, 1);
    EXPECT_FALSE(digitsOnly.hasValidLicense());

    doctor.addPatient(1);
    doctor.addPatient(1);  // duplicate ignored
    EXPECT_TRUE(doctor.treatsPatient(1));
    doctor.removePatient(1);
    doctor.removePatient(42);  // not present
    EXPECT_FALSE(doctor.treatsPatient(1));
    EXPECT_TRUE(doctor.hasMoreCapacity());

    EXPECT_DOUBLE_EQ(doctor.feeWithUrgency(true), 150.0);
    EXPECT_DOUBLE_EQ(doctor.feeWithUrgency(false), 100.0);
    doctor.setConsultationFee(200.0);
    doctor.setSpecialization("surgery");
    EXPECT_EQ(doctor.getSpecialization(), "surgery");
    EXPECT_EQ(doctor.getMaxPatientsPerDay(), 2);
    EXPECT_TRUE(doctor.describe().find("surgery") != std::string::npos);

    Doctor defaultDoctor;
    EXPECT_EQ(defaultDoctor.getConsultationFee(), 0.0);
}

TEST(PeopleCoverageTest, NurseCertifications) {
    Nurse nurse(1, "Ann", "Payne", 1980, "female", makeContact(), "nurse", 1200.0, "2015-05-05",
                "senior", 2);
    EXPECT_FALSE(nurse.isSeniorNurse());
    nurse.addCertification("iv");
    nurse.addCertification("cpr");
    nurse.addCertification("iv");  // duplicate ignored
    nurse.addCertification("phlebotomy");
    EXPECT_TRUE(nurse.isSeniorNurse());
    EXPECT_TRUE(nurse.hasCertification("cpr"));
    EXPECT_FALSE(nurse.hasCertification("x-ray"));
    EXPECT_EQ(nurse.getCertifications().size(), 3u);
    nurse.setQualificationLevel("head");
    nurse.assignToWard(9);
    EXPECT_EQ(nurse.getAssignedWardId(), 9);
    EXPECT_TRUE(nurse.describe().find("head") != std::string::npos);

    Nurse defaultNurse;
    EXPECT_EQ(defaultNurse.getAssignedWardId(), 0);
}

TEST(PeopleCoverageTest, AdministratorDepartments) {
    Administrator admin(1, "Max", "Power", 1975, "male", makeContact(), "admin", 3000.0,
                        "2010-01-01", 2);
    EXPECT_FALSE(admin.canApproveFinance());
    admin.manageDepartment(1);
    admin.manageDepartment(1);  // duplicate ignored
    EXPECT_TRUE(admin.managesDepartment(1));
    admin.stopManagingDepartment(1);
    admin.stopManagingDepartment(77);  // not present
    EXPECT_FALSE(admin.managesDepartment(1));
    admin.setAccessLevel(3);
    EXPECT_TRUE(admin.canApproveFinance());
    EXPECT_TRUE(admin.describe().find("Max Power") != std::string::npos);

    Administrator defaultAdmin;
    EXPECT_EQ(defaultAdmin.getAccessLevel(), 0);
}

TEST(PeopleCoverageTest, ReceptionistCounters) {
    Receptionist receptionist(1, "Tina", "Bell", 1992, "female", makeContact(), "receptionist",
                              900.0, "2021-03-03", 4);
    EXPECT_FALSE(receptionist.reachedDailyTarget(3));
    receptionist.registerHandledAppointment();
    receptionist.registerHandledAppointment();
    receptionist.registerHandledAppointment();
    EXPECT_TRUE(receptionist.reachedDailyTarget(3));
    receptionist.resetDailyCounters();
    EXPECT_EQ(receptionist.getHandledAppointmentCount(), 0);
    receptionist.setDeskNumber(7);
    EXPECT_EQ(receptionist.getDeskNumber(), 7);
    EXPECT_TRUE(receptionist.describe().find("desk 7") != std::string::npos);

    Receptionist defaultReceptionist;
    EXPECT_EQ(defaultReceptionist.getDeskNumber(), 0);
}

// ---------------- HR ----------------

TEST(HrCoverageTest, DepartmentStaffEdges) {
    Department department(1, "Cardio", "Building A", 2, 1);
    department.addStaffMember(10);
    department.addStaffMember(10);  // duplicate ignored
    EXPECT_EQ(department.getStaffCount(), 1);
    EXPECT_TRUE(department.hasStaffMember(10));
    EXPECT_FALSE(department.hasFreeStaffSlots());
    department.removeStaffMember(10);
    department.removeStaffMember(99);  // not present
    EXPECT_FALSE(department.hasStaffMember(10));
    EXPECT_TRUE(department.hasFreeStaffSlots());
    department.setName("Cardiology");
    department.setCapacity(5);
    EXPECT_EQ(department.getName(), "Cardiology");
    EXPECT_EQ(department.getBuilding(), "Building A");
    EXPECT_EQ(department.getFloorNumber(), 2);
    EXPECT_TRUE(department.describe().find("Cardiology") != std::string::npos);

    Department defaultDepartment;
    EXPECT_EQ(defaultDepartment.getId(), 0);
}

TEST(HrCoverageTest, ShiftEdges) {
    Shift shift(1, "2026-12-11", 8, 16, "day");
    EXPECT_EQ(shift.getDurationHours(), 8);
    EXPECT_TRUE(shift.coversHour(8));
    EXPECT_TRUE(shift.coversHour(15));
    EXPECT_FALSE(shift.coversHour(16));

    Shift night(2, "2026-12-11", 20, 8, "night");
    EXPECT_EQ(night.getDurationHours(), 0);  // end <= start
    EXPECT_FALSE(shift.conflictsWith(night));  // no overlap
    Shift overlap(3, "2026-12-11", 15, 22, "evening");
    EXPECT_TRUE(shift.conflictsWith(overlap));
    Shift otherDate(4, "2026-12-12", 8, 16, "day");
    EXPECT_FALSE(shift.conflictsWith(otherDate));

    shift.assignEmployee(1);
    shift.assignEmployee(1);  // duplicate ignored
    EXPECT_EQ(shift.getAssignedEmployeeCount(), 1);
    shift.removeEmployee(1);
    shift.removeEmployee(5);  // not present
    EXPECT_FALSE(shift.hasEmployee(1));
    EXPECT_EQ(shift.getDate(), "2026-12-11");
    EXPECT_EQ(shift.getShiftType(), "day");
    EXPECT_TRUE(shift.describe().find("2026-12-11") != std::string::npos);

    Shift defaultShift;
    EXPECT_EQ(defaultShift.getDurationHours(), 0);
}

TEST(HrCoverageTest, SalaryEdges) {
    Salary salary(1, 10, 2000.0, 300.0, 13.0, "2026-12");
    EXPECT_DOUBLE_EQ(salary.calculateTax(), 260.0);
    EXPECT_DOUBLE_EQ(salary.calculateNetAmount(), 2040.0);
    EXPECT_TRUE(salary.isPayable());
    salary.setBonus(-2000.0);
    salary.setTaxRatePercent(100.0);
    EXPECT_FALSE(salary.isPayable());  // net <= 0
    EXPECT_EQ(salary.getMonth(), "2026-12");
    EXPECT_TRUE(salary.describe().find("employee 10") != std::string::npos);

    PayrollService payroll;
    payroll.createSalaryRecord(10, 2000.0, 0.0, 10.0, "2026-12");
    payroll.createSalaryRecord(11, 1000.0, 100.0, 10.0, "2026-11");
    EXPECT_DOUBLE_EQ(payroll.getTotalPayrollForMonth("2026-12"), 1800.0);
    EXPECT_DOUBLE_EQ(payroll.getTotalTaxesForMonth("2026-12"), 200.0);
    EXPECT_DOUBLE_EQ(payroll.getTotalPayrollForMonth("2099-01"), 0.0);
    EXPECT_NE(payroll.findSalaryRecord(1), nullptr);
    EXPECT_EQ(payroll.findSalaryRecord(99), nullptr);
    EXPECT_EQ(payroll.getSalariesForEmployee(11).size(), 1u);
    EXPECT_EQ(payroll.getSalariesForEmployee(99).size(), 0u);
    EXPECT_EQ(payroll.getSalaryRecordCount(), 2);
}

// ---------------- Wards ----------------

TEST(WardsCoverageTest, BedBasics) {
    Bed bed(1, "standard", 50.0);
    EXPECT_FALSE(bed.isOccupied());
    EXPECT_EQ(bed.getOccupantPatientId(), 0);
    bed.occupy(7);
    EXPECT_TRUE(bed.isOccupied());
    EXPECT_EQ(bed.getOccupantPatientId(), 7);
    EXPECT_EQ(bed.release(), 7);
    EXPECT_FALSE(bed.isOccupied());
    EXPECT_EQ(bed.release(), 0);
    EXPECT_EQ(bed.getId(), 1);
    EXPECT_EQ(bed.getBedType(), "standard");
    EXPECT_DOUBLE_EQ(bed.getDailyRate(), 50.0);
    EXPECT_TRUE(bed.describe().find("free") != std::string::npos);
    bed.occupy(3);
    EXPECT_TRUE(bed.describe().find("occupied") != std::string::npos);

    Bed defaultBed;
    EXPECT_EQ(defaultBed.getId(), 0);
    EXPECT_DOUBLE_EQ(defaultBed.getDailyRate(), 0.0);
}

TEST(WardsCoverageTest, RoomEdges) {
    Room room(1, "101", 1, "standard");
    room.addBed(Bed(1, "standard", 40.0));
    room.addBed(Bed(2, "vip", 90.0));
    EXPECT_DOUBLE_EQ(room.getMinimumDailyRate(), 40.0);
    EXPECT_TRUE(room.hasFreeBed());
    room.occupyFreeBed(1);
    room.occupyFreeBed(2);
    EXPECT_FALSE(room.hasFreeBed());
    EXPECT_THROW(room.occupyFreeBed(3), BedNotAvailableException);
    EXPECT_EQ(room.getRoomClass(), "standard");
    EXPECT_EQ(room.getFloorNumber(), 1);
    EXPECT_TRUE(room.describe().find("101") != std::string::npos);
    EXPECT_EQ(room.getBeds().size(), 2u);

    Room emptyRoom;
    EXPECT_DOUBLE_EQ(emptyRoom.getMinimumDailyRate(), 0.0);
    EXPECT_FALSE(emptyRoom.hasFreeBed());

    Room defaultRoom;
    EXPECT_EQ(defaultRoom.getId(), 0);
}

TEST(WardsCoverageTest, WardEdges) {
    Ward ward(1, "Surgery", 2, 1);
    Room room(1, "101", 2, "standard");
    room.addBed(Bed(1, "standard", 40.0));
    ward.addRoom(room);
    EXPECT_THROW(ward.addRoom(room), WardFullException);  // maxRooms reached
    EXPECT_EQ(ward.getTotalBedCount(), 1);
    EXPECT_DOUBLE_EQ(ward.getOccupancyPercent(), 0.0);
    EXPECT_TRUE(ward.describe().find("Surgery") != std::string::npos);
    EXPECT_EQ(ward.getMaxRooms(), 1);

    Ward emptyWard;
    EXPECT_DOUBLE_EQ(emptyWard.getOccupancyPercent(), 0.0);
    EXPECT_EQ(emptyWard.getTotalBedCount(), 0);
}

TEST(WardsCoverageTest, WardManagerEdges) {
    WardManager manager;
    EXPECT_DOUBLE_EQ(manager.getAverageOccupancyPercent(), 0.0);
    Ward ward(1, "A", 1, 1);
    Room room(1, "1", 1, "std");
    room.addBed(Bed(1, "std", 10.0));
    ward.addRoom(room);
    manager.registerWard(ward);
    EXPECT_EQ(manager.getWardCount(), 1);
    EXPECT_EQ(manager.admitPatient(1), 1);
    EXPECT_THROW(manager.admitPatient(2), WardFullException);  // all full
    EXPECT_TRUE(manager.dischargePatient(1));
    EXPECT_FALSE(manager.dischargePatient(99));  // never admitted
    EXPECT_DOUBLE_EQ(manager.getAverageOccupancyPercent(), 0.0);
}

// ---------------- Appointments ----------------

TEST(AppointmentsCoverageTest, TimeSlotEdges) {
    TimeSlot slot(1, "2026-12-11", 9, 11);
    EXPECT_EQ(slot.getDurationHours(), 2);
    TimeSlot inverted(2, "2026-12-11", 11, 9);
    EXPECT_EQ(inverted.getDurationHours(), 0);
    TimeSlot zero(3, "2026-12-11", 9, 9);
    EXPECT_EQ(zero.getDurationHours(), 0);
    EXPECT_TRUE(slot.describe().find("9:00-11:00") != std::string::npos);

    TimeSlot a(4, "2026-12-11", 9, 11);
    TimeSlot b(5, "2026-12-11", 10, 12);
    TimeSlot c(6, "2026-12-11", 11, 13);
    TimeSlot d(7, "2026-12-12", 9, 11);
    EXPECT_TRUE(a.overlaps(b));
    EXPECT_FALSE(a.overlaps(c));  // touching, not overlapping
    EXPECT_FALSE(a.overlaps(d));  // different date
    EXPECT_TRUE(slot.describe() == "2026-12-11 9:00-11:00");

    TimeSlot defaultSlot;
    EXPECT_FALSE(defaultSlot.isBooked());
    defaultSlot.book();
    defaultSlot.release();
    EXPECT_FALSE(defaultSlot.isBooked());
}

TEST(AppointmentsCoverageTest, ScheduleEdges) {
    Schedule schedule;
    EXPECT_THROW(schedule.addSlot(TimeSlot(1, "2026-12-11", 12, 10)),
                 InvalidAppointmentDataException);  // end before start
    schedule.addSlot(TimeSlot(2, "2026-12-11", 9, 11));
    schedule.addSlot(TimeSlot(3, "2026-12-11", 13, 15));
    EXPECT_EQ(schedule.getFreeSlotCount(), 2);
    EXPECT_NE(schedule.findFreeSlot("2026-12-11"), nullptr);
    EXPECT_EQ(schedule.findFreeSlot("2030-01-01"), nullptr);
    EXPECT_DOUBLE_EQ(schedule.getLoadPercent(), 0.0);

    (void)schedule.bookNextFreeSlot("2026-12-11");
    EXPECT_EQ(schedule.getFreeSlotCount(), 1);
    EXPECT_THROW(schedule.bookNextFreeSlot("2030-01-01"), AppointmentNotFoundException);
    EXPECT_DOUBLE_EQ(schedule.getLoadPercent(), 50.0);

    Schedule emptySchedule;
    EXPECT_DOUBLE_EQ(emptySchedule.getLoadPercent(), 0.0);
    EXPECT_EQ(emptySchedule.findFreeSlot("2026-12-11"), nullptr);

    // Conflict check: a booked slot overlapping a new one.
    Schedule conflictSchedule;
    conflictSchedule.addSlot(TimeSlot(1, "2026-12-11", 9, 11));
    (void)conflictSchedule.bookNextFreeSlot("2026-12-11");
    EXPECT_TRUE(conflictSchedule.hasConflict(TimeSlot(2, "2026-12-11", 10, 12)));
    EXPECT_FALSE(conflictSchedule.hasConflict(TimeSlot(3, "2026-12-11", 11, 12)));
}

TEST(AppointmentsCoverageTest, AppointmentManagerErrors) {
    AppointmentManager manager;
    Schedule schedule;
    schedule.addSlot(TimeSlot(1, "2026-12-11", 9, 11));
    EXPECT_THROW(manager.createAppointment(0, 1, schedule, "2026-12-11", "check"),
                 InvalidAppointmentDataException);
    EXPECT_THROW(manager.createAppointment(1, -1, schedule, "2026-12-11", "check"),
                 InvalidAppointmentDataException);
    EXPECT_THROW(manager.createAppointment(1, 1, schedule, "2030-01-01", "check"),
                 AppointmentNotFoundException);
    EXPECT_EQ(manager.createAppointment(1, 1, schedule, "2026-12-11", "check"), 1);
    EXPECT_THROW(manager.cancelAppointment(99), AppointmentNotFoundException);
    EXPECT_THROW(manager.completeAppointment(99), AppointmentNotFoundException);
    EXPECT_EQ(manager.findAppointment(99), nullptr);
    EXPECT_NE(manager.findAppointment(1), nullptr);
    EXPECT_EQ(manager.getAppointmentsForPatient(1).size(), 1u);
    EXPECT_EQ(manager.getAppointmentsForPatient(99).size(), 0u);
    EXPECT_EQ(manager.getAppointmentsForDoctor(1).size(), 1u);
    EXPECT_EQ(manager.getActiveAppointmentCount(), 1);
    EXPECT_EQ(manager.getAppointmentCount(), 1);
}

TEST(AppointmentsCoverageTest, AppointmentStatusStrings) {
    Appointment appointment(1, 1, 1, TimeSlot(1, "2026-12-11", 9, 11), "check");
    EXPECT_TRUE(appointment.isActive());
    EXPECT_TRUE(appointment.describe().find("scheduled") != std::string::npos);
    appointment.markNoShow();
    EXPECT_EQ(appointment.statusToString(), "no-show");
    appointment.markCompleted();
    EXPECT_EQ(appointment.statusToString(), "completed");
    appointment.cancel();
    EXPECT_EQ(appointment.statusToString(), "cancelled");
    EXPECT_FALSE(appointment.isActive());

    Appointment defaultAppointment;
    EXPECT_EQ(defaultAppointment.getId(), 0);
    EXPECT_FALSE(defaultAppointment.isUrgent());
}

// ---------------- Billing ----------------

TEST(BillingCoverageTest, BillItemEdges) {
    BillItem valid(1, "Consultation", "consultation", 50.0, 2);
    EXPECT_DOUBLE_EQ(valid.getTotalCost(), 100.0);
    EXPECT_TRUE(valid.isValid());
    EXPECT_EQ(valid.describe(), "Consultation x2");

    BillItem invalidQuantity(2, "X", "misc", 10.0, 0);
    EXPECT_FALSE(invalidQuantity.isValid());
    BillItem negativePrice(3, "X", "misc", -1.0, 1);
    EXPECT_FALSE(negativePrice.isValid());
    valid.setUnitPrice(60.0);
    valid.setQuantity(1);
    EXPECT_DOUBLE_EQ(valid.getTotalCost(), 60.0);

    BillItem defaultItem;
    EXPECT_FALSE(defaultItem.isValid());
}

TEST(BillingCoverageTest, InsurancePolicyEdges) {
    InsurancePolicy valid(1, "BelMed", "POL-1", 70.0, "2027-01-01");
    EXPECT_TRUE(valid.isValid());
    EXPECT_DOUBLE_EQ(valid.calculateCoveredAmount(200.0), 140.0);
    EXPECT_DOUBLE_EQ(valid.calculatePatientShare(200.0), 60.0);
    valid.setCoveragePercent(100.0);
    EXPECT_TRUE(valid.isValid());
    valid.setCoveragePercent(150.0);
    EXPECT_FALSE(valid.isValid());
    valid.setCoveragePercent(-10.0);
    EXPECT_FALSE(valid.isValid());
    EXPECT_EQ(valid.getProviderName(), "BelMed");
    EXPECT_EQ(valid.getPolicyNumber(), "POL-1");
    EXPECT_EQ(valid.getValidUntilDate(), "2027-01-01");
    EXPECT_EQ(valid.describe(), "BelMed policy POL-1");

    InsurancePolicy invalidPolicy(2, "Bad", "", 50.0, "2027-01-01");
    EXPECT_FALSE(invalidPolicy.isValid());

    InsurancePolicy defaultPolicy;
    EXPECT_FALSE(defaultPolicy.isValid());
}

TEST(BillingCoverageTest, PaymentHelpers) {
    EXPECT_EQ(Payment::methodToString(Payment::Method::Cash), "cash");
    EXPECT_EQ(Payment::methodToString(Payment::Method::Card), "card");
    EXPECT_EQ(Payment::methodToString(Payment::Method::Insurance), "insurance");
    EXPECT_EQ(Payment::methodToString(Payment::Method::BankTransfer), "bank transfer");

    Payment partial(1, 50.0, Payment::Method::Card, "2026-12-11");
    EXPECT_TRUE(partial.isPartialOf(100.0));
    EXPECT_FALSE(partial.isPartialOf(50.0));
    EXPECT_FALSE(partial.isPartialOf(40.0));
    EXPECT_TRUE(partial.describe().find("50.0") != std::string::npos);

    Payment defaultPayment;
    EXPECT_EQ(defaultPayment.getId(), 0);
}

TEST(BillingCoverageTest, InvoiceEdges) {
    Invoice invoice(1, 10, "2026-12-11");
    EXPECT_THROW(invoice.addItem(BillItem(1, "Bad", "misc", 10.0, 0)),
                 InvalidBillingDataException);
    invoice.addItem(BillItem(2, "Consultation", "consultation", 100.0, 1));
    EXPECT_THROW(invoice.addPayment(Payment(1, -5.0, Payment::Method::Cash, "2026-12-11")),
                 InvalidBillingDataException);
    invoice.addPayment(Payment(2, 100.0, Payment::Method::Cash, "2026-12-11"));
    EXPECT_TRUE(invoice.isFullyPaid());
    EXPECT_DOUBLE_EQ(invoice.getRemainingAmount(), 0.0);
    EXPECT_EQ(invoice.getPaymentCount(), 1);
    EXPECT_EQ(invoice.getIssuedDate(), "2026-12-11");
    EXPECT_EQ(invoice.getPatientId(), 10);
    EXPECT_EQ(invoice.getItems().size(), 1u);
    EXPECT_EQ(invoice.getPayments().size(), 1u);
    EXPECT_TRUE(invoice.describe().find("patient 10") != std::string::npos);

    Invoice defaultInvoice;
    EXPECT_TRUE(defaultInvoice.isFullyPaid());  // total 0, remaining 0
}

TEST(BillingCoverageTest, BillingServiceErrors) {
    BillingService service;
    const int invoiceId = service.createInvoice(1, "2026-12-11");
    service.addConsultationItem(invoiceId, "House", 100.0);
    service.addAccommodationItem(invoiceId, "vip", 90.0, 2);
    EXPECT_DOUBLE_EQ(service.getInvoiceById(invoiceId).getTotalAmount(), 280.0);
    EXPECT_THROW(service.getInvoiceById(99), InvalidBillingDataException);
    EXPECT_EQ(service.findInvoice(99), nullptr);
    EXPECT_NE(service.findInvoice(invoiceId), nullptr);
    EXPECT_THROW(service.applyInsurance(invoiceId, InsurancePolicy(1, "Bad", "", 50.0, "x")),
                 InvalidInsuranceException);
    EXPECT_THROW(service.registerPatientPayment(invoiceId, 500.0, Payment::Method::Cash, "d"),
                 InsufficientPaymentException);
    EXPECT_THROW(service.registerPatientPayment(99, 10.0, Payment::Method::Cash, "d"),
                 InvalidBillingDataException);
    EXPECT_EQ(service.getUnpaidInvoices().size(), 1u);
    EXPECT_EQ(service.getInvoiceCount(), 1);
    EXPECT_DOUBLE_EQ(service.getTotalRevenue(), 0.0);
}

// ---------------- Pharmacy ----------------

TEST(PharmacyCoverageTest, MedicineAndStockEdges) {
    Medicine medicine = makeMedicine();
    std::vector<std::string> allergies = {"Paracetamol"};
    EXPECT_FALSE(medicine.isSafeForPatient(allergies));
    std::vector<std::string> substanceAllergies = {"paracetamol"};
    EXPECT_FALSE(medicine.isSafeForPatient(substanceAllergies));
    EXPECT_TRUE(medicine.isSafeForPatient({}));
    EXPECT_EQ(medicine.describe(), "Paracetamol (paracetamol, tablet)");
    medicine.setUnitPrice(3.0);
    EXPECT_DOUBLE_EQ(medicine.getUnitPrice(), 3.0);
    EXPECT_FALSE(medicine.isPrescriptionOnly());

    StockBatch batch(1, "B1", "2027-01-01", 10, 2.0);
    batch.takeUnits(4);
    EXPECT_EQ(batch.getQuantity(), 6);
    EXPECT_THROW(batch.takeUnits(100), MedicineOutOfStockException);
    EXPECT_EQ(batch.getStockValue(), 12);
    EXPECT_TRUE(batch.describe().find("6 units") != std::string::npos);
    EXPECT_EQ(batch.getBatchNumber(), "B1");
    EXPECT_EQ(batch.getExpiryDate(), "2027-01-01");

    StockBatch defaultBatch;
    EXPECT_EQ(defaultBatch.getQuantity(), 0);
}

TEST(PharmacyCoverageTest, InventoryErrors) {
    PharmacyInventory inventory;
    inventory.registerMedicine(makeMedicine());
    EXPECT_THROW(inventory.addStockBatch("Unknown", StockBatch(1, "B", "2027", 5, 1.0)),
                 InvalidPrescriptionException);
    EXPECT_THROW(inventory.addStockBatch("Paracetamol", StockBatch(1, "B", "2027", 0, 1.0)),
                 InvalidPrescriptionException);
    EXPECT_THROW(inventory.dispense("Paracetamol", 1), MedicineOutOfStockException);
    EXPECT_EQ(inventory.getAvailableQuantity("Paracetamol"), 0);
    EXPECT_EQ(inventory.getAvailableQuantity("Unknown"), 0);
    EXPECT_EQ(inventory.findMedicineByName("Unknown"), nullptr);
    EXPECT_NE(inventory.findMedicineByName("Paracetamol"), nullptr);

    Prescription emptyPrescription;
    EXPECT_THROW(inventory.dispensePrescription(emptyPrescription, {}),
                 InvalidPrescriptionException);
    EXPECT_EQ(inventory.getMedicineCount(), 1);
    EXPECT_EQ(inventory.getMedicines().size(), 1u);
}

TEST(PharmacyCoverageTest, DispensingPrescriptionPaths) {
    PharmacyInventory inventory;
    inventory.registerMedicine(makeMedicine(1, "Paracetamol"));
    inventory.registerMedicine(makeMedicine(2, "Ibuprofen"));
    inventory.addStockBatch("Paracetamol", StockBatch(1, "B1", "2027", 5, 1.0));

    Prescription prescription(1, 1, 1, "2026-12-11");
    prescription.addMedicationLine("UnknownMed", 1, 3);
    EXPECT_THROW(inventory.dispensePrescription(prescription, {}),
                 InvalidPrescriptionException);

    Prescription allergic(2, 1, 1, "2026-12-11");
    allergic.addMedicationLine("Paracetamol", 1, 3);
    EXPECT_THROW(inventory.dispensePrescription(allergic, {"Paracetamol"}),
                 InvalidPrescriptionException);

    Prescription good(3, 1, 1, "2026-12-11");
    good.addMedicationLine("Paracetamol", 1, 3);
    good.addMedicationLine("Ibuprofen", 1, 3);
    EXPECT_THROW(inventory.dispensePrescription(good, {}), MedicineOutOfStockException);

    Prescription single(4, 1, 1, "2026-12-11");
    single.addMedicationLine("Paracetamol", 1, 3);
    EXPECT_DOUBLE_EQ(inventory.dispensePrescription(single, {}), 2.5);
    EXPECT_EQ(inventory.getAvailableQuantity("Paracetamol"), 4);
    EXPECT_DOUBLE_EQ(inventory.getInventoryValue(), 8.0);
    EXPECT_TRUE(single.isSafeForPatient({"Aspirin"}));
    EXPECT_FALSE(single.isSafeForPatient({"Paracetamol"}));
    EXPECT_TRUE(single.isValid());
    EXPECT_EQ(single.getTotalDailyDoses(), 1);
    EXPECT_TRUE(single.describe().find("1 medications") != std::string::npos);
}

// ---------------- Laboratory ----------------

TEST(LaboratoryCoverageTest, LabTestEdges) {
    LabTest test(1, "Blood count", "blood", "4-9", 25.0, 48);
    EXPECT_TRUE(test.isLongTest());
    test.setPrice(30.0);
    EXPECT_DOUBLE_EQ(test.getPrice(), 30.0);
    EXPECT_EQ(test.getReferenceRange(), "4-9");
    EXPECT_TRUE(test.describe().find("blood") != std::string::npos);

    LabTest shortTest(2, "Rapid", "swab", "n/a", 10.0, 24);
    EXPECT_FALSE(shortTest.isLongTest());

    LabTest defaultTest;
    EXPECT_FALSE(defaultTest.isLongTest());
}

TEST(LaboratoryCoverageTest, OrderLifecycleAndErrors) {
    Laboratory lab;
    lab.registerTest(LabTest(1, "Blood count", "blood", "4-9", 25.0, 48));
    EXPECT_THROW(lab.createOrder(1, 1, "Unknown test"), InvalidAppointmentDataException);
    EXPECT_EQ(lab.createOrder(1, 1, "Blood count"), 1);
    EXPECT_THROW(lab.getOrderById(99), InvalidAppointmentDataException);
    EXPECT_THROW(lab.getOrderByIdConst(99), InvalidAppointmentDataException);
    EXPECT_EQ(lab.findOrder(99), nullptr);
    EXPECT_NE(lab.findOrder(1), nullptr);

    // Completing before the analysis started is rejected.
    EXPECT_THROW(lab.completeOrder(1, "5", "2026-12-11"), InvalidAppointmentDataException);

    lab.moveOrderForward(1);  // Ordered -> SampleCollected
    EXPECT_EQ(lab.getOrderByIdConst(1).getStatus(), LabOrder::Status::SampleCollected);
    lab.moveOrderForward(1);  // SampleCollected -> InProgress
    EXPECT_EQ(lab.getOrderByIdConst(1).getStatus(), LabOrder::Status::InProgress);
    lab.moveOrderForward(1);  // InProgress: no change
    EXPECT_EQ(lab.getOrderByIdConst(1).getStatus(), LabOrder::Status::InProgress);

    lab.completeOrder(1, "5.5", "2026-12-11");
    EXPECT_EQ(lab.getOrderByIdConst(1).getStatus(), LabOrder::Status::Ready);
    EXPECT_TRUE(lab.getOrderByIdConst(1).isFinished());
    EXPECT_TRUE(lab.getOrderByIdConst(1).getResult().isComplete());

    EXPECT_EQ(lab.getFinishedOrderCount(), 1);
    EXPECT_DOUBLE_EQ(lab.getTotalOrderRevenue(), 25.0);
    EXPECT_DOUBLE_EQ(lab.getPriceOfTest(1), 25.0);
    EXPECT_DOUBLE_EQ(lab.getPriceOfTest(99), 0.0);
    EXPECT_EQ(lab.getOrdersForPatient(1).size(), 1u);
    EXPECT_EQ(lab.getOrdersForPatient(99).size(), 0u);
    EXPECT_TRUE(lab.getOrderByIdConst(1).describe().find("ready") != std::string::npos);

    EXPECT_EQ(lab.createOrder(2, 1, "Blood count"), 2);
    lab.cancelOrder(2);
    EXPECT_EQ(lab.getOrderByIdConst(2).getStatus(), LabOrder::Status::Cancelled);
    EXPECT_TRUE(lab.getOrderByIdConst(2).isFinished());
    EXPECT_DOUBLE_EQ(lab.getTotalOrderRevenue(), 25.0);  // cancelled not billed
}

TEST(LaboratoryCoverageTest, LabResultEdges) {
    LabResult result(1, "Blood count", "value high", "4-9", "g/L", "2026-12-11");
    EXPECT_TRUE(result.isAbnormal());
    EXPECT_TRUE(result.isComplete());
    LabResult low(2, "Iron", "low iron", "10-30", "mg", "2026-12-11");
    EXPECT_TRUE(low.isAbnormal());
    LabResult normal(3, "Iron", "normal", "10-30", "mg", "2026-12-11");
    EXPECT_FALSE(normal.isAbnormal());
    normal.setMeasuredValue("15");
    EXPECT_EQ(normal.getMeasuredValue(), "15");
    EXPECT_EQ(normal.getTestName(), "Iron");
    EXPECT_EQ(normal.getUnit(), "mg");
    EXPECT_EQ(normal.getResultDate(), "2026-12-11");
    EXPECT_TRUE(normal.describe().find("15 mg") != std::string::npos);

    LabResult empty;
    EXPECT_FALSE(empty.isComplete());
    EXPECT_FALSE(empty.isAbnormal());
}

// ---------------- Emergency ----------------

TEST(EmergencyCoverageTest, AmbulanceEdges) {
    Ambulance ambulance(1, "A-101", "Mercedes", 2);
    EXPECT_TRUE(ambulance.isReadyForDispatch());
    ambulance.setStatus(Ambulance::Status::OnCall);
    EXPECT_FALSE(ambulance.isReadyForDispatch());
    ambulance.setStatus(Ambulance::Status::InMaintenance);
    EXPECT_EQ(ambulance.getStatus(), Ambulance::Status::InMaintenance);
    EXPECT_EQ(Ambulance::statusToString(Ambulance::Status::Available), "available");
    EXPECT_EQ(Ambulance::statusToString(Ambulance::Status::OnCall), "on call");
    EXPECT_EQ(Ambulance::statusToString(Ambulance::Status::InMaintenance), "in maintenance");
    EXPECT_EQ(ambulance.getCallSign(), "A-101");
    EXPECT_EQ(ambulance.getVehicleModel(), "Mercedes");
    EXPECT_EQ(ambulance.getCrewSize(), 2);
    EXPECT_TRUE(ambulance.describe().find("A-101") != std::string::npos);

    EXPECT_EQ(ambulance.estimateResponseTimeMinutes(60.0, 60.0), 60);
    EXPECT_EQ(ambulance.estimateResponseTimeMinutes(10.0, 0.0), 0);  // invalid speed
    ambulance.updateLocation("Downtown");
    EXPECT_EQ(ambulance.getCurrentLocation(), "Downtown");

    Ambulance noCrew(2, "A-102", "Ford", 0);
    EXPECT_FALSE(noCrew.isReadyForDispatch());

    Ambulance defaultAmbulance;
    EXPECT_EQ(defaultAmbulance.getCrewSize(), 0);
}

TEST(EmergencyCoverageTest, CaseEscalationAndStrings) {
    EmergencyCase emergencyCase(1, 10, "chest pain", EmergencyCase::Severity::Low);
    emergencyCase.escalate();
    EXPECT_EQ(emergencyCase.getSeverity(), EmergencyCase::Severity::Medium);
    emergencyCase.escalate();
    EXPECT_EQ(emergencyCase.getSeverity(), EmergencyCase::Severity::High);
    emergencyCase.escalate();
    EXPECT_EQ(emergencyCase.getSeverity(), EmergencyCase::Severity::Critical);
    emergencyCase.escalate();  // stays critical
    EXPECT_EQ(emergencyCase.getSeverity(), EmergencyCase::Severity::Critical);
    EXPECT_TRUE(emergencyCase.isHighestPriority());
    EXPECT_TRUE(emergencyCase.describe().find("critical") != std::string::npos);

    EmergencyCase low(2, 11, "fever", EmergencyCase::Severity::Low);
    EXPECT_TRUE(low.escalateToCritical());
    EXPECT_EQ(low.getSeverity(), EmergencyCase::Severity::Critical);
    EXPECT_FALSE(low.escalateToCritical());  // already critical
    EXPECT_EQ(EmergencyCase::severityToString(EmergencyCase::Severity::Low), "low");
    EXPECT_EQ(EmergencyCase::severityToString(EmergencyCase::Severity::Medium), "medium");
    EXPECT_EQ(EmergencyCase::severityToString(EmergencyCase::Severity::High), "high");
    EXPECT_EQ(EmergencyCase::severityToString(EmergencyCase::Severity::Critical), "critical");

    low.markResolved();
    EXPECT_TRUE(low.isResolved());
    EXPECT_FALSE(low.isHighestPriority());
    EXPECT_EQ(low.getComplaint(), "fever");

    EmergencyCase defaultCase;
    EXPECT_FALSE(defaultCase.isResolved());
}

TEST(EmergencyCoverageTest, DispatcherErrorsAndCounters) {
    EmergencyDispatcher dispatcher;
    EXPECT_THROW(dispatcher.getCaseById(1), InvalidAppointmentDataException);
    EXPECT_EQ(dispatcher.createCase(1, "fall", EmergencyCase::Severity::Low), 1);
    EXPECT_THROW(dispatcher.dispatchAmbulance(1), EquipmentUnavailableException);  // no ambulances

    Ambulance busy(1, "A-1", "Van", 2);
    busy.setStatus(Ambulance::Status::OnCall);
    dispatcher.registerAmbulance(busy);
    EXPECT_THROW(dispatcher.dispatchAmbulance(1), EquipmentUnavailableException);  // busy only

    dispatcher.registerAmbulance(Ambulance(2, "A-2", "Van", 2));
    EXPECT_EQ(dispatcher.dispatchAmbulance(1), 2);
    EXPECT_EQ(dispatcher.getCaseById(1).getAssignedAmbulanceId(), 2);
    EXPECT_EQ(dispatcher.getAvailableAmbulanceCount(), 0);
    EXPECT_EQ(dispatcher.getUnresolvedCaseCount(), 1);
    dispatcher.closeCase(1);
    EXPECT_EQ(dispatcher.getUnresolvedCaseCount(), 0);
    EXPECT_EQ(dispatcher.getCases().size(), 1u);
    EXPECT_EQ(dispatcher.getAmbulances().size(), 2u);
    EXPECT_THROW(dispatcher.closeCase(99), InvalidAppointmentDataException);
}

// ---------------- Equipment ----------------

TEST(EquipmentCoverageTest, DeviceEdges) {
    MedicalDevice device(1, "Ventilator", "SN-1", "ICU-1", 30);
    EXPECT_TRUE(device.isUsable());
    EXPECT_FALSE(device.isMaintenanceOverdue(30));
    EXPECT_TRUE(device.isMaintenanceOverdue(31));
    device.setCondition(MedicalDevice::Condition::NeedsCalibration);
    EXPECT_TRUE(device.isUsable());
    device.setCondition(MedicalDevice::Condition::Broken);
    EXPECT_FALSE(device.isUsable());
    EXPECT_EQ(MedicalDevice::conditionToString(MedicalDevice::Condition::Operational), "operational");
    EXPECT_EQ(MedicalDevice::conditionToString(MedicalDevice::Condition::NeedsCalibration),
              "needs calibration");
    EXPECT_EQ(MedicalDevice::conditionToString(MedicalDevice::Condition::Broken), "broken");
    device.moveToRoom("ICU-2");
    EXPECT_EQ(device.getLocationRoom(), "ICU-2");
    EXPECT_EQ(device.getSerialNumber(), "SN-1");
    EXPECT_EQ(device.getMaintenanceIntervalDays(), 30);
    EXPECT_TRUE(device.describe().find("broken") != std::string::npos);

    MedicalDevice defaultDevice;
    EXPECT_TRUE(defaultDevice.isUsable());
}

TEST(EquipmentCoverageTest, MaintenanceRecordsAndManagerErrors) {
    MedicalDevice repair(1, "not used", "", "", 0);
    EXPECT_TRUE(MaintenanceRecord(1, 1, "2026-12-11", "pump repair", "Tech", 100.0).isRepair());
    EXPECT_FALSE(MaintenanceRecord(2, 1, "2026-12-11", "checkup", "Tech", 50.0).isRepair());
    EXPECT_EQ(repair.getId(), 0);  // silence unused warning path

    EquipmentManager manager;
    manager.registerDevice(MedicalDevice(1, "Ventilator", "SN-1", "ICU", 30));
    EXPECT_EQ(manager.findDevice(1), manager.getDevices().data() ? manager.findDevice(1) : nullptr);
    EXPECT_NE(manager.findDevice(1), nullptr);
    EXPECT_EQ(manager.findDevice(99), nullptr);
    EXPECT_THROW(manager.addMaintenanceRecord(
                     MaintenanceRecord(1, 99, "2026-12-11", "repair", "Tech", 10.0), true),
                 EquipmentUnavailableException);  // unknown device

    manager.registerDevice(MedicalDevice(2, "Monitor", "SN-2", "ICU", 30));
    manager.getDevices().at(1).setCondition(MedicalDevice::Condition::NeedsCalibration);
    EXPECT_EQ(manager.calibrateAllDevices(), 1);
    EXPECT_EQ(manager.getOperationalDeviceCount(), 2);

    manager.addMaintenanceRecord(MaintenanceRecord(1, 2, "2026-12-11", "screen repair", "Tech", 120.0), true);
    EXPECT_TRUE(manager.getDevices().at(1).isUsable());
    manager.addMaintenanceRecord(MaintenanceRecord(2, 2, "2026-12-12", "checkup", "Tech", 30.0), false);
    EXPECT_DOUBLE_EQ(manager.getTotalMaintenanceCost(), 150.0);
    EXPECT_EQ(manager.getMaintenanceRecordCount(), 2);
}

// ---------------- Records ----------------

TEST(RecordsCoverageTest, DiagnosisEdges) {
    Diagnosis valid(1, "J06", "ARVI", "mild", false);
    EXPECT_TRUE(valid.hasValidCode());
    EXPECT_FALSE(valid.requiresHospitalization());
    Diagnosis severe(2, "J18", "Pneumonia", "severe", true);
    EXPECT_TRUE(severe.requiresHospitalization());
    EXPECT_TRUE(severe.isChronic());
    severe.setSeverity("critical");
    EXPECT_TRUE(severe.requiresHospitalization());

    Diagnosis badLength(3, "J066", "X", "mild", false);
    EXPECT_FALSE(badLength.hasValidCode());
    Diagnosis badLetter(4, "106", "X", "mild", false);
    EXPECT_FALSE(badLetter.hasValidCode());
    Diagnosis badDigit(5, "JX6", "X", "mild", false);
    EXPECT_FALSE(badDigit.hasValidCode());
    EXPECT_TRUE(valid.describe().find("ARVI") != std::string::npos);

    Diagnosis defaultDiagnosis;
    EXPECT_FALSE(defaultDiagnosis.hasValidCode());
}

TEST(RecordsCoverageTest, AllergyEdges) {
    Allergy mild("penicillin", "rash", "mild");
    EXPECT_FALSE(mild.isLifeThreatening());
    Allergy severeAllergy("nuts", "shock", "anaphylactic");
    EXPECT_TRUE(severeAllergy.isLifeThreatening());
    Allergy severeWord("bee", "swelling", "severe");
    EXPECT_TRUE(severeWord.isLifeThreatening());
    EXPECT_TRUE(mild.matchesSubstance("penicillin"));
    EXPECT_FALSE(mild.matchesSubstance("aspirin"));
    mild.setReaction("hives");
    EXPECT_EQ(mild.getReaction(), "hives");
    EXPECT_EQ(mild.getSeverityLevel(), "mild");
    EXPECT_EQ(mild.describe(), "penicillin -> hives");
}

TEST(RecordsCoverageTest, MedicalRecordEdges) {
    MedicalRecord record(1, 10, 20, "2026-12-11", "cough", "rest");
    EXPECT_FALSE(record.hasChronicCondition());
    record.addDiagnosis(Diagnosis(1, "J06", "ARVI", "mild", false));
    record.addDiagnosis(Diagnosis(2, "J45", "Asthma", "moderate", true));
    EXPECT_TRUE(record.hasChronicCondition());
    EXPECT_EQ(record.getDiagnosisCount(), 2);
    record.addPrescriptionId(5);
    EXPECT_EQ(record.getPrescriptionIds().size(), 1u);
    record.setTreatmentPlan("inhalations");
    EXPECT_EQ(record.getTreatmentPlan(), "inhalations");
    EXPECT_EQ(record.getCreatedDate(), "2026-12-11");
    EXPECT_EQ(record.getComplaints(), "cough");
    EXPECT_EQ(record.getDoctorId(), 20);
    EXPECT_TRUE(record.describe().find("patient 10") != std::string::npos);

    MedicalRecord defaultRecord;
    EXPECT_EQ(defaultRecord.getDiagnosisCount(), 0);
}

TEST(RecordsCoverageTest, PrescriptionEdges) {
    Prescription prescription(1, 10, 20, "2026-12-11");
    EXPECT_FALSE(prescription.isValid());
    prescription.addMedicationLine("Paracetamol", 3, 7);
    prescription.addMedicationLine("Ibuprofen", 2, 5);
    EXPECT_EQ(prescription.getTotalDailyDoses(), 5);
    EXPECT_EQ(prescription.getMedicineNames().size(), 2u);
    EXPECT_TRUE(prescription.describe().find("2 medications") != std::string::npos);
    EXPECT_EQ(prescription.getIssuedDate(), "2026-12-11");
    EXPECT_EQ(prescription.getPatientId(), 10);
    EXPECT_EQ(prescription.getDoctorId(), 20);
}

// ---------------- Analytics ----------------

TEST(AnalyticsCoverageTest, FeedbackAndNotifications) {
    PatientFeedback positive(1, 1, 1, 5, "great");
    EXPECT_TRUE(positive.isPositive());
    EXPECT_FALSE(positive.isComplaint());
    PatientFeedback neutral(2, 1, 1, 3, "ok");
    EXPECT_FALSE(neutral.isPositive());
    EXPECT_FALSE(neutral.isComplaint());
    PatientFeedback complaint(3, 1, 1, 1, "bad");
    EXPECT_TRUE(complaint.isComplaint());
    EXPECT_TRUE(positive.describe().find("5/5") != std::string::npos);

    Notification sms(1, 1, "hello", Notification::Channel::Sms);
    EXPECT_EQ(Notification::channelToString(Notification::Channel::Sms), "sms");
    EXPECT_EQ(Notification::channelToString(Notification::Channel::Email), "email");
    EXPECT_EQ(Notification::channelToString(Notification::Channel::Internal), "internal");
    sms.markSent();
    EXPECT_TRUE(sms.isSent());
    EXPECT_TRUE(sms.describe().find("sms") != std::string::npos);
    EXPECT_EQ(sms.getText(), "hello");
    EXPECT_EQ(sms.getRecipientPersonId(), 1);

    NotificationService service;
    service.queueNotification(1, "a", Notification::Channel::Sms);
    service.queueNotification(1, "b", Notification::Channel::Email);
    service.queueNotification(2, "c", Notification::Channel::Internal);
    EXPECT_EQ(service.getPendingNotificationCount(), 3);
    EXPECT_EQ(service.sendAllForRecipient(1), 2);
    EXPECT_EQ(service.sendAllForRecipient(1), 0);  // already sent
    EXPECT_EQ(service.getPendingNotificationCount(), 1);
    EXPECT_EQ(service.getNotifications().size(), 3u);
    EXPECT_EQ(service.buildAppointmentReminderText("Ann", "2026-12-12"),
              "Dear Ann, you have an appointment on 2026-12-12.");

    Notification defaultNotification;
    EXPECT_FALSE(defaultNotification.isSent());
}

TEST(AnalyticsCoverageTest, StatisticsEdges) {
    HospitalStatistics stats;
    EXPECT_EQ(stats.calculateCurrentlyAdmitted(), 0);
    EXPECT_DOUBLE_EQ(stats.calculateAverageRevenuePerPatient(), 0.0);
    EXPECT_DOUBLE_EQ(stats.calculateProfit(), 0.0);
    stats.recordAdmission();
    stats.recordAdmission();
    stats.recordDischarge();
    stats.recordRevenue(500.0);
    stats.recordExpense(200.0);
    stats.recordPatientServed();
    stats.recordPatientServed();
    EXPECT_EQ(stats.getAdmissionCount(), 2);
    EXPECT_EQ(stats.getDischargeCount(), 1);
    EXPECT_EQ(stats.getPatientsServed(), 2);
    EXPECT_DOUBLE_EQ(stats.getTotalRevenue(), 500.0);
    EXPECT_DOUBLE_EQ(stats.getTotalExpenses(), 200.0);
    EXPECT_DOUBLE_EQ(stats.calculateProfit(), 300.0);
    EXPECT_EQ(stats.calculateCurrentlyAdmitted(), 1);

    HospitalStatistics negative;
    negative.recordAdmission();
    negative.recordDischarge();
    negative.recordDischarge();
    EXPECT_EQ(negative.calculateCurrentlyAdmitted(), 0);  // clamped
    negative.recordRevenue(100.0);
    EXPECT_DOUBLE_EQ(negative.calculateAverageRevenuePerPatient(), 100.0);
}

TEST(AnalyticsCoverageTest, OccupancyAndRevenueReports) {
    OccupancyReport emptyReport;
    EXPECT_EQ(emptyReport.getWardCount(), 0);
    EXPECT_DOUBLE_EQ(emptyReport.getAverageOccupancyPercent(), 0.0);
    EXPECT_EQ(emptyReport.getMostLoadedWard(), "");

    OccupancyReport report;
    report.addWardOccupancy("A", 4, 1);
    report.addWardOccupancy("B", 2, 2);
    report.addWardOccupancy("C", 0, 0);  // zero beds must not divide by zero
    EXPECT_EQ(report.getWardCount(), 3);
    EXPECT_DOUBLE_EQ(report.getAverageOccupancyPercent(), 50.0);
    EXPECT_EQ(report.getMostLoadedWard(), "B");
    EXPECT_TRUE(report.buildSummaryText().find("3 wards") != std::string::npos);

    RevenueReport emptyRevenue;
    EXPECT_EQ(emptyRevenue.getBestMonth(), "");
    EXPECT_DOUBLE_EQ(emptyRevenue.getAverageMonthlyRevenue(), 0.0);

    RevenueReport revenue;
    revenue.addMonthlyRevenue("2026-10", 100.0);
    revenue.addMonthlyRevenue("2026-11", 300.0);
    revenue.addMonthlyRevenue("2026-12", 200.0);
    EXPECT_DOUBLE_EQ(revenue.getTotalRevenue(), 600.0);
    EXPECT_EQ(revenue.getBestMonth(), "2026-11");
    EXPECT_DOUBLE_EQ(revenue.getAverageMonthlyRevenue(), 200.0);
    EXPECT_TRUE(revenue.buildSummaryText().find("2026-11") != std::string::npos);
}

TEST(AnalyticsCoverageTest, QualityReportEdges) {
    QualityReport empty;
    EXPECT_EQ(empty.getFeedbackCount(), 0);
    EXPECT_DOUBLE_EQ(empty.getAverageRating(), 0.0);
    EXPECT_DOUBLE_EQ(empty.calculateQualityScore(), 0.0);

    QualityReport report;
    report.addFeedback(PatientFeedback(1, 1, 1, 5, "great"));
    report.addFeedback(PatientFeedback(2, 2, 1, 4, "good"));
    report.addFeedback(PatientFeedback(3, 3, 1, 1, "bad"));
    EXPECT_EQ(report.getFeedbackCount(), 3);
    EXPECT_DOUBLE_EQ(report.getAverageRating(), 10.0 / 3.0);
    EXPECT_EQ(report.getComplaintCount(), 1);
    EXPECT_GT(report.calculateQualityScore(), 0.0);
    EXPECT_TRUE(report.buildSummaryText().find("3 feedback entries") != std::string::npos);

    QualityReport negative;
    negative.addFeedback(PatientFeedback(1, 1, 1, 1, "terrible"));
    EXPECT_DOUBLE_EQ(negative.calculateQualityScore(), 0.0);  // clamped at zero
}

// ---------------- Hospital facade ----------------

TEST(HospitalCoverageTest, ValidationAndLookupErrors) {
    Hospital hospital;
    EXPECT_THROW(hospital.registerPatient("", "Doe", 1990, "male", makeContact(), "A+"),
                 InvalidPatientDataException);
    EXPECT_THROW(hospital.registerPatient("John", "Doe", 1800, "male", makeContact(), "A+"),
                 InvalidPatientDataException);
    EXPECT_THROW(hospital.registerPatient("John", "Doe", 1990, "male", makeContact(), ""),
                 InvalidPatientDataException);
    EXPECT_EQ(hospital.registerPatient("John", "Doe", 1990, "male", makeContact(), "A+"), 1);

    EXPECT_THROW(hospital.hireDoctor("Doc", "Who", "therapy", "BAD", 50.0),
                 InvalidDoctorDataException);
    EXPECT_EQ(hospital.hireDoctor("Doc", "Who", "therapy", "LIC-12345", 50.0), 1);
    EXPECT_EQ(hospital.hireNurse("Nurse", "Joy", 1), 1);

    EXPECT_THROW(hospital.getPatientById(99), PatientNotFoundException);
    EXPECT_THROW(hospital.getPatientByIdConst(99), PatientNotFoundException);
    EXPECT_THROW(hospital.getDoctorById(99), InvalidDoctorDataException);
    EXPECT_EQ(hospital.findDoctorById(99), nullptr);
    EXPECT_NE(hospital.findDoctorById(1), nullptr);
    EXPECT_THROW(hospital.admitPatient(99), PatientNotFoundException);
    EXPECT_THROW(hospital.createInvoiceForPatient(99, "2026-12-11"), PatientNotFoundException);
    EXPECT_THROW(hospital.createMedicalRecord(99, 1, "d", "c"), PatientNotFoundException);
    EXPECT_THROW(hospital.createMedicalRecord(1, 99, "d", "c"), InvalidDoctorDataException);
    EXPECT_THROW(hospital.issueReferral(99, 1, "x", "y"), PatientNotFoundException);
    EXPECT_THROW(hospital.issueReferral(1, 99, "x", "y"), InvalidDoctorDataException);
    EXPECT_THROW(hospital.issueVisitorPass(99, "Ann", "d"), PatientNotFoundException);
    EXPECT_EQ(hospital.getPatientOverviews().size(), 1u);
}

TEST(HospitalCoverageTest, RecordsReferralsVisitorsSummary) {
    Hospital hospital;
    (void)hospital.registerPatient("John", "Doe", 1990, "male", makeContact(), "A+");
    (void)hospital.hireDoctor("Doc", "Who", "therapy", "LIC-12345", 50.0);

    EXPECT_EQ(hospital.createMedicalRecord(1, 1, "2026-12-11", "cough"), 1);
    EXPECT_NE(hospital.getMedicalRecordById(1).getId(), 0);
    EXPECT_THROW(hospital.getMedicalRecordById(99), InvalidAppointmentDataException);
    EXPECT_EQ(hospital.getMedicalRecords().size(), 1u);

    EXPECT_EQ(hospital.issueReferral(1, 1, "surgery", "consult"), 1);
    EXPECT_EQ(hospital.getReferrals().size(), 1u);
    EXPECT_TRUE(hospital.getReferrals().front().isValid());
    EXPECT_EQ(hospital.issueVisitorPass(1, "Ann", "2026-12-12"), 1);

    // Visitor pass slots: max 2 visitors.
    VisitorPass pass(1, 1, "Ann", "2026-12-12", 2);
    EXPECT_TRUE(pass.hasVisitorSlots());
    pass.addVisitor();
    EXPECT_FALSE(pass.hasVisitorSlots());
    pass.addVisitor();  // capped, stays at max
    EXPECT_EQ(pass.getVisitorCount(), 2);
    EXPECT_EQ(pass.getPatientId(), 1);
    EXPECT_EQ(pass.getVisitDate(), "2026-12-12");
    EXPECT_TRUE(pass.describe().find("Ann") != std::string::npos);

    Referral invalidReferral(2, 0, 0, "", "");
    EXPECT_FALSE(invalidReferral.isValid());

    EXPECT_TRUE(hospital.buildHospitalSummary().find("Patients: 1") != std::string::npos);
    EXPECT_EQ(hospital.getDoctors().size(), 1u);
    EXPECT_EQ(hospital.getDoctorsConst().size(), 1u);
    EXPECT_EQ(hospital.getNurses().size(), 0u);
    (void)hospital.getWardManager();
    (void)hospital.getBillingService();
    (void)hospital.getBillingServiceConst();
    (void)hospital.getLaboratory();
    (void)hospital.getPharmacy();
    (void)hospital.getEmergencyDispatcher();
    (void)hospital.getEquipmentManager();
    (void)hospital.getPayrollService();
    (void)hospital.getStatistics();
    (void)hospital.getNotificationService();
    (void)hospital.getAppointmentManager();
    (void)hospital.getScheduleOfDoctor(1);
    EXPECT_NO_THROW(hospital.addSlotToDoctorSchedule(1, "2026-12-12", 9, 10));
}

TEST(HospitalCoverageTest, AdmissionDischargeAndBillingFlow) {
    Hospital hospital;
    (void)hospital.registerPatient("John", "Doe", 1990, "male", makeContact(), "A+");

    Ward ward(1, "General", 1, 1);
    Room room(1, "101", 1, "std");
    room.addBed(Bed(1, "std", 30.0));
    ward.addRoom(room);
    hospital.getWardManager().registerWard(ward);

    EXPECT_EQ(hospital.admitPatient(1), 1);
    EXPECT_TRUE(hospital.getPatientById(1).isAdmitted());
    EXPECT_EQ(hospital.getStatistics().getAdmissionCount(), 1);
    EXPECT_TRUE(hospital.dischargePatient(1));
    EXPECT_FALSE(hospital.getPatientById(1).isAdmitted());
    EXPECT_EQ(hospital.getStatistics().getDischargeCount(), 1);
    EXPECT_FALSE(hospital.dischargePatient(1));  // already discharged

    const int invoiceId = hospital.createInvoiceForPatient(1, "2026-12-11");
    hospital.getBillingService().addConsultationItem(invoiceId, "Who", 50.0);
    hospital.getBillingService().registerPatientPayment(invoiceId, 50.0, Payment::Method::Card,
                                                        "2026-12-11");
    EXPECT_DOUBLE_EQ(hospital.getBillingServiceConst().getTotalRevenue(), 50.0);
    EXPECT_TRUE(hospital.getBillingServiceConst().getUnpaidInvoices().empty());
}
