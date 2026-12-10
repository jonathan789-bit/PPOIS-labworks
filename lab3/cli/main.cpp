#include <iostream>
#include <limits>
#include <string>

#include "hospital/hospital.h"

namespace {

using hospital::ContactInfo;
using hospital::Hospital;
using hospital::Payment;

int readInt(const std::string& prompt) {
    std::cout << prompt;
    int value = 0;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << prompt;
    }
    return value;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

double readDouble(const std::string& prompt) {
    std::cout << prompt;
    double value = 0.0;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << prompt;
    }
    return value;
}

void ignoreRestOfLine() { std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); }

void seedDemoData(Hospital& hospital) {
    const int patientId = hospital.registerPatient("Anna", "Ivanova", 1991, "female",
                                                   ContactInfo("+375291112233", "anna@mail.com",
                                                               "", {}),
                                                   "A+");
    const int doctorId = hospital.hireDoctor("Petr", "Smirnov", "cardiology", "LIC-1001", 50.0);
    hospital.addSlotToDoctorSchedule(doctorId, "2026-12-15", 9, 10);
    hospital.bookAppointment(patientId, doctorId, "2026-12-15", "chest pain check", false);
    hospital.getLaboratory().registerTest(
        hospital::LabTest(1, "Complete blood count", "blood", "4.0-9.0", 25.0, 4));
    hospital.getPharmacy().registerMedicine(
        hospital::Medicine(1, "Aspirin", "acetylsalicylic acid", "tablets", false, 2.5));
    hospital.getPharmacy().addStockBatch("Aspirin",
                                         hospital::StockBatch(1, "B-2026-01", "2027-06-01", 50, 1.0));
    std::cout << "Demo data seeded: patient #" << patientId << ", doctor #" << doctorId << "\n";
}

void registerPatientFlow(Hospital& hospital) {
    const std::string firstName = readLine("First name: ");
    const std::string lastName = readLine("Last name: ");
    const int birthYear = readInt("Birth year: ");
    ignoreRestOfLine();
    const std::string bloodType = readLine("Blood type: ");
    ContactInfo contact(readLine("Phone: "), readLine("Email: "), "", {});
    try {
        const int patientId = hospital.registerPatient(firstName, lastName, birthYear, "unspecified",
                                                       contact, bloodType);
        std::cout << "Registered patient #" << patientId << "\n";
    } catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

void listPatientsFlow(Hospital& hospital) {
    for (const std::string& overview : hospital.getPatientOverviews()) {
        std::cout << overview << "\n";
    }
}

void bookAppointmentFlow(Hospital& hospital) {
    const int patientId = readInt("Patient id: ");
    const int doctorId = readInt("Doctor id: ");
    ignoreRestOfLine();
    const std::string date = readLine("Date (YYYY-MM-DD): ");
    try {
        const int appointmentId = hospital.bookAppointment(patientId, doctorId, date,
                                                           "consultation", false);
        std::cout << "Booked appointment #" << appointmentId << "\n";
    } catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

void admitPatientFlow(Hospital& hospital) {
    const int patientId = readInt("Patient id: ");
    try {
        std::cout << "Patient assigned to bed #" << hospital.admitPatient(patientId) << "\n";
    } catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

void createInvoiceFlow(Hospital& hospital) {
    const int patientId = readInt("Patient id: ");
    ignoreRestOfLine();
    const std::string date = readLine("Invoice date: ");
    try {
        const int invoiceId = hospital.createInvoiceForPatient(patientId, date);
        hospital.getBillingService().addConsultationItem(invoiceId, "doctor", 50.0);
        std::cout << "Created invoice #" << invoiceId << " with a consultation item\n";
    } catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

void payInvoiceFlow(Hospital& hospital) {
    const int invoiceId = readInt("Invoice id: ");
    const double amount = readDouble("Amount to pay: ");
    ignoreRestOfLine();
    try {
        hospital.getBillingService().registerPatientPayment(invoiceId, amount,
                                                            Payment::Method::Cash, "2026-12-10");
        std::cout << "Payment registered\n";
    } catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

void createLabOrderFlow(Hospital& hospital) {
    const int patientId = readInt("Patient id: ");
    const int doctorId = readInt("Doctor id: ");
    ignoreRestOfLine();
    const std::string testName = readLine("Test name: ");
    try {
        const int orderId = hospital.getLaboratory().createOrder(patientId, doctorId, testName);
        hospital.getLaboratory().moveOrderForward(orderId);
        hospital.getLaboratory().moveOrderForward(orderId);
        std::cout << "Lab order #" << orderId << " created and moved to analysis\n";
    } catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

void dispenseMedicineFlow(Hospital& hospital) {
    ignoreRestOfLine();
    const std::string medicineName = readLine("Medicine name: ");
    try {
        hospital.getPharmacy().dispense(medicineName, 1);
        std::cout << "Dispensed one unit of " << medicineName << "\n";
    } catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

void showHospitalSummary(Hospital& hospital) {
    std::cout << hospital.buildHospitalSummary();
}

void printMenu() {
    std::cout << "\n=== Hospital Management System ===\n"
              << "1. Seed demo data\n"
              << "2. Register patient\n"
              << "3. List patients\n"
              << "4. Book appointment\n"
              << "5. Admit patient\n"
              << "6. Create invoice\n"
              << "7. Pay invoice\n"
              << "8. Create lab order\n"
              << "9. Dispense medicine\n"
              << "10. Show hospital summary\n"
              << "0. Exit\n";
}

void dispatchMenuChoice(int choice, Hospital& hospital) {
    switch (choice) {
        case 1:
            seedDemoData(hospital);
            break;
        case 2:
            registerPatientFlow(hospital);
            break;
        case 3:
            listPatientsFlow(hospital);
            break;
        case 4:
            bookAppointmentFlow(hospital);
            break;
        case 5:
            admitPatientFlow(hospital);
            break;
        case 6:
            createInvoiceFlow(hospital);
            break;
        case 7:
            payInvoiceFlow(hospital);
            break;
        case 8:
            createLabOrderFlow(hospital);
            break;
        case 9:
            dispenseMedicineFlow(hospital);
            break;
        case 10:
            showHospitalSummary(hospital);
            break;
        default:
            std::cout << "Unknown option\n";
            break;
    }
}

}  // namespace

int main() {
    Hospital hospital;
    while (true) {
        printMenu();
        const int choice = readInt("Choose an option: ");
        if (choice == 0) {
            std::cout << "Goodbye!\n";
            break;
        }
        dispatchMenuChoice(choice, hospital);
    }
    return 0;
}
