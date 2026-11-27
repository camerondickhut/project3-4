## Simulation Overview

## B-Tree Discussion

## Team Member Contributions

### Cameron Dickhut
- Set up the repository structure (packages for model, datastructures,
  simulation, and ui) and the initial project skeleton.
- Designed and implemented the data classes in `src/hospital/model`:
  - `Person` — abstract base class with identity (name, age, date of birth)
    and `compareIdentity`, so patients and doctors can be ordered in a B-Tree.
  - `Patient` — condition level (0–10), arrival time, and a worsening timer;
    status lifecycle (WAITING → BEING_SEEN → DISCHARGED); a `PRIORITY`
    comparator for the waiting queue (highest condition first, then earliest
    arrival).
  - `Doctor` — skill level, shift hours (including overnight shifts),
    treatment time based on patient condition and doctor skill, and
    per-tick treatment progress.
  - `PatientStatus` enum.
- Implemented the generic B-Tree in `src/hospital/datastructures`
  (`BTree`, `BTreeNode`) following CLRS: `search`, `splitChild`,
  `insertNonFull`, and `insert`, with duplicate rejection, plus `inOrder`
  (sorted traversal) and `getRoot` for displaying the tree. The tree works
  for any minimum degree t ≥ 2.