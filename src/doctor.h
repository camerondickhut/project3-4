/*
 * doctor.h - A doctor, their skill level and their shift.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * Skill runs 1 (slowest) to 5 (fastest). Treatment time depends on both
 * the doctor's skill and how bad the patient's condition is, so skilled
 * doctors clear the queue faster. Shifts are given in ticks since midnight
 * and may wrap past midnight (for example 22:00 to 06:00).
 */
#ifndef DOCTOR_H
#define DOCTOR_H

#include "person.h"

class Doctor : public Person {
public:
    Doctor() = default;

    /*
     * Doctor
     * Input:  name, age, dob - identity; skill - 1..5;
     *         shiftStart, shiftEnd - ticks since midnight (0..1439).
     */
    Doctor(std::string name, int age, std::string dob, int skill,
           int shiftStart, int shiftEnd)
        : Person(std::move(name), age, std::move(dob)), skill_(skill),
          shiftStart_(shiftStart), shiftEnd_(shiftEnd) {}

    int skill() const { return skill_; }
    int shiftStart() const { return shiftStart_; }
    int shiftEnd() const { return shiftEnd_; }

    /*
     * onShiftAt
     * Input:  tick - minutes since midnight, 0..1439.
     * Output: true if this doctor is scheduled to be working at that tick.
     *         Handles shifts that wrap past midnight.
     */
    bool onShiftAt(int tick) const
    {
        int t = tick % 1440;
        if (shiftStart_ <= shiftEnd_)
            return t >= shiftStart_ && t < shiftEnd_;
        return t >= shiftStart_ || t < shiftEnd_;   // overnight shift
    }

    /*
     * treatmentTicks
     * Input:  condition - the patient's condition level, 0..10.
     * Output: how many ticks this doctor needs to treat that patient.
     *         Worse conditions take longer; higher skill is faster.
     */
    int treatmentTicks(int condition) const
    {
        int base = 10 + 4 * condition;      // 10..50 ticks
        int t = base - 3 * (skill_ - 1);    // up to 12 ticks faster
        return (t < 5) ? 5 : t;
    }

    // Simulation state: tick this doctor is next free, and who they have.
    int nextFreeTick() const { return nextFreeTick_; }
    void setNextFreeTick(int t) { nextFreeTick_ = t; }
    bool busy() const { return busy_; }
    void setBusy(bool b) { busy_ = b; }
    const PersonKey &currentPatient() const { return currentPatient_; }
    void setCurrentPatient(const PersonKey &k) { currentPatient_ = k; }

private:
    int skill_ = 1;
    int shiftStart_ = 0;
    int shiftEnd_ = 0;
    int nextFreeTick_ = 0;
    bool busy_ = false;
    PersonKey currentPatient_;
};

#endif
