#pragma once
#include <string>

namespace hospital {

class Address {
public:
    Address();
    Address(const std::string& street, const std::string& city,
            const std::string& region, const std::string& postalCode, const std::string& country);

    const std::string& getStreet() const;
    const std::string& getCity() const;
    const std::string& getRegion() const;
    const std::string& getPostalCode() const;
    const std::string& getCountry() const;

    void setStreet(const std::string& street);
    void setCity(const std::string& city);
    void setRegion(const std::string& region);

    // Joins all address parts into one human readable line.
    std::string asSingleLine() const;
    // True when street and city are filled in.
    bool isComplete() const;

private:
    std::string street_;
    std::string city_;
    std::string region_;
    std::string postalCode_;
    std::string country_;
};

class ContactInfo {
public:
    ContactInfo();
    ContactInfo(const std::string& phone, const std::string& email,
                const std::string& emergencyPhone, const Address& address);

    const std::string& getPhone() const;
    const std::string& getEmail() const;
    const std::string& getEmergencyPhone() const;
    const Address& getAddress() const;

    void setPhone(const std::string& phone);
    void setEmail(const std::string& email);
    void updateAddress(const Address& address);

    // Simple syntax check of the stored email address.
    bool hasValidEmail() const;
    // A phone number is valid when it has at least 7 digits.
    bool hasValidPhone() const;
    // True when phone and email are both valid.
    bool isReachable() const;

    // Number of digit characters in a phone string; public so it is testable.
    static int countDigits(const std::string& text);

private:
    std::string phone_;
    std::string email_;
    std::string emergencyPhone_;
    Address address_;
};

}  // namespace hospital
