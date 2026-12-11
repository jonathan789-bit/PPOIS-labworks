#pragma once
#include <string>
#include <vector>

namespace hospital {

class PatientFeedback {
public:
    PatientFeedback();
    PatientFeedback(int id, int patientId, int doctorId, int ratingScale5, const std::string& comment);

    int getId() const;
    int getPatientId() const;
    int getDoctorId() const;
    int getRatingScale5() const;
    const std::string& getComment() const;

    // True when the rating is 4 or 5.
    bool isPositive() const;
    // True when the rating is 1 or 2.
    bool isComplaint() const;
    std::string describe() const;

private:
    int id_;
    int patientId_;
    int doctorId_;
    int ratingScale5_;
    std::string comment_;
};

class Notification {
public:
    enum class Channel { Sms, Email, Internal };

    Notification();
    Notification(int id, int recipientPersonId, const std::string& text, Channel channel);

    int getId() const;
    int getRecipientPersonId() const;
    const std::string& getText() const;
    Channel getChannel() const;
    bool isSent() const;

    void markSent();
    static std::string channelToString(Channel channel);
    std::string describe() const;

private:
    int id_;
    int recipientPersonId_;
    std::string text_;
    Channel channel_;
    bool sent_;
};

class NotificationService {
public:
    NotificationService();

    int queueNotification(int recipientPersonId, const std::string& text, Notification::Channel channel);
    // Marks every queued notification of the recipient as sent; returns how many were sent.
    int sendAllForRecipient(int recipientPersonId);
    // Builds the standard appointment reminder text for a given date.
    static std::string buildAppointmentReminderText(const std::string& patientName,
                                                    const std::string& date);
    const std::vector<Notification>& getNotifications() const;
    int getPendingNotificationCount() const;

private:
    std::vector<Notification> notifications_;
    int nextNotificationId_;
};

class HospitalStatistics {
public:
    HospitalStatistics();

    void recordAdmission();
    void recordDischarge();
    void recordRevenue(double amount);
    void recordExpense(double amount);
    void recordPatientServed();

    int getAdmissionCount() const;
    int getDischargeCount() const;
    int getPatientsServed() const;
    double getTotalRevenue() const;
    double getTotalExpenses() const;
    // Revenue minus expenses; negative when the hospital loses money.
    double calculateProfit() const;
    // Net patients currently staying in the hospital (never negative).
    int calculateCurrentlyAdmitted() const;
    double calculateAverageRevenuePerPatient() const;

private:
    int admissionCount_;
    int dischargeCount_;
    int patientsServed_;
    double totalRevenue_;
    double totalExpenses_;
};

class OccupancyReport {
public:
    OccupancyReport();

    void addWardOccupancy(const std::string& wardName, int totalBeds, int occupiedBeds);
    int getWardCount() const;
    double getAverageOccupancyPercent() const;
    // Name of the ward with the highest occupancy (empty when no data).
    std::string getMostLoadedWard() const;
    std::string buildSummaryText() const;

private:
    struct WardOccupancyLine {
        std::string wardName;
        int totalBeds;
        int occupiedBeds;
    };

    std::vector<WardOccupancyLine> lines_;
};

class RevenueReport {
public:
    RevenueReport();

    void addMonthlyRevenue(const std::string& month, double amount);
    double getTotalRevenue() const;
    // Best month by revenue (empty when no data).
    std::string getBestMonth() const;
    double getAverageMonthlyRevenue() const;
    std::string buildSummaryText() const;

private:
    struct MonthlyLine {
        std::string month;
        double amount;
    };

    std::vector<MonthlyLine> lines_;
};

class QualityReport {
public:
    QualityReport();

    void addFeedback(const PatientFeedback& feedback);
    int getFeedbackCount() const;
    double getAverageRating() const;
    int getComplaintCount() const;
    // Simple quality score: average rating scaled to 100 minus 10 per complaint.
    double calculateQualityScore() const;
    std::string buildSummaryText() const;

private:
    std::vector<PatientFeedback> feedbacks_;
};

}  // namespace hospital
