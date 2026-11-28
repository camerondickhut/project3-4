/*
 * data_loader.cpp - CSV loading for the simulation datasets.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 */
#include "data_loader.h"

#include <fstream>
#include <sstream>
#include <vector>

/*
 * splitFields
 * Splits one CSV line on commas.
 * Input:  line - the raw line.
 * Output: the comma-separated fields, with no trimming.
 */
static std::vector<std::string> splitFields(const std::string &line)
{
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ','))
        fields.push_back(field);
    return fields;
}

int loadPatients(const std::string &path, Hospital &hospital)
{
    std::ifstream in(path);
    if (!in)
        return -1;

    std::string line;
    std::getline(in, line);           // skip the header line
    int loaded = 0;
    while (std::getline(in, line)) {
        if (line.empty())
            continue;
        std::vector<std::string> f = splitFields(line);
        if (f.size() < 6)
            continue;                 // malformed row: skip it
        hospital.addPatient(Patient(f[0], std::stoi(f[1]), f[2], std::stoi(f[3]),
                                    std::stoi(f[4]), std::stoi(f[5])));
        loaded++;
    }
    return loaded;
}

int loadDoctors(const std::string &path, Hospital &hospital)
{
    std::ifstream in(path);
    if (!in)
        return -1;

    std::string line;
    std::getline(in, line);           // skip the header line
    int loaded = 0;
    while (std::getline(in, line)) {
        if (line.empty())
            continue;
        std::vector<std::string> f = splitFields(line);
        if (f.size() < 6)
            continue;
        hospital.addDoctor(Doctor(f[0], std::stoi(f[1]), f[2], std::stoi(f[3]),
                                  std::stoi(f[4]), std::stoi(f[5])));
        loaded++;
    }
    return loaded;
}
