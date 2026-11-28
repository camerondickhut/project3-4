/*
 * doctor_scheduler.h - Availability heap for on-shift doctors.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * Project #4, Addition 3 (doctor availability heap).
 *
 * Holds the doctors who are on shift and not currently treating anyone,
 * ordered by the tick they became free, then by skill (highest first) so
 * the fastest idle doctor picks up the next patient. Taking the best
 * available doctor is O(log d) rather than a scan of every doctor.
 *
 * Entries are removed lazily: a doctor who has gone off shift or picked
 * up a patient is skipped when they surface at the top of the heap.
 */
#ifndef DOCTOR_SCHEDULER_H
#define DOCTOR_SCHEDULER_H

#include <queue>
#include <vector>

#include "doctor.h"

class DoctorScheduler {
public:
    /*
     * makeAvailable
     * Puts a doctor into the availability heap. Called when a shift starts
     * and when a doctor finishes treating a patient.
     * Input:  d - the doctor; tick - when they became available.
     * Output: none (void).
     */
    void makeAvailable(Doctor *d, int tick)
    {
        if (!d)
            return;
        d->setBusy(false);
        d->setNextFreeTick(tick);
        heap_.push(Entry{tick, d->skill(), d});
    }

    /*
     * takeNextFree
     * Pops the best doctor who can start a patient right now.
     * Input:  tick - the current tick.
     * Output: that doctor, or nullptr if none is free and on shift.
     *         The returned doctor is left marked busy by the caller.
     */
    Doctor *takeNextFree(int tick)
    {
        while (!heap_.empty()) {
            Entry e = heap_.top();
            Doctor *d = e.doctor;
            // Skip stale entries: already busy, off shift, or superseded.
            if (d->busy() || !d->onShiftAt(tick) || e.freeAt != d->nextFreeTick()) {
                heap_.pop();
                continue;
            }
            if (e.freeAt > tick)
                return nullptr;      // the earliest free doctor is not free yet
            heap_.pop();
            return d;
        }
        return nullptr;
    }

    std::size_t pending() const { return heap_.size(); }

private:
    struct Entry {
        int freeAt;
        int skill;
        Doctor *doctor;
        // Reversed for std::priority_queue: earliest free first, then
        // highest skill first.
        bool operator<(const Entry &o) const
        {
            if (freeAt != o.freeAt)
                return freeAt > o.freeAt;
            return skill < o.skill;
        }
    };

    std::priority_queue<Entry> heap_;
};

#endif
