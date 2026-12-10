#pragma once
#include <string>
#include <vector>

namespace hospital {

class Department {
public:
    Department();
    Department(int id, const std::string& name, const std::string& building, int floorNumber, int capacity);

    int getId() const;
    const std::string& getName() const;
    const std::string& getBuilding() const;
    int getFloorNumber() const;
    int getCapacity() const;

    void setName(const std::string& name);
    void setCapacity(int capacity);
    void addStaffMember(int employeeId);
    void removeStaffMember(int employeeId);
    int getStaffCount() const;
    bool hasStaffMember(int employeeId) const;
    // True when more staff can be added without exceeding the capacity.
    bool hasFreeStaffSlots() const;
    std::string describe() const;

private:
    int id_;
    std::string name_;
    std::string building_;
    int floorNumber_;
    int capacity_;
    std::vector<int> staffIds_;
};

class Shift {
public:
    Shift();
    Shift(int id, const std::string& date, int startHour, int endHour, const std::string& shiftType);

    int getId() const;
    const std::string& getDate() const;
    int getStartHour() const;
    int getEndHour() const;
    const std::string& getShiftType() const;

    void assignEmployee(int employeeId);
    void removeEmployee(int employeeId);
    bool hasEmployee(int employeeId) const;
    int getAssignedEmployeeCount() const;
    int getDurationHours() const;
    // True when the shift covers the given hour of the day.
    bool coversHour(int hour) const;
    // Shifts are conflicting when they are on the same date and overlap in hours.
    bool conflictsWith(const Shift& other) const;
    std::string describe() const;

private:
    int id_;
    std::string date_;
    int startHour_;
    int endHour_;
    std::string shiftType_;
    std::vector<int> employeeIds_;
};

class Salary {
public:
    Salary();
    Salary(int id, int employeeId, double baseAmount, double bonus, double taxRatePercent,
           const std::string& month);

    int getId() const;
    int getEmployeeId() const;
    double getBaseAmount() const;
    double getBonus() const;
    double getTaxRatePercent() const;
    const std::string& getMonth() const;

    void setBonus(double bonus);
    void setTaxRatePercent(double taxRatePercent);

    // Tax money withheld from this salary.
    double calculateTax() const;
    // Base amount plus bonus minus tax.
    double calculateNetAmount() const;
    // True when the net amount is positive.
    bool isPayable() const;
    std::string describe() const;

private:
    int id_;
    int employeeId_;
    double baseAmount_;
    double bonus_;
    double taxRatePercent_;
    std::string month_;
};

class PayrollService {
public:
    PayrollService();

    // Creates and stores a salary record; returns its id.
    int createSalaryRecord(int employeeId, double baseAmount, double bonus,
                           double taxRatePercent, const std::string& month);
    const Salary* findSalaryRecord(int salaryId) const;
    std::vector<Salary> getSalariesForEmployee(int employeeId) const;
    double getTotalPayrollForMonth(const std::string& month) const;
    double getTotalTaxesForMonth(const std::string& month) const;
    int getSalaryRecordCount() const;

private:
    std::vector<Salary> salaryRecords_;
    int nextSalaryId_;
};

}  // namespace hospital
