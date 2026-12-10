#pragma once
#include <string>
#include <vector>

#include "hospital/exceptions.h"
#include "hospital/records.h"

namespace hospital {

class LabTest {
public:
    LabTest();
    LabTest(int id, const std::string& name, const std::string& sampleType,
            const std::string& referenceRange, double price, int turnaroundHours);

    int getId() const;
    const std::string& getName() const;
    const std::string& getSampleType() const;
    const std::string& getReferenceRange() const;
    double getPrice() const;
    int getTurnaroundHours() const;

    void setPrice(double price);
    // A test is a panel when it needs more than one working day.
    bool isLongTest() const;
    std::string describe() const;

private:
    int id_;
    std::string name_;
    std::string sampleType_;
    std::string referenceRange_;
    double price_;
    int turnaroundHours_;
};

class LabOrder {
public:
    enum class Status { Ordered, SampleCollected, InProgress, Ready, Cancelled };

    LabOrder();
    LabOrder(int id, int patientId, int doctorId, int labTestId);

    int getId() const;
    int getPatientId() const;
    int getDoctorId() const;
    int getLabTestId() const;
    Status getStatus() const;
    const LabResult& getResult() const;

    void collectSample();
    void startAnalysis();
    // Completes the order with the given result; only possible from InProgress state.
    void completeWithResult(const LabResult& result);
    void cancel();
    bool isFinished() const;
    static std::string statusToString(Status status);
    std::string describe() const;

private:
    int id_;
    int patientId_;
    int doctorId_;
    int labTestId_;
    Status status_;
    LabResult result_;
};

class Laboratory {
public:
    Laboratory();

    void registerTest(const LabTest& test);
    const std::vector<LabTest>& getTests() const;
    const LabTest* findTestByName(const std::string& name) const;
    // Creates an order; throws when the test name is unknown.
    int createOrder(int patientId, int doctorId, const std::string& testName);
    void moveOrderForward(int orderId);
    // Completes the order with a measured value; the result is stored on the order.
    void completeOrder(int orderId, const std::string& measuredValue, const std::string& resultDate);
    const LabOrder& getOrderByIdConst(int orderId) const;
    LabOrder& getOrderByIdMutable(int orderId);
    const LabOrder* findOrder(int orderId) const;
    std::vector<LabOrder> getOrdersForPatient(int patientId) const;
    int getFinishedOrderCount() const;
    double getTotalOrderRevenue() const;

private:
    const LabOrder& getOrderById(int orderId) const;
    double getPriceOfTest(int labTestId) const;

    std::vector<LabTest> tests_;
    std::vector<LabOrder> orders_;
    int nextOrderId_;
};

}  // namespace hospital
