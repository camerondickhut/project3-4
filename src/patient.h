/*
 * patient.h - A patient waiting for or receiving treatment.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * Condition level runs 0 (healthy) to 10 (critical), as the assignment
 * specifies. A patient who waits longer than worsenInterval ticks without
 * being seen moves up one condition level; reaching 10 while still waiting
 * counts as becoming critical, which the statistics dashboard reports.
 */
#ifndef PATIENT_H
#define PATIENT_H

#include "person.h"

// Where a patient is in their visit.
enum class PatientStatus { Waiting, BeingSeen, Discharged };

class Patient : public Person {
public:
    Patient() = default;

    /*
     * Patient
     * Input:  name, age, dob - identity; arrivalTick - tick the patient
     *         reaches the hospital; condition - starting level 0..10;
     *         worsenInterval - ticks of waiting before the level rises.
     */
    Patient(std::string name, int age, std::string dob, int arrivalTick,
            int condition, int worsenInterval)
        : Person(std::move(name), age, std::move(dob)),
          arrivalTick_(arrivalTick), condition_(condition),
          arrivalCondition_(condition), worsenInterval_(worsenInterval) {}

    int arrivalTick() const { return arrivalTick_; }
    int condition() const { return condition_; }
    int worsenInterval() const { return worsenInterval_; }
    PatientStatus status() const { return status_; }
    void setStatus(PatientStatus s) { status_ = s; }

    /*
     * setCondition
     * Changes the condition level, clamped to 0..10. Records that the
     * patient became critical if the new level reaches 10 while waiting.
     * Input:  level - the new condition level.
     * Output: none (void).
     */
    void setCondition(int level)
    {
        if (level < 0) level = 0;
        if (level > 10) level = 10;
        condition_ = level;
        if (condition_ == 10 && status_ == PatientStatus::Waiting)
            becameCritical_ = true;
    }

    bool becameCritical() const { return becameCritical_; }

    int seenTick() const { return seenTick_; }
    void setSeenTick(int t) { seenTick_ = t; }
    int dischargeTick() const { return dischargeTick_; }
    void setDischargeTick(int t) { dischargeTick_ = t; }

    /*
     * waitTicks
     * Output: ticks between arrival and first being seen, or -1 if the
     *         patient has not been seen yet.
     */
    int waitTicks() const { return (seenTick_ < 0) ? -1 : seenTick_ - arrivalTick_; }

    /*
     * nextWorsenDelay
     * How long this patient can wait before their condition rises another
     * level. Deterioration accelerates: the sicker a patient already is,
     * the sooner they get worse again, so an untreated patient climbs
     * toward critical faster the longer they are left.
     * Output: the delay in ticks, never shorter than 10.
     */
    int nextWorsenDelay() const
    {
        int d = worsenInterval_ - 3 * condition_;
        return (d < 15) ? 15 : d;
    }

    int arrivalCondition() const { return arrivalCondition_; }

    // Name of the doctor currently treating this patient ("" if none).
    const std::string &doctorName() const { return doctorName_; }
    void setDoctorName(std::string n) { doctorName_ = std::move(n); }

private:
    int arrivalTick_ = 0;
    int condition_ = 0;
    int arrivalCondition_ = 0;
    int worsenInterval_ = 30;
    int seenTick_ = -1;
    int dischargeTick_ = -1;
    bool becameCritical_ = false;
    PatientStatus status_ = PatientStatus::Waiting;
    std::string doctorName_;
};

#endif
