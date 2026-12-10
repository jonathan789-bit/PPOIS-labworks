#include "hospital/laboratory.h"

namespace hospital {

LabTest::LabTest() : id_(0), price_(0.0), turnaroundHours_(0) {}

LabTest::LabTest(int id, const std::string& name, const std::string& sampleType,
                 const std::string& referenceRange, double price, int turnaroundHours)
    : id_(id), name_(name), sampleType_(sampleType), referenceRange_(referenceRange),
      price_(price), turnaroundHours_(turnaroundHours) {}

int LabTest::getId() const { return id_; }
const std::string& LabTest::getName() const { return name_; }
const std::string& LabTest::getSampleType() const { return sampleType_; }
const std::string& LabTest::getReferenceRange() const { return referenceRange_; }
double LabTest::getPrice() const { return price_; }
int LabTest::getTurnaroundHours() const { return turnaroundHours_; }

void LabTest::setPrice(double price) { price_ = price; }

bool LabTest::isLongTest() const { return turnaroundHours_ > 24; }

std::string LabTest::describe() const {
    return name_ + " (" + sampleType_ + ")";
}

LabOrder::LabOrder() : id_(0), patientId_(0), doctorId_(0), labTestId_(0), status_(Status::Ordered) {}

LabOrder::LabOrder(int id, int patientId, int doctorId, int labTestId)
    : id_(id), patientId_(patientId), doctorId_(doctorId), labTestId_(labTestId),
      status_(Status::Ordered) {}

int LabOrder::getId() const { return id_; }
int LabOrder::getPatientId() const { return patientId_; }
int LabOrder::getDoctorId() const { return doctorId_; }
int LabOrder::getLabTestId() const { return labTestId_; }
LabOrder::Status LabOrder::getStatus() const { return status_; }
const LabResult& LabOrder::getResult() const { return result_; }

void LabOrder::collectSample() { status_ = Status::SampleCollected; }
void LabOrder::startAnalysis() { status_ = Status::InProgress; }

void LabOrder::completeWithResult(const LabResult& result) {
    if (status_ != Status::InProgress) {
        throw InvalidAppointmentDataException("Order must be in progress before completing");
    }
    result_ = result;
    status_ = Status::Ready;
}

void LabOrder::cancel() { status_ = Status::Cancelled; }

bool LabOrder::isFinished() const {
    return status_ == Status::Ready || status_ == Status::Cancelled;
}

std::string LabOrder::statusToString(Status status) {
    switch (status) {
        case Status::Ordered:
            return "ordered";
        case Status::SampleCollected:
            return "sample collected";
        case Status::InProgress:
            return "in progress";
        case Status::Ready:
            return "ready";
        case Status::Cancelled:
            return "cancelled";
    }
    return "unknown";
}

std::string LabOrder::describe() const {
    return "Lab order #" + std::to_string(id_) + " [" + statusToString(status_) + "]";
}

Laboratory::Laboratory() : nextOrderId_(1) {}

void Laboratory::registerTest(const LabTest& test) { tests_.push_back(test); }

const std::vector<LabTest>& Laboratory::getTests() const { return tests_; }

const LabTest* Laboratory::findTestByName(const std::string& name) const {
    for (const LabTest& test : tests_) {
        if (test.getName() == name) {
            return &test;
        }
    }
    return nullptr;
}

int Laboratory::createOrder(int patientId, int doctorId, const std::string& testName) {
    const LabTest* test = findTestByName(testName);
    if (test == nullptr) {
        throw InvalidAppointmentDataException("Unknown lab test: " + testName);
    }
    LabOrder order(nextOrderId_, patientId, doctorId, test->getId());
    orders_.push_back(order);
    return nextOrderId_++;
}

const LabOrder& Laboratory::getOrderById(int orderId) const {
    for (const LabOrder& order : orders_) {
        if (order.getId() == orderId) {
            return order;
        }
    }
    throw InvalidAppointmentDataException("No lab order with id " + std::to_string(orderId));
}

const LabOrder& Laboratory::getOrderByIdConst(int orderId) const { return getOrderById(orderId); }

LabOrder& Laboratory::getOrderByIdMutable(int orderId) {
    for (LabOrder& order : orders_) {
        if (order.getId() == orderId) {
            return order;
        }
    }
    throw InvalidAppointmentDataException("No lab order with id " + std::to_string(orderId));
}

void Laboratory::moveOrderForward(int orderId) {
    LabOrder& order = getOrderByIdMutable(orderId);
    if (order.getStatus() == LabOrder::Status::Ordered) {
        order.collectSample();
    } else if (order.getStatus() == LabOrder::Status::SampleCollected) {
        order.startAnalysis();
    }
}

void Laboratory::completeOrder(int orderId, const std::string& measuredValue,
                               const std::string& resultDate) {
    LabOrder& order = getOrderByIdMutable(orderId);
    LabResult result(orderId, "lab test", measuredValue, "see reference", "units", resultDate);
    order.completeWithResult(result);
}

double Laboratory::getPriceOfTest(int labTestId) const {
    for (const LabTest& test : tests_) {
        if (test.getId() == labTestId) {
            return test.getPrice();
        }
    }
    return 0.0;
}

const LabOrder* Laboratory::findOrder(int orderId) const {
    for (const LabOrder& order : orders_) {
        if (order.getId() == orderId) {
            return &order;
        }
    }
    return nullptr;
}

std::vector<LabOrder> Laboratory::getOrdersForPatient(int patientId) const {
    std::vector<LabOrder> result;
    for (const LabOrder& order : orders_) {
        if (order.getPatientId() == patientId) {
            result.push_back(order);
        }
    }
    return result;
}

int Laboratory::getFinishedOrderCount() const {
    int finished = 0;
    for (const LabOrder& order : orders_) {
        if (order.isFinished()) {
            ++finished;
        }
    }
    return finished;
}

double Laboratory::getTotalOrderRevenue() const {
    double revenue = 0.0;
    for (const LabOrder& order : orders_) {
        if (order.getStatus() == LabOrder::Status::Ready) {
            revenue += getPriceOfTest(order.getLabTestId());
        }
    }
    return revenue;
}

}  // namespace hospital
