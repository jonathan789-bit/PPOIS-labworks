#pragma once
#include <string>
#include <vector>

#include "hospital/exceptions.h"

namespace hospital {

class BillItem {
public:
    BillItem();
    BillItem(int id, const std::string& description, const std::string& itemType,
             double unitPrice, int quantity);

    int getId() const;
    const std::string& getDescription() const;
    const std::string& getItemType() const;
    double getUnitPrice() const;
    int getQuantity() const;

    void setUnitPrice(double unitPrice);
    void setQuantity(int quantity);
    // Total cost of this line: unit price times quantity.
    double getTotalCost() const;
    // True when the quantity is positive and the price is not negative.
    bool isValid() const;
    std::string describe() const;

private:
    int id_;
    std::string description_;
    std::string itemType_;
    double unitPrice_;
    int quantity_;
};

class InsurancePolicy {
public:
    InsurancePolicy();
    InsurancePolicy(int id, const std::string& providerName, const std::string& policyNumber,
                    double coveragePercent, const std::string& validUntilDate);

    int getId() const;
    const std::string& getProviderName() const;
    const std::string& getPolicyNumber() const;
    double getCoveragePercent() const;
    const std::string& getValidUntilDate() const;

    void setCoveragePercent(double coveragePercent);
    // A policy is valid when the coverage is between 0 and 100 and the number is not empty.
    bool isValid() const;
    // Part of the amount covered by the insurance company.
    double calculateCoveredAmount(double totalAmount) const;
    // Part of the amount the patient pays themselves.
    double calculatePatientShare(double totalAmount) const;
    std::string describe() const;

private:
    int id_;
    std::string providerName_;
    std::string policyNumber_;
    double coveragePercent_;
    std::string validUntilDate_;
};

class Payment {
public:
    enum class Method { Cash, Card, Insurance, BankTransfer };

    Payment();
    Payment(int id, double amount, Method method, const std::string& paymentDate);

    int getId() const;
    double getAmount() const;
    Method getMethod() const;
    const std::string& getPaymentDate() const;

    static std::string methodToString(Method method);
    bool isPartialOf(double invoiceTotal) const;
    std::string describe() const;

private:
    int id_;
    double amount_;
    Method method_;
    std::string paymentDate_;
};

class Invoice {
public:
    Invoice();
    Invoice(int id, int patientId, const std::string& issuedDate);

    int getId() const;
    int getPatientId() const;
    const std::string& getIssuedDate() const;
    const std::vector<BillItem>& getItems() const;
    const std::vector<Payment>& getPayments() const;

    // Adds a bill line; throws InvalidBillingDataException when the item is not valid.
    void addItem(const BillItem& item);
    // Adds a payment; throws InvalidBillingDataException for non-positive amounts.
    void addPayment(const Payment& payment);
    double getTotalAmount() const;
    double getPaidAmount() const;
    double getRemainingAmount() const;
    bool isFullyPaid() const;
    int getPaymentCount() const;
    std::string describe() const;

private:
    int id_;
    int patientId_;
    std::string issuedDate_;
    std::vector<BillItem> items_;
    std::vector<Payment> payments_;
};

class BillingService {
public:
    BillingService();

    // Creates an empty invoice for the patient and returns its id.
    int createInvoice(int patientId, const std::string& issuedDate);
    const Invoice* findInvoice(int invoiceId) const;
    // Adds a consultation line to the invoice using the doctor's fee.
    void addConsultationItem(int invoiceId, const std::string& doctorName, double fee);
    // Adds a bed (accommodation) line to the invoice.
    void addAccommodationItem(int invoiceId, const std::string& bedType, double dailyRate, int nights);
    // Applies the insurance policy to the invoice and registers the covered part as a payment.
    // Returns the covered amount. Throws InvalidInsuranceException for an invalid policy.
    double applyInsurance(int invoiceId, const InsurancePolicy& policy);
    // Registers a patient payment; throws InsufficientPaymentException when the payment
    // exceeds the remaining amount of the invoice.
    void registerPatientPayment(int invoiceId, double amount, Payment::Method method,
                                const std::string& paymentDate);
    std::vector<Invoice> getUnpaidInvoices() const;
    double getTotalRevenue() const;
    int getInvoiceCount() const;

private:
    Invoice& getInvoiceById(int invoiceId);

    std::vector<Invoice> invoices_;
    int nextInvoiceId_;
    int nextItemId_;
    int nextPaymentId_;
};

}  // namespace hospital
