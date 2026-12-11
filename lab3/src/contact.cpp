#include "hospital/contact.h"

namespace hospital {

Address::Address() = default;

Address::Address(const std::string& street, const std::string& city,
                 const std::string& region, const std::string& postalCode, const std::string& country)
    : street_(street), city_(city), region_(region), postalCode_(postalCode), country_(country) {}

const std::string& Address::getStreet() const { return street_; }
const std::string& Address::getCity() const { return city_; }
const std::string& Address::getRegion() const { return region_; }
const std::string& Address::getPostalCode() const { return postalCode_; }
const std::string& Address::getCountry() const { return country_; }

void Address::setStreet(const std::string& street) { street_ = street; }
void Address::setCity(const std::string& city) { city_ = city; }
void Address::setRegion(const std::string& region) { region_ = region; }

std::string Address::asSingleLine() const {
    std::string line = street_;
    if (!city_.empty()) {
        line += ", " + city_;
    }
    if (!region_.empty()) {
        line += ", " + region_;
    }
    if (!postalCode_.empty()) {
        line += " " + postalCode_;
    }
    if (!country_.empty()) {
        line += ", " + country_;
    }
    return line;
}

bool Address::isComplete() const { return !street_.empty() && !city_.empty(); }

ContactInfo::ContactInfo() = default;

ContactInfo::ContactInfo(const std::string& phone, const std::string& email,
                         const std::string& emergencyPhone, const Address& address)
    : phone_(phone), email_(email), emergencyPhone_(emergencyPhone), address_(address) {}

const std::string& ContactInfo::getPhone() const { return phone_; }
const std::string& ContactInfo::getEmail() const { return email_; }
const std::string& ContactInfo::getEmergencyPhone() const { return emergencyPhone_; }
const Address& ContactInfo::getAddress() const { return address_; }

void ContactInfo::setPhone(const std::string& phone) { phone_ = phone; }
void ContactInfo::setEmail(const std::string& email) { email_ = email; }
void ContactInfo::updateAddress(const Address& address) { address_ = address; }

int ContactInfo::countDigits(const std::string& text) {
    int digits = 0;
    for (char symbol : text) {
        if (symbol >= '0' && symbol <= '9') {
            ++digits;
        }
    }
    return digits;
}

bool ContactInfo::hasValidEmail() const {
    const std::size_t atPosition = email_.find('@');
    if (atPosition == std::string::npos || atPosition == 0) {
        return false;
    }
    return email_.find('.', atPosition) != std::string::npos;
}

bool ContactInfo::hasValidPhone() const { return countDigits(phone_) >= 7; }

bool ContactInfo::isReachable() const { return hasValidEmail() && hasValidPhone(); }

}  // namespace hospital
