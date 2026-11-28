/*
 * hospital.h - The Nota Hospital simulation.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 *
 * Holds every record and drives the clock. Patients and doctors live in
 * deques (so their addresses stay valid) and are indexed by B-Trees of
 * lightweight references ordered by (name, age, date of birth).
 *
 * Data structures used here:
 *   BTree<PatientRef>   active patient records  (Project 3, + delete in Project 4)
 *   BTree<DoctorRef>    doctor records
 *   IndexedPQ           the waiting room, re-ordered live  (Addition 2)
 *   EventQueue          timed events                        (Addition 3)
 *   DoctorScheduler     availability heap                   (Addition 3)
 *
 * One tick is one minute. The clock runs over a 24-hour day, 0 to 1439.
 */
#ifndef HOSPITAL_H
#define HOSPITAL_H

#include <deque>
#include <string>
#include <vector>

#include "btree.h"
#include "doctor.h"
#include "doctor_scheduler.h"
#include "event_queue.h"
#include "indexed_pq.h"
#include "patient.h"

/*
 * PatientRef / DoctorRef
 * What the B-Trees actually store: the key plus a pointer to the record.
 * Ordering and equality use the key alone, so a patient's condition can
 * change without disturbing their position in the tree.
 */
struct PatientRef {
    PersonKey key;
    Patient *ptr = nullptr;
    bool operator<(const PatientRef &o) const { return key < o.key; }
    bool operator==(const PatientRef &o) const { return key == o.key; }
};

struct DoctorRef {
    PersonKey key;
    Doctor *ptr = nullptr;
    bool operator<(const DoctorRef &o) const { return key < o.key; }
    bool operator==(const DoctorRef &o) const { return key == o.key; }
};

/*
 * Stats
 * Running totals shown on the statistics dashboard.
 */
struct Stats {
    int waiting = 0;
    int beingSeen = 0;
    int discharged = 0;
    int becameCritical = 0;            // patients who hit level 10 while waiting
    long waitSum[11] = {0};            // total wait, indexed by arrival condition
    int waitCount[11] = {0};           // patients counted in waitSum

    /*
     * averageWait
     * Input:  condition - arrival condition level 0..10.
     * Output: mean wait in ticks for patients who arrived at that level,
     *         or 0 if none have been seen yet.
     */
    double averageWait(int condition) const
    {
        if (condition < 0 || condition > 10 || waitCount[condition] == 0)
            return 0.0;
        return (double)waitSum[condition] / waitCount[condition];
    }
};

class Hospital {
public:
    Hospital() : patientTree_(3), doctorTree_(3) {}

    /* ---- setup ---- */

    /*
     * addPatient
     * Registers a patient and queues their arrival event.
     * Input:  p - the patient record to copy in.
     * Output: none (void).
     */
    void addPatient(const Patient &p);

    /*
     * addDoctor
     * Registers a doctor and queues their shift start and end events.
     * Input:  d - the doctor record to copy in.
     * Output: none (void).
     */
    void addDoctor(const Doctor &d);

    /*
     * start
     * Puts the clock at tick 0 and applies anything already due, so
     * doctors whose shift covers midnight begin on shift.
     * Output: none (void).
     */
    void start();

    /* ---- running the clock ---- */

    /*
     * stepTick
     * Advances the clock one tick and handles everything due.
     * Output: none (void).
     */
    void stepTick();

    /*
     * skipToNextEvent
     * Jumps the clock straight to the next queued event's tick, so quiet
     * stretches do not have to be stepped through one tick at a time.
     * Output: none (void). Does nothing if no events remain.
     */
    void skipToNextEvent();

    /* ---- reading the state (for the views) ---- */

    int tick() const { return tick_; }
    const Stats &stats() const { return stats_; }
    const IndexedPQ &triage() const { return triage_; }
    const std::deque<std::string> &log() const { return log_; }
    int queuedEvents() const { return (int)events_.size(); }
    int nextEventTick() const { return events_.nextTick(); }

    // Patients currently being treated, and every doctor, for the views.
    std::vector<const Patient *> inTreatment() const;
    std::vector<const Doctor *> doctors() const;

    /*
     * activePatientCount
     * Output: how many patient records are in the B-Tree right now.
     *         Discharged patients are deleted from it, so this is the
     *         number of patients currently in the hospital.
     */
    int activePatientCount() const { return patientTree_.size(); }

    /*
     * findPatients
     * Lookup feature: finds active patients whose name starts with the
     * query, case-insensitively, by walking the B-Tree in sorted order.
     * Input:  query - what the user typed.
     * Output: matching patient records, at most 12.
     */
    std::vector<const Patient *> findPatients(const std::string &query) const;

    /*
     * findDoctors
     * Same lookup over the doctor B-Tree.
     * Input:  query - what the user typed.
     * Output: matching doctor records, at most 12.
     */
    std::vector<const Doctor *> findDoctors(const std::string &query) const;

    /*
     * clockString
     * Output: the current tick as "HH:MM (day N)".
     */
    std::string clockString() const;

private:
    int tick_ = 0;
    std::deque<Patient> patientStore_;   // owns patient records
    std::deque<Doctor> doctorStore_;     // owns doctor records

    BTree<PatientRef> patientTree_;      // active patients only
    BTree<DoctorRef> doctorTree_;

    IndexedPQ triage_;                   // Addition 2
    EventQueue events_;                  // Addition 3
    DoctorScheduler scheduler_;          // Addition 3

    Stats stats_;
    std::deque<std::string> log_;        // last 20 events, newest last

    /*
     * processDue
     * Handles every event due at the current tick, then pairs free
     * doctors with waiting patients.
     */
    void processDue();

    void handleArrival(const PersonKey &k);
    void handleWorsens(const PersonKey &k);
    void handleTreatmentDone(const PersonKey &k);
    void handleShiftStart(const PersonKey &k);
    void handleShiftEnd(const PersonKey &k);

    /*
     * assignDoctors
     * While a doctor is free and a patient is waiting, pairs the best
     * doctor with the highest-priority patient and schedules that
     * visit's TreatmentDone event.
     */
    void assignDoctors();

    Patient *findPatient(const PersonKey &k);
    Doctor *findDoctor(const PersonKey &k);

    /*
     * note
     * Appends a line to the scrolling event log, keeping the last 20.
     */
    void note(const std::string &line);
};

#endif
