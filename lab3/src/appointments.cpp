#include "hospital/appointments.h"

namespace hospital {

TimeSlot::TimeSlot() : id_(0), startHour_(0), endHour_(0), booked_(false) {}

TimeSlot::TimeSlot(int id, const std::string& date, int startHour, int endHour)
    : id_(id), date_(date), startHour_(startHour), endHour_(endHour), booked_(false) {}

int TimeSlot::getId() const { return id_; }
const std::string& TimeSlot::getDate() const { return date_; }
int TimeSlot::getStartHour() const { return startHour_; }
int TimeSlot::getEndHour() const { return endHour_; }
bool TimeSlot::isBooked() const { return booked_; }

void TimeSlot::book() { booked_ = true; }
void TimeSlot::release() { booked_ = false; }

bool TimeSlot::overlaps(const TimeSlot& other) const {
    if (date_ != other.date_) {
        return false;
    }
    return startHour_ < other.endHour_ && other.startHour_ < endHour_;
}

int TimeSlot::getDurationHours() const {
    if (endHour_ <= startHour_) {
        return 0;
    }
    return endHour_ - startHour_;
}

std::string TimeSlot::describe() const {
    return date_ + " " + std::to_string(startHour_) + ":00-" + std::to_string(endHour_) + ":00";
}

Appointment::Appointment()
    : id_(0), patientId_(0), doctorId_(0), urgent_(false), status_(Status::Scheduled) {}

Appointment::Appointment(int id, int patientId, int doctorId, const TimeSlot& slot,
                         const std::string& reason, bool urgent)
    : id_(id), patientId_(patientId), doctorId_(doctorId), slot_(slot), reason_(reason),
      urgent_(urgent), status_(Status::Scheduled) {
    slot_.book();
}

int Appointment::getId() const { return id_; }
int Appointment::getPatientId() const { return patientId_; }
int Appointment::getDoctorId() const { return doctorId_; }
const TimeSlot& Appointment::getSlot() const { return slot_; }
const std::string& Appointment::getReason() const { return reason_; }
bool Appointment::isUrgent() const { return urgent_; }
Appointment::Status Appointment::getStatus() const { return status_; }

void Appointment::cancel() { status_ = Status::Cancelled; }
void Appointment::markCompleted() { status_ = Status::Completed; }
void Appointment::markNoShow() { status_ = Status::NoShow; }

void Appointment::reschedule(const TimeSlot& newSlot) {
    slot_.release();
    slot_ = newSlot;
    slot_.book();
    status_ = Status::Scheduled;
}

bool Appointment::isActive() const { return status_ == Status::Scheduled && slot_.isBooked(); }

std::string Appointment::statusToString() const {
    switch (status_) {
        case Status::Scheduled:
            return "scheduled";
        case Status::Completed:
            return "completed";
        case Status::Cancelled:
            return "cancelled";
        case Status::NoShow:
            return "no-show";
    }
    return "unknown";
}

std::string Appointment::describe() const {
    return "Appointment #" + std::to_string(id_) + " on " + slot_.describe() + " [" +
           statusToString() + "]";
}

Schedule::Schedule() = default;

void Schedule::addSlot(const TimeSlot& slot) {
    if (slot.getEndHour() <= slot.getStartHour()) {
        throw InvalidAppointmentDataException("Slot end hour must be after start hour");
    }
    slots_.push_back(slot);
}

const std::vector<TimeSlot>& Schedule::getSlots() const { return slots_; }

int Schedule::getFreeSlotCount() const {
    int freeSlots = 0;
    for (const TimeSlot& slot : slots_) {
        if (!slot.isBooked()) {
            ++freeSlots;
        }
    }
    return freeSlots;
}

const TimeSlot* Schedule::findFreeSlot(const std::string& date) const {
    for (const TimeSlot& slot : slots_) {
        if (slot.getDate() == date && !slot.isBooked()) {
            return &slot;
        }
    }
    return nullptr;
}

TimeSlot Schedule::bookNextFreeSlot(const std::string& date) {
    for (TimeSlot& slot : slots_) {
        if (slot.getDate() == date && !slot.isBooked()) {
            slot.book();
            return slot;
        }
    }
    throw AppointmentNotFoundException("No free slot on " + date);
}

bool Schedule::hasConflict(const TimeSlot& slot) const {
    for (const TimeSlot& existing : slots_) {
        if (existing.isBooked() && existing.overlaps(slot)) {
            return true;
        }
    }
    return false;
}

double Schedule::getLoadPercent() const {
    if (slots_.empty()) {
        return 0.0;
    }
    const int booked = static_cast<int>(slots_.size()) - getFreeSlotCount();
    return 100.0 * booked / static_cast<int>(slots_.size());
}

AppointmentManager::AppointmentManager() : nextAppointmentId_(1) {}

int AppointmentManager::createAppointment(int patientId, int doctorId, Schedule& doctorSchedule,
                                          const std::string& date, const std::string& reason,
                                          bool urgent) {
    if (patientId <= 0 || doctorId <= 0) {
        throw InvalidAppointmentDataException("Patient and doctor ids must be positive");
    }
    const TimeSlot* freeSlot = doctorSchedule.findFreeSlot(date);
    if (freeSlot == nullptr) {
        throw AppointmentNotFoundException("Doctor has no free slot on " + date);
    }
    if (doctorSchedule.hasConflict(*freeSlot)) {
        throw AppointmentConflictException("Slot on " + date + " conflicts with another appointment");
    }
    TimeSlot bookedSlot = doctorSchedule.bookNextFreeSlot(date);
    Appointment appointment(nextAppointmentId_, patientId, doctorId, bookedSlot, reason, urgent);
    appointments_.push_back(appointment);
    return nextAppointmentId_++;
}

void AppointmentManager::cancelAppointment(int appointmentId) {
    for (Appointment& appointment : appointments_) {
        if (appointment.getId() == appointmentId) {
            appointment.cancel();
            return;
        }
    }
    throw AppointmentNotFoundException("No appointment with id " + std::to_string(appointmentId));
}

void AppointmentManager::completeAppointment(int appointmentId) {
    for (Appointment& appointment : appointments_) {
        if (appointment.getId() == appointmentId) {
            appointment.markCompleted();
            return;
        }
    }
    throw AppointmentNotFoundException("No appointment with id " + std::to_string(appointmentId));
}

const Appointment* AppointmentManager::findAppointment(int appointmentId) const {
    for (const Appointment& appointment : appointments_) {
        if (appointment.getId() == appointmentId) {
            return &appointment;
        }
    }
    return nullptr;
}

std::vector<Appointment> AppointmentManager::getAppointmentsForPatient(int patientId) const {
    std::vector<Appointment> result;
    for (const Appointment& appointment : appointments_) {
        if (appointment.getPatientId() == patientId) {
            result.push_back(appointment);
        }
    }
    return result;
}

std::vector<Appointment> AppointmentManager::getAppointmentsForDoctor(int doctorId) const {
    std::vector<Appointment> result;
    for (const Appointment& appointment : appointments_) {
        if (appointment.getDoctorId() == doctorId) {
            result.push_back(appointment);
        }
    }
    return result;
}

int AppointmentManager::getActiveAppointmentCount() const {
    int active = 0;
    for (const Appointment& appointment : appointments_) {
        if (appointment.isActive()) {
            ++active;
        }
    }
    return active;
}

int AppointmentManager::getAppointmentCount() const {
    return static_cast<int>(appointments_.size());
}

}  // namespace hospital
