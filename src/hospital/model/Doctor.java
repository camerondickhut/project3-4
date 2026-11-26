package src.hospital.model;

import java.time.LocalDate;

/*
 * Class: Doctor
 * Description: a doctor in the hospital simulation. Has a skill level (1-5)
 * and a shift (start/end hour, overnight shifts allowed). Treats one patient
 * at a time; treatment takes longer for sicker patients and less time for
 * more skilled doctors. Ordered by identity for the B-Tree (compareTo).
 */
public class Doctor extends Person implements Comparable<Doctor> {
    private final int skillLevel; // 1-5, higher is faster
    private final int shiftStartHour; // 0-23
    private final int shiftEndHour; // 0-23
    private Patient currentPatient; // Null when free
    private int ticksRemainingWithPatient;
    private int patientsTreated;
    private static final int BASE_TICKS_PER_CONDITION_LEVEL = 2; // ticks per condition level for skill 1 doctor

    /*
     * Function: constructor for Doctor class, doctor starts free with no
     * current patient and 0 patients treated
     * Input: String name, int age, LocalDate dateOfBirth - identity of doctor
     * int skillLevel - 1-5, higher skill treats patients faster
     * int shiftStartHour - hour shift begins (0-23)
     * int shiftEndHour - hour shift ends (0-23), may be less than start for
     * overnight shifts, equal to start means a 24 hour shift
     * Output: none, throws IllegalArgumentException if skill or hours are out of
     * range
     */
    public Doctor(String name, int age, LocalDate dateOfBirth, int skillLevel, int shiftStartHour, int shiftEndHour) {
        super(name, age, dateOfBirth);
        if (skillLevel < 1 || skillLevel > 5) {
            throw new IllegalArgumentException("Skill level must be between 1 and 5.");
        }
        this.skillLevel = skillLevel;
        if (shiftStartHour < 0 || shiftStartHour > 23 || shiftEndHour < 0 || shiftEndHour > 23) {
            throw new IllegalArgumentException("Shift hours must be between 0 and 23.");
        }
        this.shiftStartHour = shiftStartHour;
        this.shiftEndHour = shiftEndHour;
        this.currentPatient = null;
        this.ticksRemainingWithPatient = 0;
        this.patientsTreated = 0;
    }

    /*
     * Function: compares two Doctor objects based on their identity (name, age,
     * date of birth)
     * Input: Doctor other - the other doctor to compare to
     * Output: int - the result of the comparison
     * < 0 if this doctor comes before other
     * = 0 if this doctor is same as other
     * > 0 if this doctor comes after other
     */
    @Override
    public int compareTo(Doctor other) {
        return compareIdentity(other);
    }

    /*
     * Function: checks if the doctor is working at the given hour, handles both
     * day shifts (start < end) and overnight shifts (start > end), end hour is
     * exclusive since doctor should be free the moment they clock out
     * Input: int currentHour - the current hour of the simulation (0-23)
     * Output: boolean - true if the doctor is on shift, false otherwise
     */
    public boolean isOnShift(int currentHour) {
        // Day shift
        if (shiftStartHour < shiftEndHour) {
            return currentHour >= shiftStartHour && currentHour < shiftEndHour;
        }
        // Night shift
        return currentHour >= shiftStartHour || currentHour < shiftEndHour;
    }

    /*
     * Function: checks if the doctor can take a new patient
     * Input: int currentHour - the current hour of the simulation (0-23)
     * Output: boolean - true if the doctor is on shift and not treating a
     * patient, false otherwise
     */
    public boolean isAvailable(int currentHour) {
        return isOnShift(currentHour) && currentPatient == null;
    }

    /*
     * Function: calculates how many ticks the doctor needs to treat a patient,
     * sicker patients take longer and higher skill doctors are faster
     * formula: BASE_TICKS_PER_CONDITION_LEVEL * (conditionLevel + 1) / skillLevel
     * Input: Patient patient - the patient to be treated
     * Output: int - number of ticks to treat the patient, always at least 1
     */
    public int calculateTimeToSee(Patient patient) {
        // Time to see patient is based on condition level and doctor's skill level
        int ticksToTreat = BASE_TICKS_PER_CONDITION_LEVEL * (patient.getConditionLevel() + 1) / skillLevel;
        return Math.max(1, ticksToTreat);
    }

    /*
     * Function: moves one tick forward, if treating a patient the treatment timer
     * decreases and once it reaches 0 the patient is discharged and the doctor
     * becomes free, a doctor finishes their current patient even if their shift
     * has ended
     * Input: none
     * Output: Patient - the patient who was discharged this tick, null if no
     * patient was discharged
     */
    public void startSeeingPatient(Patient patient) {
        if (currentPatient != null) {
            throw new IllegalStateException("Doctor is already seeing a patient.");
        }
        patient.beginTreatment(this);
        this.currentPatient = patient;
        this.ticksRemainingWithPatient = calculateTimeToSee(patient);
    }

    public Patient advanceTick() {
        if (currentPatient == null) {
            return null;
        }
        ticksRemainingWithPatient--;
        if (ticksRemainingWithPatient <= 0) {
            currentPatient.discharge();
            Patient treatedPatient = currentPatient;
            currentPatient = null;
            ticksRemainingWithPatient = 0;
            patientsTreated++;
            return treatedPatient;
        }
        return null;
    }

    /*
     * Function: getters for Doctor class
     * Input: none
     * Output: attributes of the Doctor object
     */
    public int getSkillLevel() {
        return skillLevel;
    }

    public int getShiftStartHour() {
        return shiftStartHour;
    }

    public int getShiftEndHour() {
        return shiftEndHour;
    }

    public Patient getCurrentPatient() {
        return currentPatient;
    }

    public int getTicksRemainingWithPatient() {
        return ticksRemainingWithPatient;
    }

    public int getPatientsTreated() {
        return patientsTreated;
    }

    /*
     * Function: returns a string representation of the Doctor object
     * Input: none
     * Output: String - Person info followed by skill level, shift hours, and
     * whether the doctor is free or who they are treating
     */
    @Override
    public String toString() {
        return super.toString() + ", Skill Level: " + skillLevel + ", Shift Hours: " + shiftStartHour + " - "
                + shiftEndHour + ", " + (currentPatient == null ? "Free" : "Treating " + currentPatient.getName());
    }
}
