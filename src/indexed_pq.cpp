/*
 * indexed_pq.cpp - Addition 2: indexed priority queue.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * OWNER: Tsion Brook Shamsu
 */
#include "indexed_pq.h"

#include <algorithm>
#include <utility>

bool IndexedPQ::higherPriority(const Patient *a, const Patient *b)
{
    if (a->condition() != b->condition())
        return a->condition() > b->condition();       // worse condition first
    if (a->arrivalTick() != b->arrivalTick())
        return a->arrivalTick() < b->arrivalTick();   // then who waited longer
    return a->key() < b->key();                       // stable final tie-break
}

// Updates the two index entries affected by a heap swap.
void IndexedPQ::swapNodes(std::size_t i, std::size_t j)
{
    std::swap(heap_[i], heap_[j]);
    index_.at(heap_[i]->key()) = i;
    index_.at(heap_[j]->key()) = j;
}

void IndexedPQ::siftUp(std::size_t i)
{
    while (i > 0) {
        const std::size_t parent = (i - 1) / 2;
        if (!higherPriority(heap_[i], heap_[parent]))
            break;
        swapNodes(i, parent);
        i = parent;
    }
}

void IndexedPQ::siftDown(std::size_t i)
{
    // Only the first half of the vector can contain parents.
    while (i < heap_.size() / 2) {
        const std::size_t left = 2 * i + 1;
        const std::size_t right = left + 1;
        std::size_t bestChild = left;
        if (right < heap_.size() && higherPriority(heap_[right], heap_[left]))
            bestChild = right;
        if (!higherPriority(heap_[bestChild], heap_[i]))
            break;
        swapNodes(i, bestChild);
        i = bestChild;
    }
}

void IndexedPQ::push(Patient *p)
{
    if (!p)
        return;
    const std::size_t i = heap_.size();
    auto [entry, inserted] = index_.emplace(p->key(), i);
    if (!inserted)
        return;
    try {
        heap_.push_back(p);
    } catch (...) {
        index_.erase(entry);
        throw;
    }
    siftUp(i);
}

Patient *IndexedPQ::top() const
{
    return heap_.empty() ? nullptr : heap_.front();
}

Patient *IndexedPQ::pop()
{
    Patient *p = top();
    if (p)
        remove(p);
    return p;
}

void IndexedPQ::increaseKey(Patient *p, int newLevel)
{
    if (!p)
        return;
    const auto entry = index_.find(p->key());
    if (entry == index_.end() || heap_[entry->second] != p ||
        newLevel < p->condition())
        return;
    p->setCondition(newLevel);
    siftUp(entry->second);
}

bool IndexedPQ::remove(Patient *p)
{
    if (!p)
        return false;
    const auto entry = index_.find(p->key());
    if (entry == index_.end() || heap_[entry->second] != p)
        return false;

    const std::size_t i = entry->second;
    const std::size_t last = heap_.size() - 1;
    if (i != last)
        swapNodes(i, last);
    index_.erase(entry);
    heap_.pop_back();

    // The replacement from the end may need to move in either direction.
    if (i != last) {
        if (i > 0 && higherPriority(heap_[i], heap_[(i - 1) / 2]))
            siftUp(i);
        else
            siftDown(i);
    }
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
