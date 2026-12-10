#pragma once
#include <stdexcept>
#include <string>

namespace hospital {

// Base class for every custom exception of the Hospital Management System.
class HospitalException : public std::runtime_error {
public:
    explicit HospitalException(const std::string& message) : std::runtime_error(message) {}
};

class InvalidPatientDataException : public HospitalException {
public:
    explicit InvalidPatientDataException(const std::string& message) : HospitalException(message) {}
};

class PatientNotFoundException : public HospitalException {
public:
    explicit PatientNotFoundException(const std::string& message) : HospitalException(message) {}
};

class InvalidDoctorDataException : public HospitalException {
public:
    explicit InvalidDoctorDataException(const std::string& message) : HospitalException(message) {}
};

class DoctorNotAvailableException : public HospitalException {
public:
    explicit DoctorNotAvailableException(const std::string& message) : HospitalException(message) {}
};

class InvalidAppointmentDataException : public HospitalException {
public:
    explicit InvalidAppointmentDataException(const std::string& message) : HospitalException(message) {}
};

class AppointmentConflictException : public HospitalException {
public:
    explicit AppointmentConflictException(const std::string& message) : HospitalException(message) {}
};

class AppointmentNotFoundException : public HospitalException {
public:
    explicit AppointmentNotFoundException(const std::string& message) : HospitalException(message) {}
};

class WardFullException : public HospitalException {
public:
    explicit WardFullException(const std::string& message) : HospitalException(message) {}
};

class BedNotAvailableException : public HospitalException {
public:
    explicit BedNotAvailableException(const std::string& message) : HospitalException(message) {}
};

class InvalidBillingDataException : public HospitalException {
public:
    explicit InvalidBillingDataException(const std::string& message) : HospitalException(message) {}
};

class InsufficientPaymentException : public HospitalException {
public:
    explicit InsufficientPaymentException(const std::string& message) : HospitalException(message) {}
};

class InvalidPrescriptionException : public HospitalException {
public:
    explicit InvalidPrescriptionException(const std::string& message) : HospitalException(message) {}
};

class MedicineOutOfStockException : public HospitalException {
public:
    explicit MedicineOutOfStockException(const std::string& message) : HospitalException(message) {}
};

class InvalidInsuranceException : public HospitalException {
public:
    explicit InvalidInsuranceException(const std::string& message) : HospitalException(message) {}
};

class EquipmentUnavailableException : public HospitalException {
public:
    explicit EquipmentUnavailableException(const std::string& message) : HospitalException(message) {}
};

class InvalidReferralException : public HospitalException {
public:
    explicit InvalidReferralException(const std::string& message) : HospitalException(message) {}
};

}  // namespace hospital
