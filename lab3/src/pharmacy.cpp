#include "hospital/pharmacy.h"

namespace hospital {

Medicine::Medicine() : id_(0), requiresPrescription_(false), unitPrice_(0.0) {}

Medicine::Medicine(int id, const std::string& name, const std::string& activeSubstance,
                   const std::string& form, bool requiresPrescription, double unitPrice)
    : id_(id), name_(name), activeSubstance_(activeSubstance), form_(form),
      requiresPrescription_(requiresPrescription), unitPrice_(unitPrice) {}

int Medicine::getId() const { return id_; }
const std::string& Medicine::getName() const { return name_; }
const std::string& Medicine::getActiveSubstance() const { return activeSubstance_; }
const std::string& Medicine::getForm() const { return form_; }
bool Medicine::isPrescriptionOnly() const { return requiresPrescription_; }
double Medicine::getUnitPrice() const { return unitPrice_; }

void Medicine::setUnitPrice(double unitPrice) { unitPrice_ = unitPrice; }

bool Medicine::isSafeForPatient(const std::vector<std::string>& patientAllergies) const {
    for (const std::string& allergy : patientAllergies) {
        if (allergy == name_ || allergy == activeSubstance_) {
            return false;
        }
    }
    return true;
}

std::string Medicine::describe() const {
    return name_ + " (" + activeSubstance_ + ", " + form_ + ")";
}

StockBatch::StockBatch() : id_(0), quantity_(0), purchasePrice_(0.0) {}

StockBatch::StockBatch(int id, const std::string& batchNumber, const std::string& expiryDate,
                       int quantity, double purchasePrice)
    : id_(id), batchNumber_(batchNumber), expiryDate_(expiryDate), quantity_(quantity),
      purchasePrice_(purchasePrice) {}

int StockBatch::getId() const { return id_; }
const std::string& StockBatch::getBatchNumber() const { return batchNumber_; }
const std::string& StockBatch::getExpiryDate() const { return expiryDate_; }
int StockBatch::getQuantity() const { return quantity_; }
double StockBatch::getPurchasePrice() const { return purchasePrice_; }

void StockBatch::takeUnits(int amount) {
    if (amount > quantity_) {
        throw MedicineOutOfStockException("Batch " + batchNumber_ + " has only " +
                                          std::to_string(quantity_) + " units");
    }
    quantity_ -= amount;
}

int StockBatch::getStockValue() const { return static_cast<int>(quantity_ * purchasePrice_); }

std::string StockBatch::describe() const {
    return "Batch " + batchNumber_ + " (" + std::to_string(quantity_) + " units)";
}

PharmacyInventory::PharmacyInventory() = default;

void PharmacyInventory::registerMedicine(const Medicine& medicine) {
    medicines_.push_back(medicine);
    stockByMedicine_.emplace_back(medicine.getName(), std::vector<StockBatch>());
}

const std::vector<Medicine>& PharmacyInventory::getMedicines() const { return medicines_; }

const Medicine* PharmacyInventory::findMedicineByName(const std::string& name) const {
    for (const Medicine& medicine : medicines_) {
        if (medicine.getName() == name) {
            return &medicine;
        }
    }
    return nullptr;
}

void PharmacyInventory::addStockBatch(const std::string& medicineName, const StockBatch& batch) {
    if (findMedicineByName(medicineName) == nullptr) {
        throw InvalidPrescriptionException("Unknown medicine: " + medicineName);
    }
    if (batch.getQuantity() <= 0) {
        throw InvalidPrescriptionException("Stock batch must contain at least one unit");
    }
    for (auto& entry : stockByMedicine_) {
        if (entry.first == medicineName) {
            entry.second.push_back(batch);
            return;
        }
    }
}

int PharmacyInventory::getAvailableQuantity(const std::string& medicineName) const {
    for (const auto& entry : stockByMedicine_) {
        if (entry.first == medicineName) {
            int total = 0;
            for (const StockBatch& batch : entry.second) {
                total += batch.getQuantity();
            }
            return total;
        }
    }
    return 0;
}

void PharmacyInventory::dispense(const std::string& medicineName, int units) {
    if (getAvailableQuantity(medicineName) < units) {
        throw MedicineOutOfStockException("Not enough units of " + medicineName);
    }
    int remaining = units;
    for (auto& entry : stockByMedicine_) {
        if (entry.first != medicineName) {
            continue;
        }
        for (StockBatch& batch : entry.second) {
            if (remaining <= 0) {
                return;
            }
            const int fromBatch = batch.getQuantity() < remaining ? batch.getQuantity() : remaining;
            batch.takeUnits(fromBatch);
            remaining -= fromBatch;
        }
    }
}

double PharmacyInventory::dispensePrescription(const Prescription& prescription,
                                               const std::vector<std::string>& patientAllergies) {
    if (!prescription.isValid()) {
        throw InvalidPrescriptionException("Prescription has no medications");
    }
    double totalCost = 0.0;
    for (const std::string& medicineName : prescription.getMedicineNames()) {
        const Medicine* medicine = findMedicineByName(medicineName);
        if (medicine == nullptr) {
            throw InvalidPrescriptionException("Unknown medicine: " + medicineName);
        }
        if (!medicine->isSafeForPatient(patientAllergies)) {
            throw InvalidPrescriptionException("Patient is allergic to " + medicineName);
        }
        dispense(medicineName, 1);
        totalCost += medicine->getUnitPrice();
    }
    return totalCost;
}

double PharmacyInventory::getInventoryValue() const {
    double value = 0.0;
    for (const auto& entry : stockByMedicine_) {
        for (const StockBatch& batch : entry.second) {
            value += batch.getStockValue();
        }
    }
    return value;
}

int PharmacyInventory::getMedicineCount() const { return static_cast<int>(medicines_.size()); }

}  // namespace hospital
