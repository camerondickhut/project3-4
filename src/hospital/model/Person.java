package src.hospital.model;

import java.time.LocalDate;
import java.util.Objects;

/*
 * Class: Person
 * Description: abstract base class for anyone in the hospital (patients and
 * doctors). Stores identity (name, age, date of birth), which together are
 * unique, and provides compareIdentity so subclasses can be ordered in a B-Tree.
 */
public abstract class Person {
    private final String name;
    private final int age;
    private final LocalDate dateOfBirth;

    // Constructor for Person Class
    public Person(String name, int age, LocalDate dateOfBirth) {
        this.name = name;
        this.age = age;
        this.dateOfBirth = dateOfBirth;
    }

    /*
     * Function: compares the identity of two Person objects
     * Input: Person other - the other person to compare to
     * Output: int - the result of the comparison
     * < 0 if person comes before other
     * = 0 if person is same as other
     * > 0 if person comes after other
     */
    protected int compareIdentity(Person other) {
        // Compare names first
        int nameComparison = this.name.compareTo(other.name);
        if (nameComparison != 0) {
            return nameComparison;
        }

        // Names are equal, compare ages
        int ageComparison = Integer.compare(this.age, other.age);
        if (ageComparison != 0) {
            return ageComparison;
        }

        // Ages are equal, compare dates of birth
        return this.dateOfBirth.compareTo(other.dateOfBirth);
    }

    /*
     * Function: checks if two Person objects are equal
     * Input: Object obj - the other object to compare to
     * Output: boolean - true if the two objects are equal, false otherwise
     */
    @Override
    public boolean equals(Object obj) {
        if (this == obj) {
            return true;
        }
        if (obj == null || getClass() != obj.getClass()) {
            return false;
        }
        Person other = (Person) obj;
        return Objects.equals(name, other.name) && age == other.age && Objects.equals(dateOfBirth, other.dateOfBirth);
    }

    /*
     * Function: generates a hash code for the Person object
     * Input: none
     * Output: int - the hash code for the Person object
     */
    @Override
    public int hashCode() {
        return Objects.hash(name, age, dateOfBirth);
    }

    /*
     * Function: returns a string representation of the Person object
     * Input: none
     * Output: String - the string representation of the Person object
     */
    @Override
    public String toString() {
        return name + " (" + age + "), DOB " + dateOfBirth;
    }

    /*
     * Function: getters for Person class
     * Input: none
     * Output: returns respective attributes of Person object
     */
    public String getName() {
        return name;
    }

    public int getAge() {
        return age;
    }

    public LocalDate getDateOfBirth() {
        return dateOfBirth;
    }
}
