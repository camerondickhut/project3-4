/*
 * indexed_pq.cpp - Addition 2: indexed priority queue.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * OWNER: Tsion Brook Shamsu
 *
 * ---------------------------------------------------------------------
 * PLACEHOLDER IMPLEMENTATION - TO BE REPLACED BY THE INDEXED HEAP.
 *
 * This file exists so the rest of the simulation compiles and runs while
 * Addition 2 is being written. It is deliberately the naive version: the
 * vector is kept in sorted order, so push, increaseKey and remove are all
 * O(n) instead of O(log n), and the unordered_map index is maintained but
 * not actually relied on.
 *
 * Replacing it means rewriting the bodies below as a real binary heap with
 * siftUp / siftDown, where swapNodes() updates index_ on every swap. The
 * declarations in indexed_pq.h do not need to change, and nothing that
 * calls this class needs to change either.
 * ---------------------------------------------------------------------
 */
#include "indexed_pq.h"

#include <algorithm>

bool IndexedPQ::higherPriority(const Patient *a, const Patient *b)
{
    if (a->condition() != b->condition())
        return a->condition() > b->condition();       // worse condition first
    if (a->arrivalTick() != b->arrivalTick())
        return a->arrivalTick() < b->arrivalTick();   // then who waited longer
    return a->key() < b->key();                       // stable final tie-break
}

// Rebuilds index_ so every patient maps to their slot in heap_.
void IndexedPQ::swapNodes(std::size_t i, std::size_t j)
{
    std::swap(heap_[i], heap_[j]);
    index_[heap_[i]->key()] = i;
    index_[heap_[j]->key()] = j;
}

void IndexedPQ::siftUp(std::size_t) {}     // unused by the placeholder
void IndexedPQ::siftDown(std::size_t) {}   // unused by the placeholder

void IndexedPQ::push(Patient *p)
{
    if (!p || contains(p))
        return;
    // Placeholder: insert in sorted position instead of sifting up.
    auto pos = std::lower_bound(heap_.begin(), heap_.end(), p, higherPriority);
    heap_.insert(pos, p);
    for (std::size_t i = 0; i < heap_.size(); i++)
        index_[heap_[i]->key()] = i;
}

Patient *IndexedPQ::top() const
{
    return heap_.empty() ? nullptr : heap_.front();
}

Patient *IndexedPQ::pop()
{
    if (heap_.empty())
        return nullptr;
    Patient *p = heap_.front();
    heap_.erase(heap_.begin());
    index_.erase(p->key());
    for (std::size_t i = 0; i < heap_.size(); i++)
        index_[heap_[i]->key()] = i;
    return p;
}

void IndexedPQ::increaseKey(Patient *p, int newLevel)
{
    if (!p || !contains(p))
        return;
    remove(p);
    p->setCondition(newLevel);
    push(p);
}

bool IndexedPQ::remove(Patient *p)
{
    if (!p)
        return false;
    auto it = std::find(heap_.begin(), heap_.end(), p);
    if (it == heap_.end())
        return false;
    heap_.erase(it);
    index_.erase(p->key());
    for (std::size_t i = 0; i < heap_.size(); i++)
        index_[heap_[i]->key()] = i;
    return true;
}

bool IndexedPQ::contains(const Patient *p) const
{
    return p && index_.find(p->key()) != index_.end();
}

std::vector<Patient *> IndexedPQ::snapshot() const
{
    std::vector<Patient *> out(heap_.begin(), heap_.end());
    std::sort(out.begin(), out.end(), higherPriority);
    return out;
}
