#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "hospital/hospital.h"

using namespace hospital;

namespace {

ContactInfo makeContact(const std::string& phone = "+375291112233",
                        const std::string& email = "test@example.com") {
    return ContactInfo(phone, email, "+375290000000",
                       Address("Main st 1", "Minsk", "Minsk region", "220000", "Belarus"));
}

}  // namespace

TEST(ContactTest, AddressFormatting) {
    Address address("Main st 1", "Minsk", "Minsk region", "220000", "Belarus");
    EXPECT_EQ(address.asSingleLine(), "Main st 1, Minsk, Minsk region 220000, Belarus");
    EXPECT_TRUE(address.isComplete());

    Address empty;
    EXPECT_FALSE(empty.isComplete());
    empty.setStreet("Street");
    empty.setCity("City");
    empty.setRegion("Region");
    EXPECT_TRUE(empty.isComplete());
    EXPECT_EQ(empty.getRegion(), "Region");
}

TEST(ContactTest, ContactValidation) {
    ContactInfo good("+375291112233", "test@example.com", "", {});
    EXPECT_TRUE(good.isReachable());
    EXPECT_TRUE(good.hasValidEmail());
    EXPECT_TRUE(good.hasValidPhone());

    good.setPhone("123");
    EXPECT_FALSE(good.hasValidPhone());

    good.setPhone("+375291112233");
    good.setEmail("broken-at-mail.com");
    EXPECT_FALSE(good.hasValidEmail());
    EXPECT_FALSE(good.isReachable());

    ContactInfo withAddress("+375291112233", "a@b.com", "+375290000000",
                            Address("Street", "City", "", "", ""));
    withAddress.updateAddress(Address("New", "NewCity", "", "", ""));
    EXPECT_EQ(withAddress.getAddress().getCity(), "NewCity");
    EXPECT_EQ(withAddress.getEmergencyPhone(), "+375290000000");
}

TEST(PeopleTest, PersonBasics) {
    Person person(1, "Anna", "Ivanova", 1991, "female", makeContact());
    EXPECT_EQ(person.getFullName(), "Anna Ivanova");
    EXPECT_EQ(person.getAge(2026), 35);
    EXPECT_TRUE(person.isValidPerson());
    EXPECT_EQ(person.describe(), "Person #1: Anna Ivanova");

    person.setFirstName("Updated");
    person.setLastName("Name");
    EXPECT_EQ(person.getFullName(), "Updated Name");

    Person invalid(2, "", "", 1800, "", makeContact());
    EXPECT_FALSE(invalid.isValidPerson());
    EXPECT_EQ(invalid.getAge(2026), 0);
    EXPECT_EQ(invalid.getAge(1900), 0);
}

TEST(PeopleTest, EmployeeShiftsAndRaise) {
    Employee employee(1, "Ivan", "Petrov", 1985, "male", makeContact(), "doctor", 1000.0, "2020-01-01");
    EXPECT_EQ(employee.describe(), "Employee #1: Ivan Petrov (doctor)");
    employee.assignShift(3);
    employee.assignShift(3);
    employee.assignShift(5);
    EXPECT_EQ(employee.getAssignedShiftIds().size(), 2u);
    EXPECT_TRUE(employee.hasShift(3));
    employee.removeShift(3);
    EXPECT_FALSE(employee.hasShift(3));
    employee.removeShift(42);

    employee.applyRaise(10.0);
    EXPECT_DOUBLE_EQ(employee.getBaseSalary(), 1100.0);
    employee.applyRaise(-5.0);
    EXPECT_DOUBLE_EQ(employee.getBaseSalary(), 1100.0);

    employee.setPosition("senior doctor");
    EXPECT_EQ(employee.getPosition(), "senior doctor");
}

TEST(PeopleTest, PatientBehaviors) {
    Patient patient(1, "Anna", "Ivanova", 1991, "female", makeContact(), "A+", 77);
    EXPECT_TRUE(patient.validatePatient());
    EXPECT_FALSE(patient.isAdmitted());
    EXPECT_EQ(patient.describe(), "Patient #1: Anna Ivanova [outpatient]");

    patient.addAllergy("Penicillin");
    patient.addAllergy("Penicillin");
    EXPECT_EQ(patient.getAllergyNames().size(), 1u);
    EXPECT_TRUE(patient.isAllergicTo("Penicillin"));

    patient.addMedicalRecord(11);
    patient.addMedicalRecord(12);
    EXPECT_EQ(patient.getMedicalRecordIds().size(), 2u);

    patient.addCharge(100.0);
    patient.addCharge(-5.0);
    EXPECT_DOUBLE_EQ(patient.getOutstandingBalance(), 100.0);
    patient.applyPayment(30.0);
    EXPECT_DOUBLE_EQ(patient.getOutstandingBalance(), 70.0);
    patient.applyPayment(-3.0);
    patient.applyPayment(200.0);
    EXPECT_DOUBLE_EQ(patient.getOutstandingBalance(), 0.0);

    patient.setAdmitted(true);
    EXPECT_TRUE(patient.isAdmitted());
    patient.setBloodType("B-");
    patient.setInsurancePolicyId(88);
    EXPECT_EQ(patient.getBloodType(), "B-");
    EXPECT_EQ(patient.getInsurancePolicyId(), 88);

    Patient invalidPatient(2, "", "", 1990, "", makeContact(), "", 0);
    EXPECT_FALSE(invalidPatient.validatePatient());
}

TEST(PeopleTest, DoctorBehaviors) {
    Doctor doctor(1, "Petr", "Smirnov", 1980, "male", makeContact(), "doctor", 2000.0, "2015-01-01",
                  "cardiology", "LIC-1001", 50.0, 2);
    EXPECT_TRUE(doctor.hasValidLicense());
    EXPECT_EQ(doctor.describe(), "Doctor #1: Petr Smirnov [cardiology]");
    EXPECT_DOUBLE_EQ(doctor.feeWithUrgency(true), 75.0);
    EXPECT_DOUBLE_EQ(doctor.feeWithUrgency(false), 50.0);
    EXPECT_TRUE(doctor.hasMoreCapacity());

    doctor.addPatient(10);
    doctor.addPatient(10);
    doctor.addPatient(11);
    EXPECT_EQ(doctor.getPatientIds().size(), 2u);
    EXPECT_TRUE(doctor.treatsPatient(10));
    EXPECT_FALSE(doctor.hasMoreCapacity());
    doctor.removePatient(10);
    doctor.removePatient(99);
    EXPECT_EQ(doctor.getPatientIds().size(), 1u);

    Doctor badLicense(2, "A", "B", 1980, "male", makeContact(), "doctor", 0, "",
                      "surgery", "XX-1", 10.0, 5);
    EXPECT_FALSE(badLicense.hasValidLicense());
    badLicense.setSpecialization("neurology");
    badLicense.setConsultationFee(30.0);
    EXPECT_EQ(badLicense.getSpecialization(), "neurology");
}

TEST(PeopleTest, NurseAdministratorReceptionist) {
    Nurse nurse(1, "Olga", "Sokolova", 1990, "female", makeContact(), "nurse", 900.0, "2018-01-01",
                "junior", 2);
    EXPECT_EQ(nurse.describe(), "Nurse #1: Olga Sokolova [junior]");
    EXPECT_FALSE(nurse.isSeniorNurse());
    nurse.addCertification("BLS");
    nurse.addCertification("BLS");
    nurse.addCertification("IV therapy");
    nurse.addCertification("first aid");
    EXPECT_TRUE(nurse.isSeniorNurse());
    EXPECT_TRUE(nurse.hasCertification("BLS"));
    EXPECT_FALSE(nurse.hasCertification("unknown"));
    nurse.assignToWard(7);
    nurse.setQualificationLevel("senior");
    EXPECT_EQ(nurse.getAssignedWardId(), 7);
    EXPECT_EQ(nurse.getQualificationLevel(), "senior");

    Administrator admin(2, "Mark", "Kuznetsov", 1975, "male", makeContact(), "admin", 1500.0,
                        "2010-01-01", 2);
    EXPECT_FALSE(admin.canApproveFinance());
    admin.setAccessLevel(4);
    EXPECT_TRUE(admin.canApproveFinance());
    admin.manageDepartment(1);
    admin.manageDepartment(1);
    admin.manageDepartment(2);
    EXPECT_EQ(admin.getManagedDepartmentIds().size(), 2u);
    EXPECT_TRUE(admin.managesDepartment(1));
    admin.stopManagingDepartment(1);
    admin.stopManagingDepartment(9);
    EXPECT_FALSE(admin.managesDepartment(1));

    Receptionist receptionist(3, "Elena", "Belova", 1995, "female", makeContact(), "reception",
                              700.0, "2021-01-01", 3);
    EXPECT_FALSE(receptionist.reachedDailyTarget(2));
    receptionist.registerHandledAppointment();
    receptionist.registerHandledAppointment();
    EXPECT_TRUE(receptionist.reachedDailyTarget(2));
    receptionist.resetDailyCounters();
    EXPECT_EQ(receptionist.getHandledAppointmentCount(), 0);
    receptionist.setDeskNumber(5);
    EXPECT_EQ(receptionist.getDeskNumber(), 5);
}

TEST(HrTest, DepartmentAndShift) {
    Department department(1, "Cardiology", "Building A", 2, 2);
    EXPECT_EQ(department.describe(), "Department #1: Cardiology (Building A)");
    EXPECT_TRUE(department.hasFreeStaffSlots());
    department.addStaffMember(1);
    department.addStaffMember(1);
    department.addStaffMember(2);
    EXPECT_EQ(department.getStaffCount(), 2u);
    EXPECT_FALSE(department.hasFreeStaffSlots());
    EXPECT_TRUE(department.hasStaffMember(1));
    department.removeStaffMember(1);
    EXPECT_FALSE(department.hasStaffMember(1));
    department.setName("Surgery");
    department.setCapacity(5);
    EXPECT_EQ(department.getName(), "Surgery");

    Shift shift(1, "2026-12-10", 8, 16, "day");
    EXPECT_EQ(shift.getDurationHours(), 8);
    EXPECT_TRUE(shift.coversHour(8));
    EXPECT_TRUE(shift.coversHour(15));
    EXPECT_FALSE(shift.coversHour(16));
    shift.assignEmployee(1);
    shift.assignEmployee(1);
    EXPECT_EQ(shift.getAssignedEmployeeCount(), 1u);
    EXPECT_TRUE(shift.hasEmployee(1));
    shift.removeEmployee(1);
    EXPECT_FALSE(shift.hasEmployee(1));

    Shift overlapping(2, "2026-12-10", 14, 22, "evening");
    EXPECT_TRUE(shift.conflictsWith(overlapping));
    Shift nonOverlapping(3, "2026-12-10", 16, 17, "short");
    EXPECT_FALSE(shift.conflictsWith(nonOverlapping));
    Shift otherDay(4, "2026-12-11", 8, 16, "day");
    EXPECT_FALSE(shift.conflictsWith(otherDay));
    EXPECT_EQ(shift.describe(), "Shift #1 on 2026-12-10 (day)");

    Shift emptyShift(5, "2026-12-12", 10, 10, "empty");
    EXPECT_EQ(emptyShift.getDurationHours(), 0);
}

TEST(HrTest, SalaryAndPayroll) {
    Salary salary(1, 10, 1000.0, 100.0, 13.0, "2026-12");
    EXPECT_DOUBLE_EQ(salary.calculateTax(), 130.0);
    EXPECT_DOUBLE_EQ(salary.calculateNetAmount(), 970.0);
    EXPECT_TRUE(salary.isPayable());
    salary.setBonus(0.0);
    salary.setTaxRatePercent(120.0);
    EXPECT_FALSE(salary.isPayable());
    EXPECT_EQ(salary.describe(), "Salary #1 for employee 10 (2026-12)");

    PayrollService payroll;
    const int salaryId = payroll.createSalaryRecord(10, 1000.0, 100.0, 13.0, "2026-12");
    payroll.createSalaryRecord(11, 2000.0, 0.0, 13.0, "2026-12");
    payroll.createSalaryRecord(10, 1000.0, 0.0, 13.0, "2026-11");
    EXPECT_EQ(payroll.getSalaryRecordCount(), 3);
    EXPECT_EQ(payroll.findSalaryRecord(salaryId)->getEmployeeId(), 10);
    EXPECT_EQ(payroll.findSalaryRecord(999), nullptr);
    EXPECT_EQ(payroll.getSalariesForEmployee(10).size(), 2u);
    EXPECT_DOUBLE_EQ(payroll.getTotalPayrollForMonth("2026-12"), 2710.0);
    EXPECT_DOUBLE_EQ(payroll.getTotalTaxesForMonth("2026-12"), 390.0);
    EXPECT_DOUBLE_EQ(payroll.getTotalPayrollForMonth("2020-01"), 0.0);
}

TEST(RecordsTest, DiagnosisAndAllergy) {
    Diagnosis valid(1, "I21", "Myocardial infarction", "critical", false);
    EXPECT_TRUE(valid.hasValidCode());
    EXPECT_TRUE(valid.requiresHospitalization());
    EXPECT_EQ(valid.describe(), "I21 Myocardial infarction (critical)");
    EXPECT_FALSE(valid.isChronic());

    Diagnosis bad(2, "X1", "Bad", "mild", true);
    EXPECT_FALSE(bad.hasValidCode());
    EXPECT_FALSE(bad.requiresHospitalization());
    bad.setSeverity("severe");
    EXPECT_TRUE(bad.requiresHospitalization());
    EXPECT_TRUE(bad.isChronic());

    Allergy mild("Dust", "sneezing", "mild");
    EXPECT_FALSE(mild.isLifeThreatening());
    EXPECT_TRUE(mild.matchesSubstance("Dust"));
    EXPECT_FALSE(mild.matchesSubstance("Pollen"));
    mild.setReaction("rash");
    EXPECT_EQ(mild.getReaction(), "rash");

    Allergy severe("Penicillin", "anaphylaxis", "anaphylactic");
    EXPECT_TRUE(severe.isLifeThreatening());
    EXPECT_EQ(severe.describe(), "Penicillin -> anaphylaxis");
}

TEST(RecordsTest, MedicalRecord) {
    MedicalRecord record(1, 10, 20, "2026-12-01", "headache", "rest");
    EXPECT_EQ(record.describe(), "Medical record #1 for patient 10");
    EXPECT_FALSE(record.hasChronicCondition());
    EXPECT_EQ(record.getDiagnosisCount(), 0);
    record.addDiagnosis(Diagnosis(1, "G43", "Migraine", "mild", true));
    record.addDiagnosis(Diagnosis(2, "J06", "Cold", "mild", false));
    EXPECT_TRUE(record.hasChronicCondition());
    EXPECT_EQ(record.getDiagnosisCount(), 2);
    record.addPrescriptionId(5);
    record.addPrescriptionId(6);
    EXPECT_EQ(record.getPrescriptionIds().size(), 2u);
    record.setTreatmentPlan("physiotherapy");
    EXPECT_EQ(record.getTreatmentPlan(), "physiotherapy");
    EXPECT_EQ(record.getCreatedDate(), "2026-12-01");
    EXPECT_EQ(record.getComplaints(), "headache");
}

TEST(RecordsTest, Prescription) {
    Prescription prescription(1, 10, 20, "2026-12-01");
    EXPECT_FALSE(prescription.isValid());
    EXPECT_EQ(prescription.getTotalDailyDoses(), 0);
    prescription.addMedicationLine("Aspirin", 3, 7);
    prescription.addMedicationLine("Paracetamol", 2, 5);
    EXPECT_TRUE(prescription.isValid());
    EXPECT_EQ(prescription.getTotalDailyDoses(), 5);
    EXPECT_EQ(prescription.getMedicineNames().size(), 2u);
    EXPECT_EQ(prescription.describe(), "Prescription #1 (2 medications)");

    std::vector<std::string> allergies = {"Penicillin"};
    EXPECT_TRUE(prescription.isSafeForPatient(allergies));
    prescription.addMedicationLine("Penicillin", 1, 5);
    EXPECT_FALSE(prescription.isSafeForPatient(allergies));
}

TEST(RecordsTest, LabResult) {
    LabResult result(1, "Hemoglobin", "high 180", "130-170", "g/l", "2026-12-01");
    EXPECT_TRUE(result.isComplete());
    EXPECT_TRUE(result.isAbnormal());
    EXPECT_EQ(result.describe(), "Hemoglobin: high 180 g/l");
    result.setMeasuredValue("normal 140");
    EXPECT_FALSE(result.isAbnormal());
    LabResult incomplete(2, "Glucose", "", "3.9-5.8", "mmol/l", "");
    EXPECT_FALSE(incomplete.isComplete());
}

TEST(AppointmentsTest, TimeSlot) {
    TimeSlot slot(1, "2026-12-15", 9, 10);
    EXPECT_FALSE(slot.isBooked());
    slot.book();
    EXPECT_TRUE(slot.isBooked());
    slot.release();
    EXPECT_FALSE(slot.isBooked());
    EXPECT_EQ(slot.getDurationHours(), 1);
    EXPECT_EQ(slot.describe(), "2026-12-15 9:00-10:00");

    TimeSlot same(2, "2026-12-15", 9, 11);
    EXPECT_TRUE(slot.overlaps(same));
    TimeSlot touching(3, "2026-12-15", 10, 11);
    EXPECT_FALSE(slot.overlaps(touching));
    TimeSlot otherDate(4, "2026-12-16", 9, 10);
    EXPECT_FALSE(slot.overlaps(otherDate));
    TimeSlot empty(5, "2026-12-15", 10, 10);
    EXPECT_EQ(empty.getDurationHours(), 0);
}

TEST(AppointmentsTest, AppointmentStatusFlow) {
    Appointment appointment(1, 10, 20, TimeSlot(1, "2026-12-15", 9, 10), "checkup", true);
    EXPECT_TRUE(appointment.isActive());
    EXPECT_TRUE(appointment.isUrgent());
    EXPECT_EQ(appointment.getStatus(), Appointment::Status::Scheduled);
    EXPECT_EQ(appointment.statusToString(), "scheduled");

    appointment.cancel();
    EXPECT_EQ(appointment.statusToString(), "cancelled");
    EXPECT_FALSE(appointment.isActive());
    appointment.markNoShow();
    EXPECT_EQ(appointment.statusToString(), "no-show");
    appointment.markCompleted();
    EXPECT_EQ(appointment.statusToString(), "completed");
    EXPECT_EQ(appointment.describe(), "Appointment #1 on 2026-12-15 9:00-10:00 [completed]");

    Appointment reschedulable(2, 10, 20, TimeSlot(2, "2026-12-15", 10, 11), "checkup", false);
    TimeSlot newSlot(3, "2026-12-16", 12, 13);
    reschedulable.reschedule(newSlot);
    EXPECT_FALSE(reschedulable.getSlot().isBooked());
    EXPECT_EQ(reschedulable.getSlot().getDate(), "2026-12-16");
    EXPECT_EQ(reschedulable.statusToString(), "scheduled");
}

TEST(AppointmentsTest, ScheduleBooking) {
    Schedule schedule;
    EXPECT_DOUBLE_EQ(schedule.getLoadPercent(), 0.0);
    schedule.addSlot(TimeSlot(1, "2026-12-15", 9, 10));
    schedule.addSlot(TimeSlot(2, "2026-12-15", 10, 11));
    EXPECT_EQ(schedule.getFreeSlotCount(), 2);
    EXPECT_DOUBLE_EQ(schedule.getLoadPercent(), 0.0);

    const TimeSlot booked = schedule.bookNextFreeSlot("2026-12-15");
    EXPECT_TRUE(booked.isBooked());
    EXPECT_EQ(schedule.getFreeSlotCount(), 1);
    EXPECT_DOUBLE_EQ(schedule.getLoadPercent(), 50.0);

    EXPECT_NE(schedule.findFreeSlot("2026-12-15"), nullptr);
    EXPECT_EQ(schedule.findFreeSlot("2026-12-20"), nullptr);
    EXPECT_THROW(schedule.bookNextFreeSlot("2026-12-20"), AppointmentNotFoundException);

    Schedule emptySchedule;
    EXPECT_THROW(emptySchedule.addSlot(TimeSlot(9, "2026-12-15", 11, 10)),
                 InvalidAppointmentDataException);
}

TEST(AppointmentsTest, AppointmentManagerFlow) {
    Schedule schedule;
    schedule.addSlot(TimeSlot(1, "2026-12-15", 9, 10));
    AppointmentManager manager;
    EXPECT_EQ(manager.getAppointmentCount(), 0);

    const int appointmentId = manager.createAppointment(10, 20, schedule, "2026-12-15", "checkup", false);
    EXPECT_EQ(manager.getAppointmentCount(), 1);
    EXPECT_EQ(manager.getActiveAppointmentCount(), 1);
    EXPECT_NE(manager.findAppointment(appointmentId), nullptr);
    EXPECT_EQ(manager.findAppointment(999), nullptr);
    EXPECT_EQ(manager.getAppointmentsForPatient(10).size(), 1u);
    EXPECT_EQ(manager.getAppointmentsForPatient(99).size(), 0u);
    EXPECT_EQ(manager.getAppointmentsForDoctor(20).size(), 1u);

    manager.completeAppointment(appointmentId);
    EXPECT_EQ(manager.getActiveAppointmentCount(), 0);
    EXPECT_THROW(manager.completeAppointment(999), AppointmentNotFoundException);
    EXPECT_THROW(manager.cancelAppointment(999), AppointmentNotFoundException);

    Schedule emptySchedule;
    EXPECT_THROW(manager.createAppointment(10, 20, emptySchedule, "2026-12-15", "checkup", false),
                 AppointmentNotFoundException);
    EXPECT_THROW(manager.createAppointment(0, 20, schedule, "2026-12-15", "checkup", false),
                 InvalidAppointmentDataException);
    EXPECT_THROW(manager.createAppointment(10, -1, schedule, "2026-12-15", "checkup", false),
                 InvalidAppointmentDataException);
}

TEST(WardsTest, BedRoomWard) {
    Bed bed(1, "standard", 30.0);
    EXPECT_FALSE(bed.isOccupied());
    bed.occupy(10);
    EXPECT_TRUE(bed.isOccupied());
    EXPECT_EQ(bed.getOccupantPatientId(), 10);
    EXPECT_EQ(bed.release(), 10);
    EXPECT_FALSE(bed.isOccupied());
    EXPECT_EQ(bed.describe(), "Bed #1 (standard) free");
    bed.occupy(11);
    EXPECT_EQ(bed.describe(), "Bed #1 (standard) occupied");
    bed.release();

    Room room(1, "201", 2, "standard");
    room.addBed(bed);
    room.addBed(Bed(2, "vip", 60.0));
    EXPECT_EQ(room.getFreeBedCount(), 2);
    EXPECT_TRUE(room.hasFreeBed());
    EXPECT_DOUBLE_EQ(room.getMinimumDailyRate(), 30.0);
    EXPECT_EQ(room.occupyFreeBed(10).getId(), 1);
    EXPECT_EQ(room.getFreeBedCount(), 1);
    EXPECT_EQ(room.describe(), "Room 201 (floor 2)");

    Room emptyRoom(2, "202", 2, "standard");
    EXPECT_DOUBLE_EQ(emptyRoom.getMinimumDailyRate(), 0.0);
    EXPECT_THROW(emptyRoom.occupyFreeBed(10), BedNotAvailableException);

    Ward ward(1, "Therapy", 2, 1);
    ward.addRoom(room);
    EXPECT_THROW(ward.addRoom(emptyRoom), WardFullException);
    EXPECT_EQ(ward.getTotalBedCount(), 2);
    EXPECT_EQ(ward.getOccupiedBedCount(), 1);
    EXPECT_DOUBLE_EQ(ward.getOccupancyPercent(), 50.0);
    EXPECT_EQ(ward.describe(), "Ward #1: Therapy");

    Ward noBeds(2, "Surgery", 3, 2);
    EXPECT_DOUBLE_EQ(noBeds.getOccupancyPercent(), 0.0);
}

TEST(WardsTest, WardManagerAdmission) {
    WardManager manager;
    EXPECT_DOUBLE_EQ(manager.getAverageOccupancyPercent(), 0.0);

    Ward ward(1, "Therapy", 2, 2);
    Room room(1, "201", 2, "standard");
    room.addBed(Bed(1, "standard", 30.0));
    room.addBed(Bed(2, "standard", 30.0));
    ward.addRoom(room);
    manager.registerWard(ward);

    EXPECT_EQ(manager.admitPatient(10), 1);
    EXPECT_EQ(manager.admitPatient(11), 2);
    EXPECT_THROW(manager.admitPatient(12), WardFullException);
    EXPECT_TRUE(manager.dischargePatient(10));
    EXPECT_FALSE(manager.dischargePatient(99));
    EXPECT_EQ(manager.getWardCount(), 1);
    EXPECT_DOUBLE_EQ(manager.getAverageOccupancyPercent(), 50.0);
}

TEST(BillingTest, BillItemAndInsurance) {
    BillItem item(1, "Consultation", "consultation", 50.0, 2);
    EXPECT_DOUBLE_EQ(item.getTotalCost(), 100.0);
    EXPECT_TRUE(item.isValid());
    EXPECT_EQ(item.describe(), "Consultation x2");
    item.setUnitPrice(20.0);
    item.setQuantity(3);
    EXPECT_DOUBLE_EQ(item.getTotalCost(), 60.0);

    BillItem invalid(2, "Broken", "consultation", -1.0, 0);
    EXPECT_FALSE(invalid.isValid());

    InsurancePolicy policy(1, "MedCare", "POL-77", 70.0, "2026-12-31");
    EXPECT_TRUE(policy.isValid());
    EXPECT_DOUBLE_EQ(policy.calculateCoveredAmount(100.0), 70.0);
    EXPECT_DOUBLE_EQ(policy.calculatePatientShare(100.0), 30.0);
    EXPECT_EQ(policy.describe(), "MedCare policy POL-77");

    InsurancePolicy bad(2, "BadCare", "", 150.0, "2026-12-31");
    EXPECT_FALSE(bad.isValid());
    bad.setCoveragePercent(50.0);
    EXPECT_DOUBLE_EQ(bad.calculateCoveredAmount(100.0), 50.0);
}

TEST(BillingTest, InvoiceAndPayments) {
    Invoice invoice(1, 10, "2026-12-10");
    invoice.addItem(BillItem(1, "Consultation", "consultation", 50.0, 1));
    invoice.addItem(BillItem(2, "Accommodation", "accommodation", 30.0, 2));
    EXPECT_DOUBLE_EQ(invoice.getTotalAmount(), 110.0);
    EXPECT_DOUBLE_EQ(invoice.getRemainingAmount(), 110.0);
    EXPECT_FALSE(invoice.isFullyPaid());
    EXPECT_THROW(invoice.addItem(BillItem(3, "Bad", "consultation", -1.0, 0)),
                 InvalidBillingDataException);
    EXPECT_THROW(invoice.addPayment(Payment(1, 0.0, Payment::Method::Cash, "2026-12-10")),
                 InvalidBillingDataException);

    invoice.addPayment(Payment(1, 60.0, Payment::Method::Cash, "2026-12-10"));
    EXPECT_DOUBLE_EQ(invoice.getRemainingAmount(), 50.0);
    EXPECT_EQ(invoice.getPaymentCount(), 1);
    EXPECT_FALSE(invoice.isFullyPaid());
    invoice.addPayment(Payment(2, 50.0, Payment::Method::Card, "2026-12-11"));
    EXPECT_TRUE(invoice.isFullyPaid());
    EXPECT_DOUBLE_EQ(invoice.getRemainingAmount(), 0.0);
    EXPECT_EQ(invoice.describe(), "Invoice #1 for patient 10");
}

TEST(BillingTest, PaymentHelpers) {
    EXPECT_EQ(Payment::methodToString(Payment::Method::Cash), "cash");
    EXPECT_EQ(Payment::methodToString(Payment::Method::Card), "card");
    EXPECT_EQ(Payment::methodToString(Payment::Method::Insurance), "insurance");
    EXPECT_EQ(Payment::methodToString(Payment::Method::BankTransfer), "bank transfer");

    Payment partial(1, 40.0, Payment::Method::Cash, "2026-12-10");
    EXPECT_TRUE(partial.isPartialOf(100.0));
    EXPECT_FALSE(partial.isPartialOf(40.0));
    EXPECT_FALSE(partial.isPartialOf(20.0));
    EXPECT_EQ(partial.describe(), "Payment #1: 40.000000 (cash)");
}

TEST(BillingTest, BillingServiceFlow) {
    BillingService service;
    const int invoiceId = service.createInvoice(10, "2026-12-10");
    service.addConsultationItem(invoiceId, "Dr. Smirnov", 50.0);
    service.addAccommodationItem(invoiceId, "standard", 30.0, 2);
    const Invoice* invoice = service.findInvoice(invoiceId);
    ASSERT_NE(invoice, nullptr);
    EXPECT_DOUBLE_EQ(invoice->getTotalAmount(), 110.0);

    InsurancePolicy policy(1, "MedCare", "POL-77", 50.0, "2026-12-31");
    EXPECT_DOUBLE_EQ(service.applyInsurance(invoiceId, policy), 55.0);
    service.registerPatientPayment(invoiceId, 55.0, Payment::Method::Cash, "2026-12-11");
    EXPECT_TRUE(service.findInvoice(invoiceId)->isFullyPaid());

    EXPECT_THROW(service.applyInsurance(invoiceId, InsurancePolicy(2, "Bad", "", 150.0, "")),
                 InvalidInsuranceException);
    EXPECT_THROW(service.registerPatientPayment(invoiceId, 10.0, Payment::Method::Cash, "2026-12-12"),
                 InsufficientPaymentException);
    EXPECT_THROW(service.addConsultationItem(999, "Nobody", 10.0), InvalidBillingDataException);

    const int unpaidInvoiceId = service.createInvoice(11, "2026-12-11");
    service.addConsultationItem(unpaidInvoiceId, "Dr. Smirnov", 40.0);
    EXPECT_EQ(service.getUnpaidInvoices().size(), 1u);
    EXPECT_DOUBLE_EQ(service.getTotalRevenue(), 110.0);
    EXPECT_EQ(service.getInvoiceCount(), 2);
    EXPECT_EQ(service.findInvoice(999), nullptr);
}

TEST(PharmacyTest, MedicineAndStock) {
    Medicine medicine(1, "Aspirin", "acetylsalicylic acid", "tablets", false, 2.5);
    EXPECT_EQ(medicine.describe(), "Aspirin (acetylsalicylic acid, tablets)");
    EXPECT_FALSE(medicine.isPrescriptionOnly());
    EXPECT_TRUE(medicine.isSafeForPatient({"Penicillin"}));
    EXPECT_FALSE(medicine.isSafeForPatient({"Aspirin"}));
    EXPECT_FALSE(medicine.isSafeForPatient({"acetylsalicylic acid"}));
    medicine.setUnitPrice(3.0);
    EXPECT_DOUBLE_EQ(medicine.getUnitPrice(), 3.0);

    StockBatch batch(1, "B-2026-01", "2027-06-01", 10, 1.0);
    EXPECT_EQ(batch.getStockValue(), 10);
    batch.takeUnits(4);
    EXPECT_EQ(batch.getQuantity(), 6);
    EXPECT_THROW(batch.takeUnits(10), MedicineOutOfStockException);
    EXPECT_EQ(batch.describe(), "Batch B-2026-01 (6 units)");
}

TEST(PharmacyTest, InventoryDispensing) {
    PharmacyInventory inventory;
    inventory.registerMedicine(Medicine(1, "Aspirin", "acetylsalicylic acid", "tablets", false, 2.5));
    inventory.registerMedicine(Medicine(2, "Penicillin", "penicillin", "injection", true, 8.0));
    EXPECT_EQ(inventory.getMedicineCount(), 2);
    EXPECT_NE(inventory.findMedicineByName("Aspirin"), nullptr);
    EXPECT_EQ(inventory.findMedicineByName("Unknown"), nullptr);
    EXPECT_EQ(inventory.getAvailableQuantity("Aspirin"), 0);

    inventory.addStockBatch("Aspirin", StockBatch(1, "B-1", "2027-01-01", 5, 1.0));
    inventory.addStockBatch("Aspirin", StockBatch(2, "B-2", "2027-02-01", 5, 1.5));
    EXPECT_EQ(inventory.getAvailableQuantity("Aspirin"), 10);
    EXPECT_THROW(inventory.addStockBatch("Unknown", StockBatch(3, "B-3", "2027-01-01", 5, 1.0)),
                 InvalidPrescriptionException);
    EXPECT_THROW(inventory.addStockBatch("Aspirin", StockBatch(4, "B-4", "2027-01-01", 0, 1.0)),
                 InvalidPrescriptionException);

    inventory.dispense("Aspirin", 7);
    EXPECT_EQ(inventory.getAvailableQuantity("Aspirin"), 3);
    EXPECT_THROW(inventory.dispense("Aspirin", 5), MedicineOutOfStockException);
    EXPECT_THROW(inventory.dispense("Unknown", 1), MedicineOutOfStockException);

    Prescription prescription(1, 10, 20, "2026-12-01");
    prescription.addMedicationLine("Aspirin", 3, 7);
    EXPECT_DOUBLE_EQ(inventory.dispensePrescription(prescription, {}), 2.5);
    // After dispensing 7 units (batch B-1 empty, B-2 down to 3) and 1 unit for the
    // prescription, 2 units remain in batch B-2 at 1.5 each.
    EXPECT_DOUBLE_EQ(inventory.getInventoryValue(), 3.0);

    Prescription invalid(2, 10, 20, "2026-12-01");
    EXPECT_THROW(inventory.dispensePrescription(invalid, {}), InvalidPrescriptionException);

    Prescription unknownMedicine(3, 10, 20, "2026-12-01");
    unknownMedicine.addMedicationLine("UnknownMed", 1, 1);
    EXPECT_THROW(inventory.dispensePrescription(unknownMedicine, {}), InvalidPrescriptionException);

    Prescription allergic(4, 10, 20, "2026-12-01");
    allergic.addMedicationLine("Penicillin", 1, 1);
    inventory.addStockBatch("Penicillin", StockBatch(5, "B-5", "2027-01-01", 5, 4.0));
    EXPECT_THROW(inventory.dispensePrescription(allergic, {"Penicillin"}), InvalidPrescriptionException);
    EXPECT_DOUBLE_EQ(inventory.dispensePrescription(allergic, {}), 8.0);
}

TEST(LaboratoryTest, LabTestAndOrders) {
    LabTest test(1, "Complete blood count", "blood", "4.0-9.0", 25.0, 4);
    EXPECT_FALSE(test.isLongTest());
    EXPECT_EQ(test.describe(), "Complete blood count (blood)");
    test.setPrice(30.0);
    EXPECT_DOUBLE_EQ(test.getPrice(), 30.0);

    LabTest longTest(2, "Culture", "swab", "sterile", 80.0, 72);
    EXPECT_TRUE(longTest.isLongTest());

    Laboratory lab;
    lab.registerTest(test);
    lab.registerTest(longTest);
    EXPECT_EQ(lab.getTests().size(), 2u);
    EXPECT_NE(lab.findTestByName("Complete blood count"), nullptr);
    EXPECT_EQ(lab.findTestByName("Unknown"), nullptr);
    EXPECT_THROW(lab.createOrder(10, 20, "Unknown"), InvalidAppointmentDataException);

    const int orderId = lab.createOrder(10, 20, "Complete blood count");
    EXPECT_EQ(lab.getOrderByIdConst(orderId).getStatus(), LabOrder::Status::Ordered);
    lab.moveOrderForward(orderId);
    EXPECT_EQ(lab.getOrderByIdConst(orderId).getStatus(), LabOrder::Status::SampleCollected);
    lab.moveOrderForward(orderId);
    EXPECT_EQ(lab.getOrderByIdConst(orderId).getStatus(), LabOrder::Status::InProgress);
    lab.completeOrder(orderId, "normal 6.5", "2026-12-10");
    EXPECT_EQ(lab.getOrderByIdConst(orderId).getStatus(), LabOrder::Status::Ready);
    EXPECT_TRUE(lab.getOrderByIdConst(orderId).getResult().isComplete());
    EXPECT_EQ(lab.getFinishedOrderCount(), 1);
    EXPECT_DOUBLE_EQ(lab.getTotalOrderRevenue(), 30.0);
    EXPECT_EQ(lab.getOrdersForPatient(10).size(), 1u);
    EXPECT_NE(lab.findOrder(orderId), nullptr);
    EXPECT_EQ(lab.findOrder(999), nullptr);

    const int cancelledId = lab.createOrder(11, 20, "Culture");
    lab.getOrderByIdMutable(cancelledId).cancel();
    EXPECT_TRUE(lab.getOrderByIdConst(cancelledId).isFinished());
    EXPECT_DOUBLE_EQ(lab.getTotalOrderRevenue(), 30.0);

    EXPECT_THROW(lab.completeOrder(orderId, "again", "2026-12-11"), InvalidAppointmentDataException);
    EXPECT_THROW(lab.moveOrderForward(999), InvalidAppointmentDataException);
}

TEST(EmergencyTest, Ambulance) {
    Ambulance ambulance(1, "A-101", "Mercedes Sprinter", 3);
    EXPECT_TRUE(ambulance.isReadyForDispatch());
    EXPECT_EQ(ambulance.describe(), "Ambulance A-101 [available]");
    ambulance.updateLocation("Minsk, Nemiga 5");
    EXPECT_EQ(ambulance.getCurrentLocation(), "Minsk, Nemiga 5");

    ambulance.setStatus(Ambulance::Status::OnCall);
    EXPECT_FALSE(ambulance.isReadyForDispatch());
    ambulance.setStatus(Ambulance::Status::InMaintenance);
    EXPECT_FALSE(ambulance.isReadyForDispatch());

    EXPECT_EQ(ambulance.estimateResponseTimeMinutes(10.0, 60.0), 10);
    EXPECT_EQ(ambulance.estimateResponseTimeMinutes(10.0, 0.0), 0);

    Ambulance noCrew(2, "A-102", "Ford", 0);
    EXPECT_FALSE(noCrew.isReadyForDispatch());

    EXPECT_EQ(Ambulance::statusToString(Ambulance::Status::Available), "available");
    EXPECT_EQ(Ambulance::statusToString(Ambulance::Status::OnCall), "on call");
    EXPECT_EQ(Ambulance::statusToString(Ambulance::Status::InMaintenance), "in maintenance");
}

TEST(EmergencyTest, EmergencyCase) {
    EmergencyCase emergencyCase(1, 10, "chest pain", EmergencyCase::Severity::High);
    EXPECT_EQ(emergencyCase.describe(), "Emergency case #1 [high]");
    EXPECT_FALSE(emergencyCase.isHighestPriority());
    emergencyCase.escalate();
    EXPECT_EQ(emergencyCase.getSeverity(), EmergencyCase::Severity::Critical);
    EXPECT_TRUE(emergencyCase.isHighestPriority());
    EXPECT_FALSE(emergencyCase.escalateToCritical());
    emergencyCase.markResolved();
    EXPECT_FALSE(emergencyCase.isHighestPriority());
    EXPECT_TRUE(emergencyCase.isResolved());

    EmergencyCase low(2, 11, "bruise", EmergencyCase::Severity::Low);
    EXPECT_TRUE(low.escalateToCritical());
    EXPECT_EQ(low.getSeverity(), EmergencyCase::Severity::Critical);
    low.assignAmbulance(3);
    EXPECT_EQ(low.getAssignedAmbulanceId(), 3);

    EXPECT_EQ(EmergencyCase::severityToString(EmergencyCase::Severity::Low), "low");
    EXPECT_EQ(EmergencyCase::severityToString(EmergencyCase::Severity::Medium), "medium");
    EXPECT_EQ(EmergencyCase::severityToString(EmergencyCase::Severity::High), "high");
    EXPECT_EQ(EmergencyCase::severityToString(EmergencyCase::Severity::Critical), "critical");
}

TEST(EmergencyTest, Dispatcher) {
    EmergencyDispatcher dispatcher;
    dispatcher.registerAmbulance(Ambulance(1, "A-101", "Mercedes", 3));
    dispatcher.registerAmbulance(Ambulance(2, "A-102", "Ford", 0));

    const int caseId = dispatcher.createCase(10, "chest pain", EmergencyCase::Severity::High);
    EXPECT_EQ(dispatcher.getUnresolvedCaseCount(), 1);
    EXPECT_EQ(dispatcher.dispatchAmbulance(caseId), 1);
    EXPECT_EQ(dispatcher.getAvailableAmbulanceCount(), 0);
    EXPECT_THROW(dispatcher.dispatchAmbulance(caseId), EquipmentUnavailableException);

    dispatcher.closeCase(caseId);
    EXPECT_EQ(dispatcher.getUnresolvedCaseCount(), 0);
    EXPECT_THROW(dispatcher.closeCase(999), InvalidAppointmentDataException);
    EXPECT_EQ(dispatcher.getCases().size(), 1u);
    EXPECT_EQ(dispatcher.getAmbulances().size(), 2u);
}

TEST(EquipmentTest, DeviceAndRecords) {
    MedicalDevice device(1, "Ventilator", "SN-001", "ICU-1", 30);
    EXPECT_TRUE(device.isUsable());
    EXPECT_FALSE(device.isMaintenanceOverdue(20));
    EXPECT_TRUE(device.isMaintenanceOverdue(31));
    EXPECT_EQ(device.describe(), "Device #1: Ventilator [operational]");
    device.moveToRoom("ICU-2");
    EXPECT_EQ(device.getLocationRoom(), "ICU-2");

    device.setCondition(MedicalDevice::Condition::NeedsCalibration);
    EXPECT_TRUE(device.isUsable());
    device.setCondition(MedicalDevice::Condition::Broken);
    EXPECT_FALSE(device.isUsable());

    EXPECT_EQ(MedicalDevice::conditionToString(MedicalDevice::Condition::Operational), "operational");
    EXPECT_EQ(MedicalDevice::conditionToString(MedicalDevice::Condition::NeedsCalibration),
              "needs calibration");
    EXPECT_EQ(MedicalDevice::conditionToString(MedicalDevice::Condition::Broken), "broken");

    MaintenanceRecord service(1, 1, "2026-12-01", "routine service", "Tech Ivanov", 100.0);
    EXPECT_FALSE(service.isRepair());
    MaintenanceRecord repair(2, 1, "2026-12-05", "repair of valve", "Tech Ivanov", 500.0);
    EXPECT_TRUE(repair.isRepair());
    EXPECT_EQ(service.describe(), "Maintenance #1 on device 1");
}

TEST(EquipmentTest, EquipmentManager) {
    EquipmentManager manager;
    manager.registerDevice(MedicalDevice(1, "Ventilator", "SN-001", "ICU-1", 30));
    manager.registerDevice(MedicalDevice(2, "Monitor", "SN-002", "ICU-1", 60));
    EXPECT_EQ(manager.getOperationalDeviceCount(), 2);
    EXPECT_NE(manager.findDevice(1), nullptr);
    EXPECT_EQ(manager.findDevice(99), nullptr);

    manager.getDevices()[1].setCondition(MedicalDevice::Condition::NeedsCalibration);
    manager.getDevices()[1].setCondition(MedicalDevice::Condition::Broken);
    EXPECT_EQ(manager.getOperationalDeviceCount(), 1);

    EXPECT_EQ(manager.calibrateAllDevices(), 0);
    manager.getDevices()[1].setCondition(MedicalDevice::Condition::NeedsCalibration);
    EXPECT_EQ(manager.calibrateAllDevices(), 1);
    EXPECT_EQ(manager.getOperationalDeviceCount(), 2);

    EXPECT_TRUE(manager.addMaintenanceRecord(
        MaintenanceRecord(1, 1, "2026-12-01", "repair of valve", "Ivanov", 500.0), true));
    EXPECT_FALSE(manager.addMaintenanceRecord(
        MaintenanceRecord(2, 1, "2026-12-02", "routine service", "Ivanov", 100.0), false));
    EXPECT_EQ(manager.getMaintenanceRecordCount(), 2);
    EXPECT_DOUBLE_EQ(manager.getTotalMaintenanceCost(), 600.0);
    EXPECT_THROW(manager.addMaintenanceRecord(
                     MaintenanceRecord(3, 99, "2026-12-03", "service", "Ivanov", 50.0), false),
                 EquipmentUnavailableException);
}

TEST(AnalyticsTest, Notifications) {
    EXPECT_EQ(PatientFeedback(1, 10, 20, 5, "great").isPositive(), true);
    EXPECT_EQ(PatientFeedback(2, 10, 20, 1, "bad").isComplaint(), true);
    EXPECT_EQ(PatientFeedback(3, 10, 20, 3, "ok").describe(), "Feedback #3: 3/5");

    EXPECT_EQ(Notification::channelToString(Notification::Channel::Sms), "sms");
    EXPECT_EQ(Notification::channelToString(Notification::Channel::Email), "email");
    EXPECT_EQ(Notification::channelToString(Notification::Channel::Internal), "internal");

    NotificationService service;
    service.queueNotification(10, "first", Notification::Channel::Sms);
    service.queueNotification(10, "second", Notification::Channel::Email);
    service.queueNotification(11, "other", Notification::Channel::Internal);
    EXPECT_EQ(service.getPendingNotificationCount(), 3);
    EXPECT_EQ(service.sendAllForRecipient(10), 2);
    EXPECT_EQ(service.getPendingNotificationCount(), 1);
    EXPECT_EQ(service.sendAllForRecipient(10), 0);
    EXPECT_EQ(service.getNotifications().size(), 3u);
    EXPECT_EQ(NotificationService::buildAppointmentReminderText("Anna", "2026-12-15"),
              "Dear Anna, you have an appointment on 2026-12-15.");
}

TEST(AnalyticsTest, HospitalStatistics) {
    HospitalStatistics stats;
    EXPECT_DOUBLE_EQ(stats.calculateProfit(), 0.0);
    stats.recordAdmission();
    stats.recordAdmission();
    stats.recordDischarge();
    stats.recordRevenue(1000.0);
    stats.recordExpense(400.0);
    stats.recordPatientServed();
    stats.recordPatientServed();
    EXPECT_EQ(stats.getAdmissionCount(), 2);
    EXPECT_EQ(stats.getDischargeCount(), 1);
    EXPECT_EQ(stats.calculateCurrentlyAdmitted(), 1);
    EXPECT_DOUBLE_EQ(stats.calculateProfit(), 600.0);
    EXPECT_DOUBLE_EQ(stats.calculateAverageRevenuePerPatient(), 500.0);

    stats.recordDischarge();
    stats.recordDischarge();
    EXPECT_EQ(stats.calculateCurrentlyAdmitted(), 0);

    HospitalStatistics empty;
    EXPECT_DOUBLE_EQ(empty.calculateAverageRevenuePerPatient(), 0.0);
    EXPECT_EQ(empty.calculateCurrentlyAdmitted(), 0);
}

TEST(AnalyticsTest, OccupancyAndRevenueReports) {
    OccupancyReport occupancy;
    EXPECT_EQ(occupancy.getMostLoadedWard(), "");
    EXPECT_DOUBLE_EQ(occupancy.getAverageOccupancyPercent(), 0.0);
    occupancy.addWardOccupancy("Therapy", 10, 5);
    occupancy.addWardOccupancy("Surgery", 4, 4);
    EXPECT_EQ(occupancy.getWardCount(), 2);
    EXPECT_DOUBLE_EQ(occupancy.getAverageOccupancyPercent(), 75.0);
    EXPECT_EQ(occupancy.getMostLoadedWard(), "Surgery");
    EXPECT_EQ(occupancy.buildSummaryText(), "Occupancy report: 2 wards, average 75%");

    OccupancyReport zeroBedWard;
    zeroBedWard.addWardOccupancy("Zero", 0, 0);
    EXPECT_DOUBLE_EQ(zeroBedWard.getAverageOccupancyPercent(), 0.0);

    RevenueReport revenue;
    EXPECT_EQ(revenue.getBestMonth(), "");
    revenue.addMonthlyRevenue("2026-10", 1000.0);
    revenue.addMonthlyRevenue("2026-11", 1500.0);
    revenue.addMonthlyRevenue("2026-12", 1200.0);
    EXPECT_DOUBLE_EQ(revenue.getTotalRevenue(), 3700.0);
    EXPECT_EQ(revenue.getBestMonth(), "2026-11");
    EXPECT_DOUBLE_EQ(revenue.getAverageMonthlyRevenue(), 3700.0 / 3.0);
    EXPECT_EQ(revenue.buildSummaryText(), "Revenue report: total 3700, best month 2026-11");
}

TEST(AnalyticsTest, QualityReport) {
    QualityReport quality;
    EXPECT_DOUBLE_EQ(quality.calculateQualityScore(), 0.0);
    quality.addFeedback(PatientFeedback(1, 10, 20, 5, "great"));
    quality.addFeedback(PatientFeedback(2, 11, 20, 4, "good"));
    quality.addFeedback(PatientFeedback(3, 12, 21, 2, "slow"));
    EXPECT_EQ(quality.getFeedbackCount(), 3);
    EXPECT_DOUBLE_EQ(quality.getAverageRating(), 11.0 / 3.0);
    EXPECT_EQ(quality.getComplaintCount(), 1);
    EXPECT_DOUBLE_EQ(quality.calculateQualityScore(), 11.0 / 3.0 * 20.0 - 10.0);
    EXPECT_EQ(quality.buildSummaryText(), "Quality report: 3 feedback entries, score 63");
}

TEST(HospitalTest, RegistrationAndValidation) {
    Hospital hospital;
    const int patientId = hospital.registerPatient("Anna", "Ivanova", 1991, "female",
                                                   makeContact(), "A+");
    EXPECT_EQ(patientId, 1);
    EXPECT_EQ(hospital.getPatientByIdConst(patientId).getFullName(), "Anna Ivanova");
    EXPECT_THROW(hospital.registerPatient("", "Ivanova", 1991, "female", makeContact(), "A+"),
                 InvalidPatientDataException);
    EXPECT_THROW(hospital.registerPatient("Bob", "Doe", 1991, "male", makeContact(), ""),
                 InvalidPatientDataException);
    EXPECT_THROW(hospital.getPatientById(999), PatientNotFoundException);

    const int doctorId = hospital.hireDoctor("Petr", "Smirnov", "cardiology", "LIC-1001", 50.0);
    EXPECT_EQ(doctorId, 1);
    EXPECT_THROW(hospital.hireDoctor("Bad", "Doctor", "surgery", "XX", 10.0),
                 InvalidDoctorDataException);
    const int nurseId = hospital.hireNurse("Olga", "Sokolova", 1);
    EXPECT_EQ(nurseId, 1);
    EXPECT_EQ(hospital.getPatientOverviews().size(), 1u);
    EXPECT_NE(hospital.findDoctorById(1), nullptr);
    EXPECT_EQ(hospital.findDoctorById(99), nullptr);
}

TEST(HospitalTest, AppointmentAndSchedulingFlow) {
    Hospital hospital;
    const int patientId = hospital.registerPatient("Anna", "Ivanova", 1991, "female",
                                                   makeContact(), "A+");
    const int doctorId = hospital.hireDoctor("Petr", "Smirnov", "cardiology", "LIC-1001", 50.0);

    EXPECT_THROW(hospital.bookAppointment(patientId, doctorId, "2026-12-15", "check", false),
                 AppointmentNotFoundException);
    hospital.addSlotToDoctorSchedule(doctorId, "2026-12-15", 9, 10);
    EXPECT_THROW(hospital.addSlotToDoctorSchedule(doctorId, "2026-12-15", 11, 10),
                 InvalidAppointmentDataException);
    EXPECT_THROW(hospital.bookAppointment(patientId, 99, "2026-12-15", "check", false),
                 InvalidDoctorDataException);

    const int appointmentId = hospital.bookAppointment(patientId, doctorId, "2026-12-15", "check", false);
    EXPECT_EQ(hospital.getAppointmentManager().getActiveAppointmentCount(), 1);
    EXPECT_TRUE(hospital.getDoctorsConst()[0].treatsPatient(patientId));
    hospital.cancelAppointment(appointmentId);
    EXPECT_EQ(hospital.getAppointmentManager().getActiveAppointmentCount(), 0);
    EXPECT_THROW(hospital.cancelAppointment(999), AppointmentNotFoundException);
    EXPECT_THROW(hospital.getScheduleOfDoctor(99), InvalidDoctorDataException);
}

TEST(HospitalTest, AdmissionBillingAndRecords) {
    Hospital hospital;
    const int patientId = hospital.registerPatient("Anna", "Ivanova", 1991, "female",
                                                   makeContact(), "A+");
    const int doctorId = hospital.hireDoctor("Petr", "Smirnov", "cardiology", "LIC-1001", 50.0);

    Ward ward(1, "Therapy", 2, 1);
    Room room(1, "201", 2, "standard");
    room.addBed(Bed(1, "standard", 30.0));
    ward.addRoom(room);
    hospital.getWardManager().registerWard(ward);
    hospital.admitPatient(patientId);
    EXPECT_TRUE(hospital.getPatientByIdConst(patientId).isAdmitted());
    EXPECT_TRUE(hospital.dischargePatient(patientId));
    EXPECT_FALSE(hospital.dischargePatient(patientId));

    const int recordId = hospital.createMedicalRecord(patientId, doctorId, "2026-12-10", "pain");
    hospital.getMedicalRecordById(recordId).addDiagnosis(Diagnosis(1, "I21", "MI", "critical", false));
    EXPECT_EQ(hospital.getMedicalRecordById(recordId).getDiagnosisCount(), 1);
    EXPECT_EQ(hospital.getMedicalRecords().size(), 1u);
    EXPECT_THROW(hospital.createMedicalRecord(999, doctorId, "2026-12-10", "pain"),
                 PatientNotFoundException);
    EXPECT_THROW(hospital.getMedicalRecordById(999), InvalidAppointmentDataException);

    const int invoiceId = hospital.createInvoiceForPatient(patientId, "2026-12-10");
    hospital.getBillingService().addConsultationItem(invoiceId, "Dr. Smirnov", 50.0);
    hospital.getBillingService().registerPatientPayment(invoiceId, 50.0, Payment::Method::Cash,
                                                        "2026-12-10");
    EXPECT_DOUBLE_EQ(hospital.getBillingServiceConst().getTotalRevenue(), 50.0);
    EXPECT_EQ(hospital.getStatistics().getDischargeCount(), 1);
}

TEST(HospitalTest, ReferralsVisitorsAndSummary) {
    Hospital hospital;
    const int patientId = hospital.registerPatient("Anna", "Ivanova", 1991, "female",
                                                   makeContact(), "A+");
    const int doctorId = hospital.hireDoctor("Petr", "Smirnov", "cardiology", "LIC-1001", 50.0);

    const int referralId = hospital.issueReferral(patientId, doctorId, "neurology", "migraine");
    EXPECT_EQ(hospital.getReferrals().size(), 1u);
    (void)referralId;
    EXPECT_THROW(hospital.issueReferral(999, doctorId, "neurology", "migraine"),
                 PatientNotFoundException);

    const int passId = hospital.issueVisitorPass(patientId, "Ivan Ivanov", "2026-12-11");
    (void)passId;
    EXPECT_FALSE(hospital.getReferrals().empty());

    hospital.getPayrollService().createSalaryRecord(doctorId, 2000.0, 0.0, 13.0, "2026-12");
    EXPECT_DOUBLE_EQ(hospital.getPayrollService().getTotalPayrollForMonth("2026-12"), 1740.0);

    hospital.getNotificationService().queueNotification(patientId, "reminder",
                                                        Notification::Channel::Sms);
    EXPECT_EQ(hospital.getNotificationService().getPendingNotificationCount(), 1);

    const std::string summary = hospital.buildHospitalSummary();
    EXPECT_NE(summary.find("Patients: 1"), std::string::npos);
    EXPECT_NE(summary.find("Doctors: 1"), std::string::npos);
}

TEST(ExceptionTest, ExceptionTypes) {
    EXPECT_THROW(throw InvalidPatientDataException("x"), HospitalException);
    EXPECT_STREQ(InvalidPatientDataException("bad patient").what(), "bad patient");
    EXPECT_STREQ(PatientNotFoundException("no patient").what(), "no patient");
    EXPECT_STREQ(InvalidDoctorDataException("bad doctor").what(), "bad doctor");
    EXPECT_STREQ(DoctorNotAvailableException("busy").what(), "busy");
    EXPECT_STREQ(InvalidAppointmentDataException("bad slot").what(), "bad slot");
    EXPECT_STREQ(AppointmentConflictException("conflict").what(), "conflict");
    EXPECT_STREQ(AppointmentNotFoundException("missing").what(), "missing");
    EXPECT_STREQ(WardFullException("full").what(), "full");
    EXPECT_STREQ(BedNotAvailableException("no bed").what(), "no bed");
    EXPECT_STREQ(InvalidBillingDataException("bad bill").what(), "bad bill");
    EXPECT_STREQ(InsufficientPaymentException("short").what(), "short");
    EXPECT_STREQ(InvalidPrescriptionException("bad rx").what(), "bad rx");
    EXPECT_STREQ(MedicineOutOfStockException("empty").what(), "empty");
    EXPECT_STREQ(InvalidInsuranceException("bad policy").what(), "bad policy");
    EXPECT_STREQ(EquipmentUnavailableException("no device").what(), "no device");
    EXPECT_STREQ(InvalidReferralException("bad referral").what(), "bad referral");
}
