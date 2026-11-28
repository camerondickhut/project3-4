/*
 * person.h - Identity shared by every person in the simulation.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * A person is identified by (name, age, date of birth). The assignment
 * states that date of birth is unique for a given name and age, so the
 * three fields together form the key used to order records in the B-Tree.
 */
#ifndef PERSON_H
#define PERSON_H

#include <string>
#include <tuple>

/*
 * PersonKey
 * The B-Tree key: name, age and date of birth.
 * Ordered by name, then age, then date of birth, so records sort
 * alphabetically and duplicates of a name stay grouped.
 */
struct PersonKey {
    std::string name;
    int age = 0;
    std::string dob;   // ISO date, e.g. "1991-04-02"

    PersonKey() = default;
    PersonKey(std::string n, int a, std::string d)
        : name(std::move(n)), age(a), dob(std::move(d)) {}

    bool operator<(const PersonKey &o) const
    {
        return std::tie(name, age, dob) < std::tie(o.name, o.age, o.dob);
    }
    bool operator==(const PersonKey &o) const
    {
        return std::tie(name, age, dob) == std::tie(o.name, o.age, o.dob);
    }
    bool operator!=(const PersonKey &o) const { return !(*this == o); }

    // Printable form used by the lookup view and the event log.
    std::string label() const { return name + " (" + std::to_string(age) + ")"; }
};

/*
 * PersonKeyHash
 * Hash for PersonKey so it can be a key in std::unordered_map, which the
 * indexed priority queue needs for its key -> heap position index.
 */
struct PersonKeyHash {
    std::size_t operator()(const PersonKey &k) const
    {
        std::size_t h = std::hash<std::string>{}(k.name);
        h ^= std::hash<int>{}(k.age) + 0x9e3779b9 + (h << 6) + (h >> 2);
        h ^= std::hash<std::string>{}(k.dob) + 0x9e3779b9 + (h << 6) + (h >> 2);
        return h;
    }
};

/*
 * Person
 * Base class for Patient and Doctor. Holds only identity.
 */
class Person {
public:
    Person() = default;
    Person(std::string name, int age, std::string dob)
        : key_(std::move(name), age, std::move(dob)) {}
    virtual ~Person() = default;

    const PersonKey &key() const { return key_; }
    const std::string &name() const { return key_.name; }
    int age() const { return key_.age; }
    const std::string &dob() const { return key_.dob; }

protected:
    PersonKey key_;
};

#endif
