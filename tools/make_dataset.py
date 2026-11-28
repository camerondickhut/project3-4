#!/usr/bin/env python3
"""
make_dataset.py - Generates the Nota Hospital dataset.

CS 201 Project #3/#4. The dataset is our own, not taken from the internet.
Written so the simulation exercises every feature:
  - several patients arriving on the same tick
  - overlapping doctor shifts, plus one overnight shift and a thin night
  - a spread of condition levels, including arrivals already near critical

Run from the repo root:  python3 tools/make_dataset.py
"""
import random

random.seed(201)

FIRST = ["Ava", "Noah", "Mia", "Liam", "Zoe", "Ethan", "Luna", "Caleb", "Nora",
         "Owen", "Iris", "Jonah", "Ruby", "Micah", "Elena", "Theo", "Sana",
         "Felix", "Priya", "Omar", "Hana", "Diego", "Leah", "Kofi"]
LAST = ["Rivera", "Chen", "Okafor", "Patel", "Novak", "Haddad", "Brooks",
        "Dawson", "Kim", "Silva", "Moreau", "Ortiz", "Nakamura", "Bauer",
        "Abiodun", "Costa", "Fisher", "Gupta", "Hale", "Ibarra"]

def dob(age):
    return f"{2026 - age:04d}-{random.randint(1, 12):02d}-{random.randint(1, 28):02d}"

# ---- patients -------------------------------------------------------
rows, seen = [], set()
# Clustered arrivals: several patients land on the same tick.
arrival_ticks = []
t = 0
while t < 1380:
    group = random.choice([1, 1, 2, 2, 3])        # same-tick arrivals
    arrival_ticks.extend([t] * group)
    t += random.randint(15, 45)

# Overnight surge: two clusters of badly hurt patients arriving together
# between 01:00 and 03:30, when only the single overnight doctor is on
# shift. One of each cluster is treated immediately and the rest wait,
# which is what drives a patient to a critical level 10.
surge_ticks = []
for start in (random.randint(60, 100), random.randint(170, 210)):
    surge_ticks.extend([start] * 3)
arrival_ticks.extend(surge_ticks)
arrival_ticks.sort()
surge_set = set(surge_ticks)

for tick in arrival_ticks:
    for _ in range(20):                            # retry until key is unique
        name = f"{random.choice(FIRST)} {random.choice(LAST)}"
        age = random.randint(3, 92)
        key = (name, age)
        if key not in seen:
            seen.add(key)
            break
    if tick in surge_set:
        condition = random.choice([7, 8, 8, 9])   # overnight surge: severe
    else:
        # Most arrivals are mild; a few come in already severe.
        condition = random.choices(range(0, 11),
                                   weights=[3, 6, 9, 11, 12, 11, 9, 7, 5, 3, 2])[0]
    # Worse patients deteriorate faster if left waiting.
    worsen = max(25, 85 - 4 * condition + random.randint(-6, 6))
    rows.append((name, age, dob(age), tick, condition, worsen))

with open("data/patients.csv", "w") as f:
    f.write("name,age,dob,arrival_tick,condition,worsen_interval\n")
    for r in rows:
        f.write(",".join(str(x) for x in r) + "\n")

# ---- doctors --------------------------------------------------------
# Overlapping day cover, a thin evening, and one overnight shift, so the
# shift timeline shows a clear coverage gap.
# Names carry no "Dr." prefix; the interface adds the title.
doctors = [
    ("Amara Reed",    44, 5, 6 * 60,  14 * 60),
    ("Victor Hale",   51, 4, 7 * 60,  15 * 60),
    ("Lena Ortiz",    38, 3, 9 * 60,  17 * 60),
    ("Samir Khatri",  33, 4, 11 * 60, 19 * 60),
    ("Imani Walsh",   47, 5, 14 * 60, 22 * 60),
    ("Peter Lund",    61, 2, 17 * 60, 23 * 60),
    ("Nia Fontaine",  29, 3, 22 * 60, 6 * 60),   # overnight, thin cover
]
with open("data/doctors.csv", "w") as f:
    f.write("name,age,dob,skill,shift_start,shift_end\n")
    for name, age, skill, start, end in doctors:
        f.write(f"{name},{age},{dob(age)},{skill},{start},{end}\n")

print(f"wrote data/patients.csv ({len(rows)} patients)")
print(f"wrote data/doctors.csv ({len(doctors)} doctors)")
