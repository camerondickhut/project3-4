package src.hospital.model;

import java.time.LocalDate;
import java.util.Comparator;

/*
 * Class: Patient
 * Description: a patient in the hospital simulation. Tracks condition level
 * (0 healthy, 10 critical), arrival time, and status. A waiting patient's
 * condition worsens by 1 every timeLimit ticks. Ordered by identity for the
 * B-Tree (compareTo) and by condition/arrival for the waiting queue (PRIORITY).
 */
public class Patient extends Person implements Comparable<Patient> {
    private int conditionLevel;
    private final int arrivalTime;
    private int ticksUntilWorse;
    private final int timeLimit;
    private PatientStatus status;
    private Doctor assignedDoctor;

    /*
     * Comparator: PRIORITY
     * Description: orders patients for the waiting queue. Higher conditionLevel
     * is seen first; ties are broken by earlier arrivalTime, then by identity.
     * Used by the PriorityQueue, NOT the B-Tree (the B-Tree uses compareTo).
     */
    public static final Comparator<Patient> PRIORITY = Comparator.comparingInt(Patient::getConditionLevel).reversed()
            .thenComparingInt(Patient::getArrivalTime).thenComparing(Patient::compareIdentity);

    /*
     * Function: constructor for Patient class, patient starts WAITING with no
     * assigned doctor and ticksUntilWorse set to timeLimit
     * Input: String name, int age, LocalDate dateOfBirth - identity of patient
     * int conditionLevel - starting condition (0 healthy, 10 critical)
     * int arrivalTime - tick the patient entered the hospital
     * int timeLimit - ticks waited before condition worsens by 1
     * Output: none
     */
    public Patient(String name, int age, LocalDate dateOfBirth, int conditionLevel, int arrivalTime, int timeLimit) {
        super(name, age, dateOfBirth);
        if (conditionLevel < 0 || conditionLevel > 10) {
            throw new IllegalArgumentException("Condition level must be between 0 and 10.");
        }
        this.conditionLevel = conditionLevel;
        this.arrivalTime = arrivalTime;
        if (timeLimit <= 0) {
            throw new IllegalArgumentException("Time limit must be positive.");
        }
        this.timeLimit = timeLimit;
        this.ticksUntilWorse = timeLimit;
        this.status = PatientStatus.WAITING;
        this.assignedDoctor = null;
    }

    /*
     * Function: compares two Patient objects based on their identity (name, age,
     * date of birth)
     * Input: Patient other - the other patient to compare to
     * Output: int - the result of the comparison
     * < 0 if this patient comes before other
     * = 0 if this patient is same as other
     * > 0 if this patient comes after other
     */
    @Override
    public int compareTo(Patient other) {
        return compareIdentity(other);
    }

    /*
     * Function: returns whether a patients conditionLevel is critical (10)
     * Input: none
     * Output: boolean - true if conditionLevel is at least 10, false otherwise
     */
    public boolean isCritical() {
        return this.conditionLevel >= 10;
    }

    /*
     * Function: moves one tick forward
     * Input: none
     * Output: Patients that have not been seen or discharged will have their
     * ticksUntilWorse decrement and if it reaches
     * 0, their conditionLevel will increase by 1 and their ticksUntilWorse
     * will reset to timeLimit, returns true if patient has worsened, false
     * otherwise
     */
    public boolean advanceTick() {
        // Discharged or being treated patient's condition does not worsen, patients at
        // condition 10 also cannot worsen
        if (status != PatientStatus.WAITING || conditionLevel >= 10) {
            return false;
        }
        // Decrement ticksUntilWorse and check if reached 0
        ticksUntilWorse--;
        // Condition level worsens once ticksUntilWorse reaches 0
        if (ticksUntilWorse <= 0) {
            conditionLevel++;
            ticksUntilWorse = timeLimit;
            return true;
        }
        // Condition level did not worsen
        return false;
    }

    /*
     * Function: starts treatment for a waiting patient, sets status to
     * BEING_SEEN and records the assigned doctor
     * Input: Doctor doctor - the doctor treating this patient
     * Output: none, throws IllegalStateException if patient is not WAITING
     */
    public void beginTreatment(Doctor doctor) {
        if (status != PatientStatus.WAITING) {
            throw new IllegalStateException("Patient is not waiting for treatment.");
        }
        this.status = PatientStatus.BEING_SEEN;
        this.assignedDoctor = doctor;
    }

    /*
     * Function: discharges a patient after treatment, sets status to
     * DISCHARGED and conditionLevel to 0 (healthy), assignedDoctor is kept
     * so lookups can show who treated the patient
     * Input: none
     * Output: none, throws IllegalStateException if patient is not BEING_SEEN
     */
    public void discharge() {
        if (status != PatientStatus.BEING_SEEN) {
            throw new IllegalStateException("Patient is not being treated.");
        }
        this.status = PatientStatus.DISCHARGED;
        this.conditionLevel = 0;
    }

    /*
     * Function: getters for Patient class
     * Input: none
     * Output: attributes of the Patient class
     */
    public int getConditionLevel() {
        return conditionLevel;
    }

    public int getArrivalTime() {
        return arrivalTime;
    }

    public int getTicksUntilWorse() {
        return ticksUntilWorse;
    }

    public int getTimeLimit() {
        return timeLimit;
    }

    public PatientStatus getStatus() {
        return status;
    }

    public Doctor getAssignedDoctor() {
        return assignedDoctor;
    }

    /*
     * Function: returns a string representation of the Patient object
     * Input: none
     * Output: String - Person info followed by condition level and status
     */
    @Override
    public String toString() {
        return super.toString() + ", Condition Level: " + conditionLevel + ", Status: " + status;
    }
}
