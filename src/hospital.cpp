/*
 * hospital.cpp - Implementation of the Nota Hospital simulation.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 */
#include "hospital.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>

/* ------------------------------------------------------------------
 * Setup
 * ------------------------------------------------------------------ */

void Hospital::addPatient(const Patient &p)
{
    patientStore_.push_back(p);                 // deque: addresses stay valid
    Patient *stored = &patientStore_.back();
    events_.schedule(stored->arrivalTick(), EventType::Arrival, stored->key());
}

void Hospital::addDoctor(const Doctor &d)
{
    doctorStore_.push_back(d);
    Doctor *stored = &doctorStore_.back();
    doctorTree_.insert(DoctorRef{stored->key(), stored});
    events_.schedule(stored->shiftStart(), EventType::ShiftStart, stored->key());
    events_.schedule(stored->shiftEnd(), EventType::ShiftEnd, stored->key());
}

void Hospital::start()
{
    tick_ = 0;
    // A doctor whose shift covers midnight is already working at tick 0.
    for (Doctor &d : doctorStore_)
        if (d.onShiftAt(0))
            scheduler_.makeAvailable(&d, 0);
    processDue();
}

/* ------------------------------------------------------------------
 * Clock
 * ------------------------------------------------------------------ */

void Hospital::stepTick()
{
    tick_++;
    processDue();
}

void Hospital::skipToNextEvent()
{
    int next = events_.nextTick();
    if (next < 0)
        return;                       // nothing left to jump to
    if (next > tick_)
        tick_ = next;
    else
        tick_++;                      // already due: behave like one step
    processDue();
}

void Hospital::processDue()
{
    // Handle every event scheduled for this tick or earlier, earliest
    // first, and in scheduling order within a tick.
    while (events_.dueAt(tick_)) {
        SimEvent e = events_.pop();
        switch (e.type) {
            case EventType::Arrival:          handleArrival(e.subject); break;
            case EventType::ConditionWorsens: handleWorsens(e.subject); break;
            case EventType::TreatmentDone:    handleTreatmentDone(e.subject); break;
            case EventType::ShiftStart:       handleShiftStart(e.subject); break;
            case EventType::ShiftEnd:         handleShiftEnd(e.subject); break;
        }
    }
    assignDoctors();
}

/* ------------------------------------------------------------------
 * Event handlers
 * ------------------------------------------------------------------ */

void Hospital::handleArrival(const PersonKey &k)
{
    Patient *p = nullptr;
    for (Patient &cand : patientStore_)        // find the arriving record
        if (cand.key() == k) { p = &cand; break; }
    if (!p)
        return;

    p->setStatus(PatientStatus::Waiting);
    patientTree_.insert(PatientRef{p->key(), p});   // B-Tree insert
    triage_.push(p);                                // Addition 2
    stats_.waiting++;
    // Queue the first deterioration check for this patient.
    events_.schedule(tick_ + p->nextWorsenDelay(), EventType::ConditionWorsens, k);
    note(p->name() + " arrived, condition " + std::to_string(p->condition()));
}

void Hospital::handleWorsens(const PersonKey &k)
{
    Patient *p = findPatient(k);
    // Only patients still waiting can deteriorate in the waiting room.
    if (!p || p->status() != PatientStatus::Waiting || !triage_.contains(p))
        return;
    if (p->condition() >= 10)
        return;

    int before = p->condition();
    std::vector<Patient *> order = triage_.snapshot();
    int oldPos = 1;
    for (size_t i = 0; i < order.size(); i++)
        if (order[i] == p) { oldPos = (int)i + 1; break; }

    triage_.increaseKey(p, before + 1);        // Addition 2: O(log n) move
    if (p->condition() == 10 && p->becameCritical())
        stats_.becameCritical++;

    order = triage_.snapshot();
    int newPos = 1;
    for (size_t i = 0; i < order.size(); i++)
        if (order[i] == p) { newPos = (int)i + 1; break; }

    note(p->name() + ": condition " + std::to_string(before) + " to " +
         std::to_string(p->condition()) + ", moved from " + std::to_string(oldPos) +
         " to " + std::to_string(newPos) + " in line");

    // Schedule the next deterioration; the delay shrinks as they worsen.
    if (p->condition() < 10)
        events_.schedule(tick_ + p->nextWorsenDelay(), EventType::ConditionWorsens, k);
}

void Hospital::handleTreatmentDone(const PersonKey &k)
{
    Patient *p = findPatient(k);
    if (!p || p->status() != PatientStatus::BeingSeen)
        return;

    // Free the doctor who was treating this patient.
    for (Doctor &d : doctorStore_) {
        if (d.busy() && d.currentPatient() == k) {
            d.setBusy(false);
            d.setCurrentPatient(PersonKey());
            if (d.onShiftAt(tick_))
                scheduler_.makeAvailable(&d, tick_);   // back in the heap
            break;
        }
    }

    p->setStatus(PatientStatus::Discharged);
    p->setDischargeTick(tick_);
    p->setDoctorName("");

    // Addition 1: the discharged patient leaves the active-record B-Tree.
    // Their totals stay in Stats, so the tree holds only current patients.
    patientTree_.remove(PatientRef{p->key(), p});

    stats_.beingSeen--;
    stats_.discharged++;
    note(p->name() + " discharged (waited " + std::to_string(p->waitTicks()) + " min)");
}

void Hospital::handleShiftStart(const PersonKey &k)
{
    Doctor *d = findDoctor(k);
    if (!d)
        return;
    if (!d->busy())
        scheduler_.makeAvailable(d, tick_);
    note("Dr. " + d->name() + " started shift");
    events_.schedule(tick_ + 1440, EventType::ShiftStart, k);   // same time tomorrow
}

void Hospital::handleShiftEnd(const PersonKey &k)
{
    Doctor *d = findDoctor(k);
    if (!d)
        return;
    // A doctor already with a patient finishes that visit first; the
    // availability heap simply skips them once they are off shift.
    note("Dr. " + d->name() + " ended shift" +
         (d->busy() ? " (finishing current patient)" : ""));
    events_.schedule(tick_ + 1440, EventType::ShiftEnd, k);
}

/* ------------------------------------------------------------------
 * Pairing doctors with patients
 * ------------------------------------------------------------------ */

void Hospital::assignDoctors()
{
    while (!triage_.empty()) {
        Doctor *d = scheduler_.takeNextFree(tick_);
        if (!d)
            break;                       // nobody free and on shift
        Patient *p = triage_.pop();      // highest condition, then longest wait
        if (!p)
            break;

        int duration = d->treatmentTicks(p->condition());
        d->setBusy(true);
        d->setCurrentPatient(p->key());
        d->setNextFreeTick(tick_ + duration);

        p->setStatus(PatientStatus::BeingSeen);
        p->setSeenTick(tick_);
        p->setDoctorName(d->name());

        stats_.waiting--;
        stats_.beingSeen++;
        int c = p->arrivalCondition();
        stats_.waitSum[c] += p->waitTicks();
        stats_.waitCount[c]++;

        // Addition 3: schedule the exact tick this visit ends instead of
        // decrementing a timer for every doctor on every tick.
        events_.schedule(tick_ + duration, EventType::TreatmentDone, p->key());
        note("Dr. " + d->name() + " seeing " + p->name() + " (" +
             std::to_string(duration) + " min)");
    }
}

/* ------------------------------------------------------------------
 * Lookups and views
 * ------------------------------------------------------------------ */

Patient *Hospital::findPatient(const PersonKey &k)
{
    PatientRef probe{k, nullptr};
    PatientRef *found = patientTree_.search(probe);   // B-Tree search
    return found ? found->ptr : nullptr;
}

Doctor *Hospital::findDoctor(const PersonKey &k)
{
    DoctorRef probe{k, nullptr};
    DoctorRef *found = doctorTree_.search(probe);
    return found ? found->ptr : nullptr;
}

std::vector<const Patient *> Hospital::inTreatment() const
{
    std::vector<const Patient *> out;
    for (const Patient &p : patientStore_)
        if (p.status() == PatientStatus::BeingSeen)
            out.push_back(&p);
    std::sort(out.begin(), out.end(),
              [](const Patient *a, const Patient *b) { return a->name() < b->name(); });
    return out;
}

std::vector<const Doctor *> Hospital::doctors() const
{
    std::vector<const Doctor *> out;
    for (const Doctor &d : doctorStore_)
        out.push_back(&d);
    std::sort(out.begin(), out.end(),
              [](const Doctor *a, const Doctor *b) { return a->name() < b->name(); });
    return out;
}

// Lowercases a string so lookups ignore case.
static std::string lower(const std::string &s)
{
    std::string out = s;
    for (char &c : out)
        c = (char)std::tolower((unsigned char)c);
    return out;
}

std::vector<const Patient *> Hospital::findPatients(const std::string &query) const
{
    std::vector<const Patient *> out;
    if (query.empty())
        return out;
    std::string q = lower(query);
    // Walking the B-Tree in order gives matches already sorted by name.
    for (const PatientRef &r : patientTree_.inOrder()) {
        if (lower(r.key.name).compare(0, q.size(), q) == 0) {
            out.push_back(r.ptr);
            if (out.size() == 12)
                break;
        }
    }
    return out;
}

std::vector<const Doctor *> Hospital::findDoctors(const std::string &query) const
{
    std::vector<const Doctor *> out;
    if (query.empty())
        return out;
    std::string q = lower(query);
    for (const DoctorRef &r : doctorTree_.inOrder()) {
        if (lower(r.key.name).compare(0, q.size(), q) == 0) {
            out.push_back(r.ptr);
            if (out.size() == 12)
                break;
        }
    }
    return out;
}

std::string Hospital::clockString() const
{
    int day = tick_ / 1440 + 1;
    int minuteOfDay = tick_ % 1440;
    std::ostringstream os;
    os << std::setfill('0') << std::setw(2) << minuteOfDay / 60 << ":"
       << std::setw(2) << minuteOfDay % 60 << " (day " << day << ")";
    return os.str();
}

void Hospital::note(const std::string &line)
{
    log_.push_back(clockString().substr(0, 5) + "  " + line);
    if (log_.size() > 20)              // dashboard shows the last 20
        log_.pop_front();
}
