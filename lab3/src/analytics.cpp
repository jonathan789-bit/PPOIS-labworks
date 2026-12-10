#include "hospital/analytics.h"

namespace hospital {

PatientFeedback::PatientFeedback() : id_(0), patientId_(0), doctorId_(0), ratingScale5_(0) {}

PatientFeedback::PatientFeedback(int id, int patientId, int doctorId, int ratingScale5,
                                 const std::string& comment)
    : id_(id), patientId_(patientId), doctorId_(doctorId), ratingScale5_(ratingScale5),
      comment_(comment) {}

int PatientFeedback::getId() const { return id_; }
int PatientFeedback::getPatientId() const { return patientId_; }
int PatientFeedback::getDoctorId() const { return doctorId_; }
int PatientFeedback::getRatingScale5() const { return ratingScale5_; }
const std::string& PatientFeedback::getComment() const { return comment_; }

bool PatientFeedback::isPositive() const { return ratingScale5_ >= 4; }

bool PatientFeedback::isComplaint() const { return ratingScale5_ <= 2; }

std::string PatientFeedback::describe() const {
    return "Feedback #" + std::to_string(id_) + ": " + std::to_string(ratingScale5_) + "/5";
}

Notification::Notification() : id_(0), recipientPersonId_(0), channel_(Channel::Internal), sent_(false) {}

Notification::Notification(int id, int recipientPersonId, const std::string& text, Channel channel)
    : id_(id), recipientPersonId_(recipientPersonId), text_(text), channel_(channel), sent_(false) {}

int Notification::getId() const { return id_; }
int Notification::getRecipientPersonId() const { return recipientPersonId_; }
const std::string& Notification::getText() const { return text_; }
Notification::Channel Notification::getChannel() const { return channel_; }
bool Notification::isSent() const { return sent_; }

void Notification::markSent() { sent_ = true; }

std::string Notification::channelToString(Channel channel) {
    switch (channel) {
        case Channel::Sms:
            return "sms";
        case Channel::Email:
            return "email";
        case Channel::Internal:
            return "internal";
    }
    return "unknown";
}

std::string Notification::describe() const {
    return "Notification #" + std::to_string(id_) + " via " + channelToString(channel_);
}

NotificationService::NotificationService() : nextNotificationId_(1) {}

int NotificationService::queueNotification(int recipientPersonId, const std::string& text,
                                           Notification::Channel channel) {
    Notification notification(nextNotificationId_, recipientPersonId, text, channel);
    notifications_.push_back(notification);
    return nextNotificationId_++;
}

int NotificationService::sendAllForRecipient(int recipientPersonId) {
    int sentCount = 0;
    for (Notification& notification : notifications_) {
        if (notification.getRecipientPersonId() == recipientPersonId && !notification.isSent()) {
            notification.markSent();
            ++sentCount;
        }
    }
    return sentCount;
}

std::string NotificationService::buildAppointmentReminderText(const std::string& patientName,
                                                              const std::string& date) {
    return "Dear " + patientName + ", you have an appointment on " + date + ".";
}

const std::vector<Notification>& NotificationService::getNotifications() const {
    return notifications_;
}

int NotificationService::getPendingNotificationCount() const {
    int pending = 0;
    for (const Notification& notification : notifications_) {
        if (!notification.isSent()) {
            ++pending;
        }
    }
    return pending;
}

HospitalStatistics::HospitalStatistics()
    : admissionCount_(0), dischargeCount_(0), patientsServed_(0), totalRevenue_(0.0),
      totalExpenses_(0.0) {}

void HospitalStatistics::recordAdmission() { ++admissionCount_; }
void HospitalStatistics::recordDischarge() { ++dischargeCount_; }
void HospitalStatistics::recordRevenue(double amount) { totalRevenue_ += amount; }
void HospitalStatistics::recordExpense(double amount) { totalExpenses_ += amount; }
void HospitalStatistics::recordPatientServed() { ++patientsServed_; }

int HospitalStatistics::getAdmissionCount() const { return admissionCount_; }
int HospitalStatistics::getDischargeCount() const { return dischargeCount_; }
int HospitalStatistics::getPatientsServed() const { return patientsServed_; }
double HospitalStatistics::getTotalRevenue() const { return totalRevenue_; }
double HospitalStatistics::getTotalExpenses() const { return totalExpenses_; }

double HospitalStatistics::calculateProfit() const { return totalRevenue_ - totalExpenses_; }

int HospitalStatistics::calculateCurrentlyAdmitted() const {
    const int currently = admissionCount_ - dischargeCount_;
    return currently > 0 ? currently : 0;
}

double HospitalStatistics::calculateAverageRevenuePerPatient() const {
    if (patientsServed_ == 0) {
        return 0.0;
    }
    return totalRevenue_ / patientsServed_;
}

OccupancyReport::OccupancyReport() = default;

void OccupancyReport::addWardOccupancy(const std::string& wardName, int totalBeds, int occupiedBeds) {
    lines_.push_back({wardName, totalBeds, occupiedBeds});
}

int OccupancyReport::getWardCount() const { return static_cast<int>(lines_.size()); }

double OccupancyReport::getAverageOccupancyPercent() const {
    if (lines_.empty()) {
        return 0.0;
    }
    double sum = 0.0;
    for (const WardOccupancyLine& line : lines_) {
        if (line.totalBeds > 0) {
            sum += 100.0 * line.occupiedBeds / line.totalBeds;
        }
    }
    return sum / static_cast<int>(lines_.size());
}

std::string OccupancyReport::getMostLoadedWard() const {
    if (lines_.empty()) {
        return "";
    }
    const WardOccupancyLine* best = &lines_[0];
    for (const WardOccupancyLine& line : lines_) {
        const double bestRatio = best->totalBeds > 0 ? static_cast<double>(best->occupiedBeds) / best->totalBeds : 0.0;
        const double lineRatio = line.totalBeds > 0 ? static_cast<double>(line.occupiedBeds) / line.totalBeds : 0.0;
        if (lineRatio > bestRatio) {
            best = &line;
        }
    }
    return best->wardName;
}

std::string OccupancyReport::buildSummaryText() const {
    return "Occupancy report: " + std::to_string(getWardCount()) + " wards, average " +
           std::to_string(static_cast<int>(getAverageOccupancyPercent())) + "%";
}

RevenueReport::RevenueReport() = default;

void RevenueReport::addMonthlyRevenue(const std::string& month, double amount) {
    lines_.push_back({month, amount});
}

double RevenueReport::getTotalRevenue() const {
    double total = 0.0;
    for (const MonthlyLine& line : lines_) {
        total += line.amount;
    }
    return total;
}

std::string RevenueReport::getBestMonth() const {
    if (lines_.empty()) {
        return "";
    }
    const MonthlyLine* best = &lines_[0];
    for (const MonthlyLine& line : lines_) {
        if (line.amount > best->amount) {
            best = &line;
        }
    }
    return best->month;
}

double RevenueReport::getAverageMonthlyRevenue() const {
    if (lines_.empty()) {
        return 0.0;
    }
    return getTotalRevenue() / static_cast<int>(lines_.size());
}

std::string RevenueReport::buildSummaryText() const {
    return "Revenue report: total " + std::to_string(static_cast<int>(getTotalRevenue())) +
           ", best month " + getBestMonth();
}

QualityReport::QualityReport() = default;

void QualityReport::addFeedback(const PatientFeedback& feedback) { feedbacks_.push_back(feedback); }

int QualityReport::getFeedbackCount() const { return static_cast<int>(feedbacks_.size()); }

double QualityReport::getAverageRating() const {
    if (feedbacks_.empty()) {
        return 0.0;
    }
    double sum = 0.0;
    for (const PatientFeedback& feedback : feedbacks_) {
        sum += feedback.getRatingScale5();
    }
    return sum / static_cast<int>(feedbacks_.size());
}

int QualityReport::getComplaintCount() const {
    int complaints = 0;
    for (const PatientFeedback& feedback : feedbacks_) {
        if (feedback.isComplaint()) {
            ++complaints;
        }
    }
    return complaints;
}

double QualityReport::calculateQualityScore() const {
    const double score = getAverageRating() * 20.0 - 10.0 * getComplaintCount();
    return score > 0.0 ? score : 0.0;
}

std::string QualityReport::buildSummaryText() const {
    return "Quality report: " + std::to_string(getFeedbackCount()) + " feedback entries, score " +
           std::to_string(static_cast<int>(calculateQualityScore()));
}

}  // namespace hospital
