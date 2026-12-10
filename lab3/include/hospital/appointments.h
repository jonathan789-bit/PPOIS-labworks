#pragma once
#include <string>
#include <vector>

#include "hospital/exceptions.h"

namespace hospital {

class TimeSlot {
public:
    TimeSlot();
    TimeSlot(int id, const std::string& date, int startHour, int endHour);

    int getId() const;
    const std::string& getDate() const;
    int getStartHour() const;
    int getEndHour() const;
    bool isBooked() const;

    void book();
    void release();
    // True when both slots are on the same date and overlap in hours.
    bool overlaps(const TimeSlot& other) const;
    int getDurationHours() const;
    std::string describe() const;

private:
    int id_;
    std::string date_;
    int startHour_;
    int endHour_;
    bool booked_;
};

class Appointment {
public:
    enum class Status { Scheduled, Completed, Cancelled, NoShow };

    Appointment();
    Appointment(int id, int patientId, int doctorId, const TimeSlot& slot,
                const std::string& reason, bool urgent);

    int getId() const;
    int getPatientId() const;
    int getDoctorId() const;
    const TimeSlot& getSlot() const;
    const std::string& getReason() const;
    bool isUrgent() const;
    Status getStatus() const;

    void cancel();
    void markCompleted();
    void markNoShow();
    void reschedule(const TimeSlot& newSlot);
    // A scheduled appointment with an occupied slot is considered active.
    bool isActive() const;
    std::string statusToString() const;
    std::string describe() const;

private:
    int id_;
    int patientId_;
    int doctorId_;
    TimeSlot slot_;
    std::string reason_;
    bool urgent_;
    Status status_;
};

class Schedule {
public:
    Schedule();

    // Adds a free slot to the schedule; throws InvalidAppointmentDataException on bad hours.
    void addSlot(const TimeSlot& slot);
    const std::vector<TimeSlot>& getSlots() const;
    int getFreeSlotCount() const;
    // Finds the first free slot on the given date; returns nullptr when none is left.
    const TimeSlot* findFreeSlot(const std::string& date) const;
    // Books the first free slot on the date; throws when the day is fully booked.
    TimeSlot bookNextFreeSlot(const std::string& date);
    // True when the given slot overlaps any slot already booked in this schedule.
    bool hasConflict(const TimeSlot& slot) const;
    double getLoadPercent() const;

private:
    std::vector<TimeSlot> slots_;
};

class AppointmentManager {
public:
    AppointmentManager();

    // Creates an appointment for the first free slot of the doctor's schedule.
    // Throws InvalidAppointmentDataException, AppointmentConflictException or
    // AppointmentNotFoundException depending on the failure reason.
    int createAppointment(int patientId, int doctorId, Schedule& doctorSchedule,
                          const std::string& date, const std::string& reason, bool urgent);
    void cancelAppointment(int appointmentId);
    void completeAppointment(int appointmentId);
    const Appointment* findAppointment(int appointmentId) const;
    std::vector<Appointment> getAppointmentsForPatient(int patientId) const;
    std::vector<Appointment> getAppointmentsForDoctor(int doctorId) const;
    int getActiveAppointmentCount() const;
    int getAppointmentCount() const;

private:
    std::vector<Appointment> appointments_;
    int nextAppointmentId_;
};

}  // namespace hospital
