# Lab Assignment #3. Hospital Management System (C++)

Large-scale OOP project for the "Design of Intelligent Systems Software" course.
The subject domain is a **Hospital Management System**: patients, doctors and nurses,
appointments, wards and beds, medical records and prescriptions, laboratory tests,
a pharmacy, billing and insurance, emergency dispatch, equipment maintenance,
HR and payroll, notifications, and analytics.

## Build and run (console, no IDE required)

`bash
cd lab3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# run the CLI demo menu
./build/hospital_cli

# run unit tests
cd build && ctest --output-on-failure
`

## Requirements coverage

| Metric | Value |
|---|---|
| Classes | 53 (+ 17 exception classes) |
| Fields | 250+ |
| Behaviors (substantive methods) | 300+ |
| Associations | 60+ |
| Custom exception classes | 17 |

Unit tests (GoogleTest) cover the whole domain layer; the CI pipeline enforces
at least 90% line coverage with gcovr, runs cppcheck static analysis,
and publishes a runnable release artifact to GitHub Releases.

## CLI

The `hospital_cli` binary is an interactive menu separated from the domain code
(cli/main.cpp uses only the public facade `Hospital`). It supports: seeding demo data,
registering patients, listing patients, booking appointments, admitting patients,
creating and paying invoices, creating lab orders, dispensing medicine, and
printing a hospital summary.

## Exceptions (17)

- `HospitalException` (base)
- `InvalidPatientDataException`
- `PatientNotFoundException`
- `InvalidDoctorDataException`
- `DoctorNotAvailableException`
- `InvalidAppointmentDataException`
- `AppointmentConflictException`
- `AppointmentNotFoundException`
- `WardFullException`
- `BedNotAvailableException`
- `InvalidBillingDataException`
- `InsufficientPaymentException`
- `InvalidPrescriptionException`
- `MedicineOutOfStockException`
- `InvalidInsuranceException`
- `EquipmentUnavailableException`
- `InvalidReferralException`

## Class table

Row format: Class | number of fields | number of methods | related classes.

| Class | Fields | Methods | Associations (related classes) |
|---|---|---|---|
| Person | 6 | 13 | ContactInfo |
| Address | 5 | 10 | — |
| ContactInfo | 4 | 11 | Address |
| Employee | 4 | 11 | Person, Shift |
| Patient | 6 | 16 | Person, MedicalRecord |
| Doctor | 5 | 14 | Employee, Patient, Schedule |
| Nurse | 3 | 9 | Employee, Ward |
| Administrator | 2 | 8 | Employee, Department |
| Receptionist | 2 | 7 | Employee |
| Department | 6 | 13 | Employee |
| Shift | 6 | 13 | Employee |
| Salary | 6 | 12 | Employee |
| PayrollService | 2 | 6 | Salary |
| Diagnosis | 5 | 9 | — |
| Allergy | 3 | 7 | — |
| MedicalRecord | 8 | 14 | Patient, Doctor, Diagnosis, Prescription |
| Prescription | 7 | 10 | Patient, Doctor, Medicine |
| LabResult | 6 | 10 | LabOrder |
| TimeSlot | 5 | 10 | Schedule |
| Appointment | 7 | 14 | Patient, Doctor, TimeSlot |
| Schedule | 1 | 7 | TimeSlot |
| AppointmentManager | 2 | 8 | Appointment, Schedule |
| Bed | 5 | 8 | Patient, Room |
| Room | 5 | 11 | Bed, Ward |
| Ward | 5 | 10 | Room |
| WardManager | 1 | 6 | Ward, Room, Bed |
| BillItem | 5 | 10 | Invoice |
| InsurancePolicy | 5 | 10 | Payment, BillingService |
| Payment | 4 | 7 | Invoice |
| Invoice | 5 | 13 | Patient, BillItem, Payment |
| BillingService | 4 | 10 | Invoice, BillItem, Payment, InsurancePolicy |
| Medicine | 6 | 9 | Prescription |
| StockBatch | 5 | 8 | Medicine, PharmacyInventory |
| PharmacyInventory | 2 | 9 | Medicine, StockBatch, Prescription |
| LabTest | 6 | 9 | LabOrder |
| LabOrder | 6 | 13 | Patient, Doctor, LabTest, LabResult |
| Laboratory | 4 | 12 | LabTest, LabOrder |
| Ambulance | 6 | 12 | EmergencyDispatcher |
| EmergencyCase | 6 | 13 | Patient, Ambulance |
| EmergencyDispatcher | 3 | 8 | Ambulance, EmergencyCase |
| MedicalDevice | 6 | 12 | Room, MaintenanceRecord |
| MaintenanceRecord | 6 | 8 | MedicalDevice |
| EquipmentManager | 3 | 8 | MedicalDevice, MaintenanceRecord |
| PatientFeedback | 5 | 8 | Patient, Doctor, QualityReport |
| Notification | 5 | 8 | NotificationService |
| NotificationService | 2 | 5 | Notification |
| HospitalStatistics | 5 | 13 | Hospital |
| OccupancyReport | 1 | 5 | Ward |
| RevenueReport | 1 | 5 | BillingService |
| QualityReport | 1 | 6 | PatientFeedback |
| Referral | 5 | 7 | Patient, Doctor |
| VisitorPass | 6 | 8 | Patient |
| Hospital | 21 | 30 | Patient, Doctor, Nurse, Schedule, MedicalRecord, Referral, VisitorPass, AppointmentManager, WardManager, BillingService, Laboratory, PharmacyInventory, EmergencyDispatcher, EquipmentManager, PayrollService, HospitalStatistics, NotificationService |

## Project layout

`
lab3/
  include/hospital/   domain headers (13 modules + exceptions.h)
  src/                domain implementation (13 .cpp files)
  cli/main.cpp        console interface (separated from the domain)
  tests/              GoogleTest unit tests
  CMakeLists.txt      build definition
`
