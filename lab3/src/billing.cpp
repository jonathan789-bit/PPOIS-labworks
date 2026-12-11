#include "hospital/billing.h"

namespace hospital {

BillItem::BillItem() : id_(0), unitPrice_(0.0), quantity_(0) {}

BillItem::BillItem(int id, const std::string& description, const std::string& itemType,
                   double unitPrice, int quantity)
    : id_(id), description_(description), itemType_(itemType), unitPrice_(unitPrice),
      quantity_(quantity) {}

int BillItem::getId() const { return id_; }
const std::string& BillItem::getDescription() const { return description_; }
const std::string& BillItem::getItemType() const { return itemType_; }
double BillItem::getUnitPrice() const { return unitPrice_; }
int BillItem::getQuantity() const { return quantity_; }

void BillItem::setUnitPrice(double unitPrice) { unitPrice_ = unitPrice; }
void BillItem::setQuantity(int quantity) { quantity_ = quantity; }

double BillItem::getTotalCost() const { return unitPrice_ * quantity_; }

bool BillItem::isValid() const { return quantity_ > 0 && unitPrice_ >= 0.0; }

std::string BillItem::describe() const {
    return description_ + " x" + std::to_string(quantity_);
}

InsurancePolicy::InsurancePolicy() : id_(0), coveragePercent_(0.0) {}

InsurancePolicy::InsurancePolicy(int id, const std::string& providerName,
                                 const std::string& policyNumber, double coveragePercent,
                                 const std::string& validUntilDate)
    : id_(id), providerName_(providerName), policyNumber_(policyNumber),
      coveragePercent_(coveragePercent), validUntilDate_(validUntilDate) {}

int InsurancePolicy::getId() const { return id_; }
const std::string& InsurancePolicy::getProviderName() const { return providerName_; }
const std::string& InsurancePolicy::getPolicyNumber() const { return policyNumber_; }
double InsurancePolicy::getCoveragePercent() const { return coveragePercent_; }
const std::string& InsurancePolicy::getValidUntilDate() const { return validUntilDate_; }

void InsurancePolicy::setCoveragePercent(double coveragePercent) { coveragePercent_ = coveragePercent; }

bool InsurancePolicy::isValid() const {
    return !policyNumber_.empty() && coveragePercent_ >= 0.0 && coveragePercent_ <= 100.0;
}

double InsurancePolicy::calculateCoveredAmount(double totalAmount) const {
    return totalAmount * coveragePercent_ / 100.0;
}

double InsurancePolicy::calculatePatientShare(double totalAmount) const {
    return totalAmount - calculateCoveredAmount(totalAmount);
}

std::string InsurancePolicy::describe() const {
    return providerName_ + " policy " + policyNumber_;
}

Payment::Payment() : id_(0), amount_(0.0), method_(Method::Cash) {}

Payment::Payment(int id, double amount, Method method, const std::string& paymentDate)
    : id_(id), amount_(amount), method_(method), paymentDate_(paymentDate) {}

int Payment::getId() const { return id_; }
double Payment::getAmount() const { return amount_; }
Payment::Method Payment::getMethod() const { return method_; }
const std::string& Payment::getPaymentDate() const { return paymentDate_; }

std::string Payment::methodToString(Method method) {
    switch (method) {
        case Method::Cash:
            return "cash";
        case Method::Card:
            return "card";
        case Method::Insurance:
            return "insurance";
        case Method::BankTransfer:
            return "bank transfer";
    }
    return "unknown";
}

bool Payment::isPartialOf(double invoiceTotal) const { return amount_ > 0.0 && amount_ < invoiceTotal; }

std::string Payment::describe() const {
    return "Payment #" + std::to_string(id_) + ": " + std::to_string(amount_) + " (" +
           methodToString(method_) + ")";
}

Invoice::Invoice() : id_(0), patientId_(0) {}

Invoice::Invoice(int id, int patientId, const std::string& issuedDate)
    : id_(id), patientId_(patientId), issuedDate_(issuedDate) {}

int Invoice::getId() const { return id_; }
int Invoice::getPatientId() const { return patientId_; }
const std::string& Invoice::getIssuedDate() const { return issuedDate_; }
const std::vector<BillItem>& Invoice::getItems() const { return items_; }
const std::vector<Payment>& Invoice::getPayments() const { return payments_; }

void Invoice::addItem(const BillItem& item) {
    if (!item.isValid()) {
        throw InvalidBillingDataException("Bill item must have positive quantity and non-negative price");
    }
    items_.push_back(item);
}

void Invoice::addPayment(const Payment& payment) {
    if (payment.getAmount() <= 0.0) {
        throw InvalidBillingDataException("Payment amount must be positive");
    }
    payments_.push_back(payment);
}

double Invoice::getTotalAmount() const {
    double total = 0.0;
    for (const BillItem& item : items_) {
        total += item.getTotalCost();
    }
    return total;
}

double Invoice::getPaidAmount() const {
    double paid = 0.0;
    for (const Payment& payment : payments_) {
        paid += payment.getAmount();
    }
    return paid;
}

double Invoice::getRemainingAmount() const {
    const double remaining = getTotalAmount() - getPaidAmount();
    return remaining > 0.0 ? remaining : 0.0;
}

bool Invoice::isFullyPaid() const { return getRemainingAmount() <= 0.0; }

int Invoice::getPaymentCount() const { return static_cast<int>(payments_.size()); }

std::string Invoice::describe() const {
    return "Invoice #" + std::to_string(id_) + " for patient " + std::to_string(patientId_);
}

BillingService::BillingService() : nextInvoiceId_(1), nextItemId_(1), nextPaymentId_(1) {}

int BillingService::createInvoice(int patientId, const std::string& issuedDate) {
    Invoice invoice(nextInvoiceId_, patientId, issuedDate);
    invoices_.push_back(invoice);
    return nextInvoiceId_++;
}

Invoice& BillingService::getInvoiceById(int invoiceId) {
    for (Invoice& invoice : invoices_) {
        if (invoice.getId() == invoiceId) {
            return invoice;
        }
    }
    throw InvalidBillingDataException("No invoice with id " + std::to_string(invoiceId));
}

const Invoice* BillingService::findInvoice(int invoiceId) const {
    for (const Invoice& invoice : invoices_) {
        if (invoice.getId() == invoiceId) {
            return &invoice;
        }
    }
    return nullptr;
}

void BillingService::addConsultationItem(int invoiceId, const std::string& doctorName, double fee) {
    const BillItem item(nextItemId_, "Consultation by " + doctorName, "consultation", fee, 1);
    getInvoiceById(invoiceId).addItem(item);
    ++nextItemId_;
}

void BillingService::addAccommodationItem(int invoiceId, const std::string& bedType,
                                          double dailyRate, int nights) {
    const BillItem item(nextItemId_, "Accommodation (" + bedType + ")", "accommodation",
                        dailyRate, nights);
    getInvoiceById(invoiceId).addItem(item);
    ++nextItemId_;
}

double BillingService::applyInsurance(int invoiceId, const InsurancePolicy& policy) {
    if (!policy.isValid()) {
        throw InvalidInsuranceException("Insurance policy " + policy.describe() + " is not valid");
    }
    Invoice& invoice = getInvoiceById(invoiceId);
    const double covered = policy.calculateCoveredAmount(invoice.getTotalAmount());
    if (covered > 0.0) {
        const Payment insurancePayment(nextPaymentId_, covered, Payment::Method::Insurance,
                                       policy.getValidUntilDate());
        invoice.addPayment(insurancePayment);
        ++nextPaymentId_;
    }
    return covered;
}

void BillingService::registerPatientPayment(int invoiceId, double amount, Payment::Method method,
                                            const std::string& paymentDate) {
    Invoice& invoice = getInvoiceById(invoiceId);
    if (amount > invoice.getRemainingAmount()) {
        throw InsufficientPaymentException("Payment exceeds the remaining amount of invoice " +
                                           std::to_string(invoiceId));
    }
    invoice.addPayment(Payment(nextPaymentId_, amount, method, paymentDate));
    ++nextPaymentId_;
}

std::vector<Invoice> BillingService::getUnpaidInvoices() const {
    std::vector<Invoice> unpaid;
    for (const Invoice& invoice : invoices_) {
        if (!invoice.isFullyPaid()) {
            unpaid.push_back(invoice);
        }
    }
    return unpaid;
}

double BillingService::getTotalRevenue() const {
    double revenue = 0.0;
    for (const Invoice& invoice : invoices_) {
        revenue += invoice.getPaidAmount();
    }
    return revenue;
}

int BillingService::getInvoiceCount() const { return static_cast<int>(invoices_.size()); }

}  // namespace hospital
