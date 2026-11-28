/*
 * indexed_pq.h - Indexed priority queue for live re-triage.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * Project #4, Addition 2 - OWNER: Tsion Brook Shamsu
 *
 * This header is the interface the rest of the simulation calls. The
 * implementation belongs in indexed_pq.cpp.
 *
 * What it is: a binary max-heap of waiting patients kept in a vector,
 * plus an std::unordered_map from a patient's key to that patient's
 * position in the heap. Every swap inside the heap must also update the
 * map, which is what makes increaseKey() and remove() O(log n) instead of
 * the O(n) rebuild a plain std::priority_queue would need.
 *
 * Ordering: highest condition level first; if two patients are at the same
 * level, the one who arrived earlier comes first.
 *
 * Where each operation is called from:
 *   push        - an Arrival event (Hospital::handleArrival)
 *   pop         - when a free doctor takes the next patient
 *   increaseKey - a ConditionWorsens event, after the level goes up
 *   remove      - a patient who leaves or is transferred before being seen
 *   snapshot    - the waiting-room view, once per redraw
 */
#ifndef INDEXED_PQ_H
#define INDEXED_PQ_H

#include <cstddef>
#include <unordered_map>
#include <vector>

#include "patient.h"
#include "person.h"

class IndexedPQ {
public:
    /*
     * push
     * Adds a waiting patient to the queue.
     * Input:  p - the patient (the queue does not take ownership).
     * Output: none (void).
     */
    void push(Patient *p);

    /*
     * top
     * Output: the highest-priority waiting patient, or nullptr if empty.
     *         Does not remove them.
     */
    Patient *top() const;

    /*
     * pop
     * Removes and returns the highest-priority waiting patient.
     * Output: that patient, or nullptr if the queue is empty.
     */
    Patient *pop();

    /*
     * increaseKey
     * Raises a waiting patient's condition level and moves them up the
     * queue to match. Called when a patient deteriorates while waiting.
     * Input:  p - a patient already in the queue;
     *         newLevel - the new condition level, must be >= the current one.
     * Output: none (void). Does nothing if p is not in the queue.
     */
    void increaseKey(Patient *p, int newLevel);

    /*
     * remove
     * Takes one specific patient out of the queue, wherever they are in it.
     * Input:  p - the patient to remove.
     * Output: true if the patient was in the queue and was removed.
     */
    bool remove(Patient *p);

    /*
     * contains
     * Input:  p - the patient to look for.
     * Output: true if that patient is currently in the queue.
     */
    bool contains(const Patient *p) const;

    bool empty() const { return heap_.empty(); }
    std::size_t size() const { return heap_.size(); }

    /*
     * snapshot
     * Output: every waiting patient in priority order, for display. This
     *         is a sorted copy; it does not change the queue.
     */
    std::vector<Patient *> snapshot() const;

    /*
     * higherPriority
     * The ordering rule, shared by the heap and by snapshot().
     * Input:  a, b - two patients.
     * Output: true if a should be seen before b (higher condition first,
     *         then earlier arrival, then name as a final tie-break).
     */
    static bool higherPriority(const Patient *a, const Patient *b);

private:
    std::vector<Patient *> heap_;                              // binary max-heap
    std::unordered_map<PersonKey, std::size_t, PersonKeyHash> index_;  // key -> heap slot

    void siftUp(std::size_t i);
    void siftDown(std::size_t i);
    void swapNodes(std::size_t i, std::size_t j);   // must update index_
};

#endif
