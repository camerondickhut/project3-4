/*
 * event_queue.h - Timed simulation events in a min-heap.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * Project #4, Addition 3 (event-driven clock).
 *
 * Instead of scanning every patient and doctor on every tick, the
 * simulation queues an event for the exact tick something happens and
 * only processes events that are due. Each push or pop is O(log e) for e
 * queued events.
 *
 * Events at the same tick are handled in the order they were scheduled,
 * which a sequence number guarantees.
 */
#ifndef EVENT_QUEUE_H
#define EVENT_QUEUE_H

#include <queue>
#include <vector>

#include "person.h"

// What kind of change an event represents.
enum class EventType {
    Arrival,           // a patient reaches the hospital
    ConditionWorsens,  // a waiting patient's condition goes up one level
    TreatmentDone,     // a doctor finishes with a patient
    ShiftStart,        // a doctor comes on shift
    ShiftEnd           // a doctor goes off shift
};

/*
 * SimEvent
 * One scheduled change. subject is the patient or doctor it applies to.
 */
struct SimEvent {
    int tick = 0;
    long seq = 0;              // tie-break: scheduling order within a tick
    EventType type = EventType::Arrival;
    PersonKey subject;

    // Earlier ticks come first; within a tick, lower seq comes first.
    // Reversed because std::priority_queue is a max-heap.
    bool operator<(const SimEvent &o) const
    {
        if (tick != o.tick)
            return tick > o.tick;
        return seq > o.seq;
    }
};

/*
 * EventQueue
 * Min-heap of SimEvent ordered by tick.
 */
class EventQueue {
public:
    /*
     * schedule
     * Queues an event.
     * Input:  tick - when it happens; type - what kind; subject - who.
     * Output: none (void).
     */
    void schedule(int tick, EventType type, const PersonKey &subject)
    {
        SimEvent e;
        e.tick = tick;
        e.seq = nextSeq_++;
        e.type = type;
        e.subject = subject;
        heap_.push(e);
    }

    bool empty() const { return heap_.empty(); }
    std::size_t size() const { return heap_.size(); }

    /*
     * nextTick
     * Output: the tick of the earliest queued event, or -1 if none. The
     *         "skip to next event" control jumps the clock to this tick.
     */
    int nextTick() const { return heap_.empty() ? -1 : heap_.top().tick; }

    /*
     * dueAt
     * Input:  tick - the current tick.
     * Output: true if the earliest queued event is due now or overdue.
     */
    bool dueAt(int tick) const { return !heap_.empty() && heap_.top().tick <= tick; }

    /*
     * pop
     * Removes and returns the earliest queued event. Only call when the
     * queue is not empty.
     */
    SimEvent pop()
    {
        SimEvent e = heap_.top();
        heap_.pop();
        return e;
    }

private:
    std::priority_queue<SimEvent> heap_;
    long nextSeq_ = 0;
};

#endif
