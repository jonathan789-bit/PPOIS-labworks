#pragma once
#include <string>
#include <utility>
#include <vector>

#include "hospital/exceptions.h"
#include "hospital/records.h"

namespace hospital {

class Medicine {
public:
    Medicine();
    Medicine(int id, const std::string& name, const std::string& activeSubstance,
             const std::string& form, bool requiresPrescription, double unitPrice);

    int getId() const;
    const std::string& getName() const;
    const std::string& getActiveSubstance() const;
    const std::string& getForm() const;
    bool isPrescriptionOnly() const;
    double getUnitPrice() const;

    void setUnitPrice(double unitPrice);
    // True when the patient is not allergic to the active substance or the medicine name.
    bool isSafeForPatient(const std::vector<std::string>& patientAllergies) const;
    std::string describe() const;

private:
    int id_;
    std::string name_;
    std::string activeSubstance_;
    std::string form_;
    bool requiresPrescription_;
    double unitPrice_;
};

class StockBatch {
public:
    StockBatch();
    StockBatch(int id, const std::string& batchNumber, const std::string& expiryDate,
               int quantity, double purchasePrice);

    int getId() const;
    const std::string& getBatchNumber() const;
    const std::string& getExpiryDate() const;
    int getQuantity() const;
    double getPurchasePrice() const;

    // Takes the given amount from the batch; throws when not enough units remain.
    void takeUnits(int amount);
    int getStockValue() const;
    std::string describe() const;

private:
    int id_;
    std::string batchNumber_;
    std::string expiryDate_;
    int quantity_;
    double purchasePrice_;
};

class PharmacyInventory {
public:
    PharmacyInventory();

    void registerMedicine(const Medicine& medicine);
    const std::vector<Medicine>& getMedicines() const;
    const Medicine* findMedicineByName(const std::string& name) const;
    // Adds a stock batch for the medicine; throws InvalidPrescriptionException
    // when the medicine is unknown or the batch is empty.
    void addStockBatch(const std::string& medicineName, const StockBatch& batch);
    int getAvailableQuantity(const std::string& medicineName) const;
    // Dispenses units of the medicine; throws MedicineOutOfStockException when short.
    void dispense(const std::string& medicineName, int units);
    // Dispenses every medicine of the prescription, checking stock and patient allergies.
    double dispensePrescription(const Prescription& prescription,
                                const std::vector<std::string>& patientAllergies);
    double getInventoryValue() const;
    int getMedicineCount() const;

private:
    std::vector<Medicine> medicines_;
    std::vector<std::pair<std::string, std::vector<StockBatch>>> stockByMedicine_;
};

}  // namespace hospital
