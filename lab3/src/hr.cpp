#include "hospital/hr.h"

#include <algorithm>

namespace hospital {

Department::Department() : id_(0), floorNumber_(0), capacity_(0) {}

Department::Department(int id, const std::string& name, const std::string& building,
                       int floorNumber, int capacity)
    : id_(id), name_(name), building_(building), floorNumber_(floorNumber), capacity_(capacity) {}

int Department::getId() const { return id_; }
const std::string& Department::getName() const { return name_; }
const std::string& Department::getBuilding() const { return building_; }
int Department::getFloorNumber() const { return floorNumber_; }
int Department::getCapacity() const { return capacity_; }

void Department::setName(const std::string& name) { name_ = name; }
void Department::setCapacity(int capacity) { capacity_ = capacity; }

void Department::addStaffMember(int employeeId) {
    if (!hasStaffMember(employeeId)) {
        staffIds_.push_back(employeeId);
    }
}

void Department::removeStaffMember(int employeeId) {
    staffIds_.erase(std::remove(staffIds_.begin(), staffIds_.end(), employeeId), staffIds_.end());
}

int Department::getStaffCount() const { return static_cast<int>(staffIds_.size()); }

bool Department::hasStaffMember(int employeeId) const {
    return std::find(staffIds_.begin(), staffIds_.end(), employeeId) != staffIds_.end();
}

bool Department::hasFreeStaffSlots() const { return getStaffCount() < capacity_; }

std::string Department::describe() const {
    return "Department #" + std::to_string(id_) + ": " + name_ + " (" + building_ + ")";
}

Shift::Shift() : id_(0), startHour_(0), endHour_(0) {}

Shift::Shift(int id, const std::string& date, int startHour, int endHour, const std::string& shiftType)
    : id_(id), date_(date), startHour_(startHour), endHour_(endHour), shiftType_(shiftType) {}

int Shift::getId() const { return id_; }
const std::string& Shift::getDate() const { return date_; }
int Shift::getStartHour() const { return startHour_; }
int Shift::getEndHour() const { return endHour_; }
const std::string& Shift::getShiftType() const { return shiftType_; }

void Shift::assignEmployee(int employeeId) {
    if (!hasEmployee(employeeId)) {
        employeeIds_.push_back(employeeId);
    }
}

void Shift::removeEmployee(int employeeId) {
    employeeIds_.erase(std::remove(employeeIds_.begin(), employeeIds_.end(), employeeId),
                       employeeIds_.end());
}

bool Shift::hasEmployee(int employeeId) const {
    return std::find(employeeIds_.begin(), employeeIds_.end(), employeeId) != employeeIds_.end();
}

int Shift::getAssignedEmployeeCount() const { return static_cast<int>(employeeIds_.size()); }

int Shift::getDurationHours() const {
    if (endHour_ <= startHour_) {
        return 0;
    }
    return endHour_ - startHour_;
}

bool Shift::coversHour(int hour) const { return hour >= startHour_ && hour < endHour_; }

bool Shift::conflictsWith(const Shift& other) const {
    if (date_ != other.date_) {
        return false;
    }
    return startHour_ < other.endHour_ && other.startHour_ < endHour_;
}

std::string Shift::describe() const {
    return "Shift #" + std::to_string(id_) + " on " + date_ + " (" + shiftType_ + ")";
}

Salary::Salary() : id_(0), employeeId_(0), baseAmount_(0.0), bonus_(0.0), taxRatePercent_(0.0) {}

Salary::Salary(int id, int employeeId, double baseAmount, double bonus, double taxRatePercent,
               const std::string& month)
    : id_(id), employeeId_(employeeId), baseAmount_(baseAmount), bonus_(bonus),
      taxRatePercent_(taxRatePercent), month_(month) {}

int Salary::getId() const { return id_; }
int Salary::getEmployeeId() const { return employeeId_; }
double Salary::getBaseAmount() const { return baseAmount_; }
double Salary::getBonus() const { return bonus_; }
double Salary::getTaxRatePercent() const { return taxRatePercent_; }
const std::string& Salary::getMonth() const { return month_; }

void Salary::setBonus(double bonus) { bonus_ = bonus; }
void Salary::setTaxRatePercent(double taxRatePercent) { taxRatePercent_ = taxRatePercent; }

double Salary::calculateTax() const { return baseAmount_ * taxRatePercent_ / 100.0; }

double Salary::calculateNetAmount() const { return baseAmount_ + bonus_ - calculateTax(); }

bool Salary::isPayable() const { return calculateNetAmount() > 0.0; }

std::string Salary::describe() const {
    return "Salary #" + std::to_string(id_) + " for employee " + std::to_string(employeeId_) +
           " (" + month_ + ")";
}

PayrollService::PayrollService() : nextSalaryId_(1) {}

int PayrollService::createSalaryRecord(int employeeId, double baseAmount, double bonus,
                                       double taxRatePercent, const std::string& month) {
    Salary record(nextSalaryId_, employeeId, baseAmount, bonus, taxRatePercent, month);
    salaryRecords_.push_back(record);
    return nextSalaryId_++;
}

const Salary* PayrollService::findSalaryRecord(int salaryId) const {
    for (const Salary& record : salaryRecords_) {
        if (record.getId() == salaryId) {
            return &record;
        }
    }
    return nullptr;
}

std::vector<Salary> PayrollService::getSalariesForEmployee(int employeeId) const {
    std::vector<Salary> result;
    for (const Salary& record : salaryRecords_) {
        if (record.getEmployeeId() == employeeId) {
            result.push_back(record);
        }
    }
    return result;
}

double PayrollService::getTotalPayrollForMonth(const std::string& month) const {
    double total = 0.0;
    for (const Salary& record : salaryRecords_) {
        if (record.getMonth() == month) {
            total += record.calculateNetAmount();
        }
    }
    return total;
}

double PayrollService::getTotalTaxesForMonth(const std::string& month) const {
    double total = 0.0;
    for (const Salary& record : salaryRecords_) {
        if (record.getMonth() == month) {
            total += record.calculateTax();
        }
    }
    return total;
}

int PayrollService::getSalaryRecordCount() const { return static_cast<int>(salaryRecords_.size()); }

}  // namespace hospital
