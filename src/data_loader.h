/*
 * data_loader.h - Reads the patient and doctor datasets.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 *
 * The dataset is our own, generated for this project (see
 * tools/make_dataset.py). Both files are comma-separated with a header
 * line; times are minutes since midnight.
 *
 *   patients.csv: name,age,dob,arrival_tick,condition,worsen_interval
 *   doctors.csv:  name,age,dob,skill,shift_start,shift_end
 */
#ifndef DATA_LOADER_H
#define DATA_LOADER_H

#include <string>

#include "hospital.h"

/*
 * loadPatients
 * Reads patients from a CSV file into the simulation.
 * Input:  path - file to read; hospital - simulation to add them to.
 * Output: number of patients loaded, or -1 if the file could not be opened.
 */
int loadPatients(const std::string &path, Hospital &hospital);

/*
 * loadDoctors
 * Reads doctors from a CSV file into the simulation.
 * Input:  path - file to read; hospital - simulation to add them to.
 * Output: number of doctors loaded, or -1 if the file could not be opened.
 */
int loadDoctors(const std::string &path, Hospital &hospital);

#endif
