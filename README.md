# Nota Hospital Simulation — CS 201 Projects #3 and #4

**Team:** Faizan Khan, Tsion Brook Shamsu, Cameron Dickhut, Joseph McKinstry
**Instructor:** Don Yessick  **TA:** Lucas Hasting
**Language:** C++17 with SFML 3 (as specified in the Project 4 proposal)

---

## Building and running

```
make          # build the simulation  -> ./hospital
make run      # build and run it
make test     # build and run the B-Tree tests
make clean    # remove build products
```

Requires a C++17 compiler and SFML 3. On macOS the Makefile finds a Homebrew
SFML automatically (`brew install sfml`); on Linux it uses the system paths
(`sudo apt install libsfml-dev`).

Extra modes, useful for checking behaviour without clicking through the window:

```
./hospital --headless 1440          # run a full day, print a summary, no window
./hospital --shots docs/screenshots # save one PNG per screen
./hospital --data some/other/dir    # read patients.csv and doctors.csv elsewhere
```

### Controls

| Key | Action |
|---|---|
| `Tab` | next screen (Hospital → Lookup → Timeline → Stats) |
| `Right` | advance one minute |
| `Down` | advance one hour |
| `Up` | skip straight to the next queued event |
| `Esc` | quit |
| letters | type into the search box on the Lookup screen |

Time only moves when a key is pressed, which the assignment allows.

---

## 1. How the simulation works

One tick is one minute of hospital time, and the clock runs over a 24-hour day.
Nothing is polled: every change is an event scheduled for the exact tick it
happens, so a tick with nothing due costs nothing.

**Loading.** `data_loader` reads `data/patients.csv` and `data/doctors.csv`.
Each doctor gets a `ShiftStart` and `ShiftEnd` event; each patient gets an
`Arrival` event for their arrival tick.

**Each tick** (`Hospital::processDue`):

1. The clock moves forward one tick, or jumps to the next event's tick if the
   user pressed `Up`.
2. Every event due at that tick is popped from the event queue and handled, in
   the order it was scheduled.
3. While a doctor is free and a patient is waiting, the best available doctor is
   paired with the highest-priority patient and that visit's `TreatmentDone`
   event is scheduled.
4. The screen is redrawn.

**The five event types:**

| Event | What it does |
|---|---|
| `Arrival` | inserts the patient into the active-record B-Tree and the triage queue, and schedules their first deterioration check |
| `ConditionWorsens` | raises a waiting patient's condition by one level through `IndexedPQ::increaseKey`, then schedules the next check |
| `TreatmentDone` | frees the doctor, marks the patient discharged, and **deletes** them from the B-Tree |
| `ShiftStart` | puts the doctor into the availability heap and re-schedules for the next day |
| `ShiftEnd` | takes the doctor off shift; one already with a patient finishes that visit first |

**Priority.** Patients are ordered by condition level (10 = critical first),
then by who arrived earlier. A patient left waiting deteriorates, and
deterioration accelerates: `Patient::nextWorsenDelay()` shortens the gap as the
condition rises, so an untreated patient climbs toward critical faster the
longer they are left. Reaching level 10 while still waiting is counted on the
dashboard.

**Doctors.** Skill runs 1 to 5. `Doctor::treatmentTicks()` makes worse
conditions take longer and higher skill faster, so treatment runs from 5 to 50
minutes. Shifts may wrap past midnight.

### Worked example

From the run in `docs/screenshots/`, at 11:40 on day 1:

- Caleb Ibarra arrived at 08:35 (tick 515) at condition 4. Every doctor was
  busy, so he waited and began deteriorating.
- At 11:32 one of his `ConditionWorsens` events fired: condition 6 → 7, and
  `increaseKey` moved him from 6th to 4th in line. The event log records
  `11:32 Caleb Ibarra: condition 6 to 7, moved from 6 to 4 in line`.
- Two `TreatmentDone` events fired just after, discharging Jonah Patel at 11:33
  and Priya Ibarra at 11:34. Each discharge deleted that patient from the
  active-record B-Tree and put their doctor back into the availability heap.
- Both freed doctors picked up the top of the triage queue in the same tick they
  became free: Dr. Samir Khatri took Elena Okafor at 11:33, and Dr. Amara Reed
  took Ethan Costa — by then at condition 8 — at 11:34, with a `TreatmentDone`
  event scheduled 30 minutes out.
- Because discharged patients are deleted from the tree, the header shows 13
  active records at this point rather than all 90 patients in the dataset.

### The visual component

Four SFML screens, switched with `Tab`:

| Screen | What it shows |
|---|---|
| **Hospital** | the waiting room in priority order with colour-coded condition chips and waiting times; who is currently being treated and by whom; which doctors are on shift and whether they are free |
| **Lookup** | type a name to search the patient and doctor B-Trees; shows age, date of birth, condition, status, skill and shift |
| **Timeline** | *(Project 4)* one row per doctor, shift bars across a 24-hour day, shaded off shift / free / with a patient, and a line at the current time |
| **Stats** | *(Project 4)* counters, a bar chart of average wait by arrival condition, the number who became critical while waiting, and a scrolling log of the last 20 events |

![Hospital screen](docs/screenshots/hospital.png)
![Lookup screen](docs/screenshots/lookup.png)
![Shift timeline](docs/screenshots/timeline.png)
![Statistics dashboard](docs/screenshots/stats.png)

---

## 2. The B-Tree, and why t = 3

Patients and doctors are both stored in `BTree<T>` (`src/btree.h`), a generic
B-Tree following CLRS Chapter 18 with `insert`, `search` and `remove`. The key
is `(name, age, date of birth)`; the assignment states date of birth is unique
for a given name and age, so the triple is unique.

The trees store small `PatientRef` / `DoctorRef` records (key plus a pointer)
rather than whole patients. The records themselves live in `std::deque`s, whose
elements keep stable addresses, so the triage queue and the scheduler can hold
pointers to them while the tree splits and merges nodes.

**Minimum degree t = 3** was chosen, so every node except the root holds 2 to 5
keys and has up to 6 children:

- It satisfies the B-Tree requirement that non-root nodes stay at least half
  full, and gives a node enough keys that borrowing from a sibling is usually
  possible on delete, instead of forcing a merge.
- With a few hundred patients in memory the tree stays 2–3 levels deep, so a
  lookup touches very few nodes. A larger t would flatten it further but make
  each node a longer linear scan for no real gain at this size; t = 2 (a 2-3-4
  tree) makes nodes underflow far more often during the discharge-heavy
  workload this simulation generates.
- Small nodes are also far easier to check by hand, which made the delete cases
  straightforward to test.

`BTree::validate()` checks all the invariants: key order within nodes, key
counts within `[t-1, 2t-1]`, the right number of children, and every leaf at the
same depth.

---

## 3. Project 4: the new components

### Addition 1 — B-Tree deletion (`src/btree.h`)

`remove(key)` implements the CLRS single-pass delete: on the way down it makes
sure the child it is about to descend into already has at least `t` keys, by
borrowing from a sibling (`borrowFromPrev` / `borrowFromNext`) or merging
(`mergeChildren`), so it never has to back up the tree. Deleting a key in an
internal node replaces it with its predecessor or successor when a child can
spare one, and otherwise merges the two children and continues downward. If the
root ends up empty, its only child becomes the new root and the tree loses a
level.

**Why deletion is needed.** Discharged patients leave the active-record tree, so
lookups only ever see patients currently in the hospital, and the tree does not
grow without bound over a long run. It also lets a discharged patient be
readmitted under the same name, age and date of birth without the tree holding a
duplicate active record — the tree rejects duplicate keys. Totals for discharged
patients are kept separately in `Stats`.

### Addition 2 — Indexed priority queue (`src/indexed_pq.{h,cpp}`)

> **Status note — delete this line once Tsion's implementation is merged.**
> `src/indexed_pq.cpp` currently holds a clearly-marked placeholder (a sorted
> vector, O(n) per operation) so that the rest of the simulation builds and
> runs. The interface in `indexed_pq.h` is final; only the bodies change.

A binary max-heap of waiting patients plus an `unordered_map` from a patient's
key to their slot in the heap, so a specific patient can be found without a
scan. `increaseKey` sifts a deteriorating patient up; `remove` takes an
arbitrary patient out. Both are O(log n), where rebuilding a
`std::priority_queue` after every change would be O(n), and `std::priority_queue`
cannot remove anything but the top element at all.

This matters because the assignment requires patients to worsen while waiting: a
patient going from 6 to 10 has to move to the front immediately, which the
waiting-room list shows live.

### Addition 3 — Event-driven clock and doctor availability heap

`EventQueue` (`src/event_queue.h`) is a min-heap of `SimEvent` ordered by tick,
with a sequence number so events scheduled for the same tick are handled in
order. Each push and pop is O(log e). Because the simulation only touches what
is actually due, a tick with nothing scheduled costs nothing, which is what
makes the `Up` key — skip straight to the next event — possible.

`DoctorScheduler` (`src/doctor_scheduler.h`) keeps on-shift, idle doctors in a
heap ordered by the tick they became free, then by skill highest-first, so the
best available doctor is O(log d) to find instead of a scan of every doctor.
Entries are removed lazily: a doctor who has gone off shift or picked up a
patient is skipped when they reach the top.

### Addition 4 — Shift timeline and statistics dashboard (`src/views.cpp`)

Two read-only SFML screens. The timeline draws one row per doctor with their
shift bars across a 24-hour day, shaded by what they are doing at the current
tick, with the patient's name on the bar and a marker at the current time;
overnight shifts are drawn as two bars. Coverage gaps are visible at a glance —
the dataset deliberately leaves only one low-skill doctor overnight.

The dashboard shows counts of waiting, being seen and discharged, the number who
became critical while waiting, a bar chart of average wait by arrival condition,
a throughput summary, and a scrolling log of the last 20 events kept in a
`std::deque` capped at 20.

The chart makes the effect of triage visible: in a full-day run, patients
arriving at condition 8 or 9 wait minutes, while condition 1–2 patients wait
several hours.

---

## 4. Dataset

Generated by `tools/make_dataset.py` (`python3 tools/make_dataset.py`), not
taken from the internet. One day of traffic: about 90 patients and 7 doctors.
It is built to exercise every feature:

- several patients arriving on the same tick,
- overlapping day shifts, a thinner evening, and one overnight shift,
- two clusters of severe arrivals between 01:00 and 03:30, when only the single
  overnight doctor is on, which is what drives patients to a critical level,
- a spread of arrival conditions from 0 to 10.

A full day (`./hospital --headless 1440`) currently discharges all 90 patients,
with 17 reaching critical while waiting.

---

## 5. Testing

`make test` builds and runs `src/btree_test.cpp`, which covers:

- 1,000 inserts, then `search` for every key, duplicate rejection, and a check
  that `inOrder()` is sorted;
- deleting all 1,000 in random order (fixed seed, so runs are repeatable),
  calling `validate()` and `search()` after **every** delete and checking that
  the surviving keys are all still reachable;
- each delete case individually: from a leaf, from an internal node, deleting an
  absent key, collapsing the root, and reinserting afterwards;
- minimum degrees t = 2, 4 and 8 as well as the t = 3 the simulation uses.

The simulation itself can be checked with `./hospital --headless 1440`.

---

## 6. Team contributions

| Member | Contribution |
|---|---|
| **Faizan Khan** | Wrote the Project 4 proposal. Implemented the C++17/SFML simulation in this repository: the model classes, the B-Tree including Addition 1 (delete, `validate`, `make test`), Addition 3 (event queue, doctor availability heap, main loop), Addition 4 (shift timeline, statistics dashboard), all four screens, the data loader, the dataset generator, the Makefile, the UML diagram and this report. |
| **Tsion Brook Shamsu** | Addition 2: the indexed priority queue (`src/indexed_pq.cpp`) and the deterioration rules it drives. |
| **Cameron Dickhut** | Created the repository and wrote the original Java implementation of the data classes and the B-Tree insert/search, commits `a3ae328`–`6d3057c`, which remain in the history of this repository. That work was in Java; the submitted project is in C++17 with SFML, as the approved proposal specifies, so it is not part of the final build. Addition 3, assigned to him in the proposal, was completed by Faizan Khan. |
| **Joseph McKinstry** | No code was contributed. Addition 4, assigned to him in the proposal, was completed by Faizan Khan. |

A UML class diagram is in [`docs/uml.pdf`](docs/uml.pdf) (source: `docs/uml.tex`,
PNG: `docs/uml.png`). Boxes shaded blue are new in Project 4.

---

## 7. Sources

- T. H. Cormen, C. E. Leiserson, R. L. Rivest and C. Stein, *Introduction to
  Algorithms*, 4th ed., MIT Press, 2022 — B-Tree insert, search and delete
  (Ch. 18); heaps and priority queues (Ch. 6).
- SFML 3.0 documentation — <https://www.sfml-dev.org/documentation/3.0.0/>
- cppreference.com — `std::priority_queue`, `std::unordered_map`, `std::deque`.

All code in this repository was written by the team; no outside source code was
copied.
