/*
 * ============================================================
 *  STUDENT MANAGEMENT SYSTEM
 *  Advanced C++ OOP — Hackathon-Level Project
 *  Demonstrates: Abstract Classes, Inheritance, Polymorphism,
 *  Operator Overloading, Exception Handling, File I/O, STL
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <stdexcept>
#include <memory>
#include <map>
#include <limits>

using namespace std;

// ============================================================
//  FORWARD DECLARATIONS
// ============================================================
class Course;
class Student;

// ============================================================
//  CUSTOM EXCEPTION CLASSES
// ============================================================

class SMSException : public runtime_error {
public:
    explicit SMSException(const string& msg) : runtime_error(msg) {}
};

class DuplicateStudentException : public SMSException {
public:
    explicit DuplicateStudentException(int id)
        : SMSException("Duplicate student record: ID " + to_string(id) + " already exists.") {}
};

class StudentNotFoundException : public SMSException {
public:
    explicit StudentNotFoundException(const string& identifier)
        : SMSException("Student not found: " + identifier) {}
};

class InvalidGPAException : public SMSException {
public:
    explicit InvalidGPAException(double gpa)
        : SMSException("Invalid GPA value: " + to_string(gpa) + ". Must be between 0.0 and 4.0.") {}
};

class InvalidIDException : public SMSException {
public:
    explicit InvalidIDException(int id)
        : SMSException("Invalid student ID: " + to_string(id) + ". ID must be positive.") {}
};

class FileException : public SMSException {
public:
    explicit FileException(const string& filename)
        : SMSException("File error: Unable to open '" + filename + "'.") {}
};

class CourseNotFoundException : public SMSException {
public:
    explicit CourseNotFoundException(const string& code)
        : SMSException("Course not found: " + code) {}
};

// ============================================================
//  COURSE CLASS
// ============================================================

class Course {
private:
    string  courseCode;    // Unique course identifier (e.g., "CS101")
    string  courseName;    // Descriptive name
    int     credits;       // Credit hours
    double  gradePoints;   // Grade points earned (0.0 – 4.0)
    string  letterGrade;   // A, B, C, D, F

public:
    // ── Constructors ──────────────────────────────────────────
    Course()
        : courseCode(""), courseName(""), credits(0), gradePoints(0.0), letterGrade("F") {}

    Course(const string& code, const string& name, int credits,
           double gp = 0.0, const string& grade = "N/A")
        : courseCode(code), courseName(name), credits(credits),
          gradePoints(gp), letterGrade(grade) {
        if (credits <= 0)
            throw SMSException("Course credits must be positive.");
        if (gp < 0.0 || gp > 4.0)
            throw InvalidGPAException(gp);
    }

    // Copy constructor
    Course(const Course& other)
        : courseCode(other.courseCode), courseName(other.courseName),
          credits(other.credits), gradePoints(other.gradePoints),
          letterGrade(other.letterGrade) {}

    // Destructor
    ~Course() {}

    // ── Getters ───────────────────────────────────────────────
    string getCourseCode()  const { return courseCode;  }
    string getCourseName()  const { return courseName;  }
    int    getCredits()     const { return credits;     }
    double getGradePoints() const { return gradePoints; }
    string getLetterGrade() const { return letterGrade; }

    // ── Setters ───────────────────────────────────────────────
    void setGradePoints(double gp) {
        if (gp < 0.0 || gp > 4.0)
            throw InvalidGPAException(gp);
        gradePoints = gp;
        // Automatically derive letter grade
        if      (gp >= 3.7) letterGrade = "A";
        else if (gp >= 3.3) letterGrade = "A-";
        else if (gp >= 3.0) letterGrade = "B+";
        else if (gp >= 2.7) letterGrade = "B";
        else if (gp >= 2.3) letterGrade = "B-";
        else if (gp >= 2.0) letterGrade = "C+";
        else if (gp >= 1.7) letterGrade = "C";
        else if (gp >= 1.3) letterGrade = "C-";
        else if (gp >= 1.0) letterGrade = "D";
        else                letterGrade = "F";
    }

    // ── Operator Overloading ──────────────────────────────────
    bool operator==(const Course& other) const {
        return courseCode == other.courseCode;
    }

    // ── Stream Output ─────────────────────────────────────────
    friend ostream& operator<<(ostream& os, const Course& c) {
        os << left
           << setw(10) << c.courseCode
           << setw(30) << c.courseName
           << setw(10) << c.credits
           << setw(10) << fixed << setprecision(2) << c.gradePoints
           << setw(5)  << c.letterGrade;
        return os;
    }

    // ── Serialization helpers ─────────────────────────────────
    string serialize() const {
        return courseCode + "|" + courseName + "|" +
               to_string(credits) + "|" +
               to_string(gradePoints) + "|" + letterGrade;
    }

    static Course deserialize(const string& line) {
        istringstream ss(line);
        string code, name, cred, gp, grade;
        getline(ss, code,  '|');
        getline(ss, name,  '|');
        getline(ss, cred,  '|');
        getline(ss, gp,    '|');
        getline(ss, grade, '|');
        Course c(code, name, stoi(cred), stod(gp), grade);
        return c;
    }
};

// ============================================================
//  ABSTRACT BASE CLASS — Person
//  Contains pure virtual functions; cannot be instantiated.
// ============================================================

class Person {
protected:
    string name;   // Full name
    int    age;    // Age in years
    string email;  // Contact email

public:
    // ── Constructors ──────────────────────────────────────────
    Person() : name(""), age(0), email("") {}

    Person(const string& n, int a, const string& e)
        : name(n), age(a), email(e) {}

    // Copy constructor
    Person(const Person& other)
        : name(other.name), age(other.age), email(other.email) {}

    // Virtual destructor — essential for polymorphic base classes
    virtual ~Person() {}

    // ── Pure Virtual Functions (Abstract Interface) ────────────
    virtual void   display()      const = 0;  // Must be overridden
    virtual double calculateGPA() const = 0;  // Must be overridden
    virtual string getType()      const = 0;  // "Undergraduate" / "Postgraduate"

    // ── Getters ───────────────────────────────────────────────
    string getName()  const { return name;  }
    int    getAge()   const { return age;   }
    string getEmail() const { return email; }

    // ── Setters ───────────────────────────────────────────────
    void setName (const string& n) { name  = n; }
    void setAge  (int a)           { age   = a; }
    void setEmail(const string& e) { email = e; }
};

// ============================================================
//  STUDENT CLASS  (inherits Person — Single Inheritance)
// ============================================================

class Student : public Person {
protected:
    int              studentID;      // Unique identifier
    string           department;     // Department name
    double           cgpa;           // Cumulative GPA
    int              yearOfStudy;    // Current academic year
    vector<Course>   enrolledCourses;// List of enrolled courses

public:
    // ── Constructors ──────────────────────────────────────────
    Student()
        : Person(), studentID(0), department(""), cgpa(0.0), yearOfStudy(1) {}

    Student(int id, const string& n, int age, const string& email,
            const string& dept, int year)
        : Person(n, age, email), studentID(id), department(dept),
          cgpa(0.0), yearOfStudy(year) {
        if (id <= 0)
            throw InvalidIDException(id);
    }

    // Copy constructor
    Student(const Student& other)
        : Person(other), studentID(other.studentID),
          department(other.department), cgpa(other.cgpa),
          yearOfStudy(other.yearOfStudy),
          enrolledCourses(other.enrolledCourses) {}

    // Destructor
    virtual ~Student() {}

    // ── Pure Virtual Overrides ────────────────────────────────
    virtual void   display()      const override;
    virtual double calculateGPA() const override;
    virtual string getType()      const override { return "Student"; }

    // ── Getters ───────────────────────────────────────────────
    int    getStudentID()   const { return studentID;   }
    string getDepartment()  const { return department;  }
    double getCGPA()        const { return cgpa;        }
    int    getYearOfStudy() const { return yearOfStudy; }
    const  vector<Course>& getCourses() const { return enrolledCourses; }

    // ── Setters ───────────────────────────────────────────────
    void setDepartment (const string& d) { department  = d; }
    void setYearOfStudy(int y)           { yearOfStudy = y; }

    // ── Course Management ─────────────────────────────────────
    void enrollCourse(const Course& course) {
        // Prevent duplicate enrollment
        for (const auto& c : enrolledCourses) {
            if (c == course)
                throw SMSException("Already enrolled in course: " + course.getCourseCode());
        }
        enrolledCourses.push_back(course);
        calculateGPA(); // Recalculate after enrollment
    }

    void updateCourseGrade(const string& code, double gradePoints) {
        for (auto& c : enrolledCourses) {
            if (c.getCourseCode() == code) {
                c.setGradePoints(gradePoints);
                cgpa = calculateGPA();
                return;
            }
        }
        throw CourseNotFoundException(code);
    }

    // ── Operator Overloading ──────────────────────────────────
    // == compares by student ID
    bool operator==(const Student& other) const {
        return studentID == other.studentID;
    }

    // < for ranking by CGPA (descending)
    bool operator<(const Student& other) const {
        return cgpa > other.cgpa; // reversed for descending sort
    }

    // << stream insertion
    friend ostream& operator<<(ostream& os, const Student& s) {
        os << left
           << setw(8)  << s.studentID
           << setw(25) << s.name
           << setw(5)  << s.age
           << setw(20) << s.department
           << setw(6)  << s.yearOfStudy
           << setw(8)  << fixed << setprecision(2) << s.cgpa
           << setw(12) << s.getType();
        return os;
    }

    // ── Serialization ─────────────────────────────────────────
    virtual string serialize() const {
        ostringstream oss;
        oss << getType()     << "~"
            << studentID     << "~"
            << name          << "~"
            << age           << "~"
            << email         << "~"
            << department    << "~"
            << yearOfStudy   << "~"
            << fixed << setprecision(4) << cgpa << "~"
            << enrolledCourses.size();
        for (const auto& c : enrolledCourses)
            oss << "~" << c.serialize();
        return oss.str();
    }
};

// Student::display implementation
void Student::display() const {
    cout << "\n  ┌─────────────────────────────────────────┐\n";
    cout << "  │          STUDENT RECORD                 │\n";
    cout << "  ├─────────────────────────────────────────┤\n";
    cout << "  │ ID         : " << left << setw(27) << studentID    << "│\n";
    cout << "  │ Name       : " << left << setw(27) << name         << "│\n";
    cout << "  │ Age        : " << left << setw(27) << age          << "│\n";
    cout << "  │ Email      : " << left << setw(27) << email        << "│\n";
    cout << "  │ Department : " << left << setw(27) << department   << "│\n";
    cout << "  │ Year       : " << left << setw(27) << yearOfStudy  << "│\n";
    cout << "  │ Type       : " << left << setw(27) << getType()    << "│\n";
    cout << "  │ CGPA       : " << left << setw(27)
         << fixed << setprecision(2) << cgpa                        << "│\n";
    cout << "  ├─────────────────────────────────────────┤\n";
    cout << "  │ Enrolled Courses (" << enrolledCourses.size() << ")              │\n";
    if (enrolledCourses.empty()) {
        cout << "  │  None                                   │\n";
    } else {
        cout << "  │  " << left << setw(8)  << "Code"
                              << setw(22) << "Name"
                              << setw(4)  << "Cr"
                              << setw(5)  << "GP"
                              << "  │\n";
        for (const auto& c : enrolledCourses) {
            cout << "  │  " << left
                 << setw(8)  << c.getCourseCode()
                 << setw(22) << c.getCourseName().substr(0, 21)
                 << setw(4)  << c.getCredits()
                 << setw(5)  << fixed << setprecision(1) << c.getGradePoints()
                 << "  │\n";
        }
    }
    cout << "  └─────────────────────────────────────────┘\n";
}

// Student::calculateGPA — weighted GPA across all enrolled courses
double Student::calculateGPA() const {
    if (enrolledCourses.empty()) return 0.0;
    double totalPoints = 0.0;
    int    totalCredits = 0;
    for (const auto& c : enrolledCourses) {
        totalPoints  += c.getGradePoints() * c.getCredits();
        totalCredits += c.getCredits();
    }
    if (totalCredits == 0) return 0.0;
    const_cast<Student*>(this)->cgpa = totalPoints / totalCredits;
    return cgpa;
}

// ============================================================
//  UNDERGRADUATE STUDENT  (inherits Student — Multilevel)
// ============================================================

class UndergraduateStudent : public Student {
private:
    string major;          // Primary major
    bool   hasScholarship; // Scholarship flag

public:
    // ── Constructors ──────────────────────────────────────────
    UndergraduateStudent()
        : Student(), major("Undeclared"), hasScholarship(false) {}

    UndergraduateStudent(int id, const string& n, int age,
                         const string& email, const string& dept,
                         int year, const string& maj, bool scholarship = false)
        : Student(id, n, age, email, dept, year),
          major(maj), hasScholarship(scholarship) {}

    // Copy constructor
    UndergraduateStudent(const UndergraduateStudent& other)
        : Student(other), major(other.major),
          hasScholarship(other.hasScholarship) {}

    ~UndergraduateStudent() override {}

    // ── Overrides ─────────────────────────────────────────────
    void display() const override {
        Student::display(); // Call parent display
        cout << "  ┌─────────────────────────────────────────┐\n";
        cout << "  │       UNDERGRADUATE DETAILS             │\n";
        cout << "  ├─────────────────────────────────────────┤\n";
        cout << "  │ Major      : " << left << setw(27) << major         << "│\n";
        cout << "  │ Scholarship: " << left << setw(27)
             << (hasScholarship ? "Yes" : "No")                          << "│\n";
        cout << "  └─────────────────────────────────────────┘\n";
    }

    double calculateGPA() const override {
        return Student::calculateGPA();
    }

    string getType() const override { return "Undergraduate"; }

    // ── Getters / Setters ─────────────────────────────────────
    string getMajor()          const { return major;          }
    bool   getHasScholarship() const { return hasScholarship; }
    void   setMajor(const string& m) { major = m; }
    void   setScholarship(bool s)    { hasScholarship = s; }

    // ── Serialization ─────────────────────────────────────────
    string serialize() const override {
        return Student::serialize() + "~" + major + "~" +
               (hasScholarship ? "1" : "0");
    }
};

// ============================================================
//  POSTGRADUATE STUDENT  (inherits Student — Multilevel)
// ============================================================

class PostgraduateStudent : public Student {
private:
    string researchTopic;  // Thesis / research area
    string supervisor;     // Advisor name
    bool   isFunded;       // Research funding flag

public:
    // ── Constructors ──────────────────────────────────────────
    PostgraduateStudent()
        : Student(), researchTopic("TBD"), supervisor("TBD"), isFunded(false) {}

    PostgraduateStudent(int id, const string& n, int age,
                        const string& email, const string& dept,
                        int year, const string& topic,
                        const string& sup, bool funded = false)
        : Student(id, n, age, email, dept, year),
          researchTopic(topic), supervisor(sup), isFunded(funded) {}

    // Copy constructor
    PostgraduateStudent(const PostgraduateStudent& other)
        : Student(other), researchTopic(other.researchTopic),
          supervisor(other.supervisor), isFunded(other.isFunded) {}

    ~PostgraduateStudent() override {}

    // ── Overrides ─────────────────────────────────────────────
    void display() const override {
        Student::display();
        cout << "  ┌─────────────────────────────────────────┐\n";
        cout << "  │        POSTGRADUATE DETAILS             │\n";
        cout << "  ├─────────────────────────────────────────┤\n";
        cout << "  │ Research   : " << left << setw(27) << researchTopic << "│\n";
        cout << "  │ Supervisor : " << left << setw(27) << supervisor    << "│\n";
        cout << "  │ Funded     : " << left << setw(27)
             << (isFunded ? "Yes" : "No")                                << "│\n";
        cout << "  └─────────────────────────────────────────┘\n";
    }

    double calculateGPA() const override {
        return Student::calculateGPA();
    }

    string getType() const override { return "Postgraduate"; }

    // ── Getters / Setters ─────────────────────────────────────
    string getResearchTopic() const { return researchTopic; }
    string getSupervisor()    const { return supervisor;    }
    bool   getIsFunded()      const { return isFunded;      }
    void   setResearchTopic(const string& t) { researchTopic = t; }
    void   setSupervisor   (const string& s) { supervisor    = s; }
    void   setFunded       (bool f)          { isFunded      = f; }

    // ── Serialization ─────────────────────────────────────────
    string serialize() const override {
        return Student::serialize() + "~" + researchTopic +
               "~" + supervisor + "~" + (isFunded ? "1" : "0");
    }
};

// ============================================================
//  STUDENT MANAGEMENT SYSTEM
// ============================================================

class StudentManagementSystem {
private:
    // Dynamic allocation: base-class pointers for polymorphism
    vector<Student*> students;
    vector<Course>   courseLibrary; // All available courses

    // ── Internal helpers ──────────────────────────────────────
    Student* findByID(int id) const {
        for (auto s : students)
            if (s->getStudentID() == id) return s;
        return nullptr;
    }

    void printDivider(char c = '=', int w = 52) const {
        cout << string(w, c) << "\n";
    }

    void printHeader() const {
        printDivider();
        cout << "       STUDENT MANAGEMENT SYSTEM\n";
        cout << "         Advanced C++ OOP Project\n";
        printDivider();
    }

public:
    // ── Constructor / Destructor ──────────────────────────────
    StudentManagementSystem() {}

    ~StudentManagementSystem() {
        // Free all dynamically allocated student objects
        for (auto s : students)
            delete s;
        students.clear();
    }

    // ============================================================
    //  1. ADD STUDENT
    // ============================================================
    void addStudent(Student* s) {
        if (!s) throw SMSException("Null student pointer.");
        if (findByID(s->getStudentID()))
            throw DuplicateStudentException(s->getStudentID());
        students.push_back(s); // Store polymorphically
        cout << "  ✔  Student [" << s->getStudentID()
             << "] " << s->getName() << " added successfully.\n";
    }

    // ============================================================
    //  2. DELETE STUDENT
    // ============================================================
    void deleteStudent(int id) {
        for (auto it = students.begin(); it != students.end(); ++it) {
            if ((*it)->getStudentID() == id) {
                cout << "  ✔  Deleted: " << (*it)->getName() << " (ID " << id << ")\n";
                delete *it;
                students.erase(it);
                return;
            }
        }
        throw StudentNotFoundException(to_string(id));
    }

    // ============================================================
    //  3A. SEARCH STUDENT by ID  (Function Overloading)
    // ============================================================
    Student* searchStudent(int id) const {
        Student* s = findByID(id);
        if (!s) throw StudentNotFoundException(to_string(id));
        return s;
    }

    // ============================================================
    //  3B. SEARCH STUDENT by Name (Function Overloading)
    // ============================================================
    vector<Student*> searchStudent(const string& name) const {
        vector<Student*> results;
        string lower_name = name;
        transform(lower_name.begin(), lower_name.end(),
                  lower_name.begin(), ::tolower);
        for (auto s : students) {
            string sname = s->getName();
            transform(sname.begin(), sname.end(), sname.begin(), ::tolower);
            if (sname.find(lower_name) != string::npos)
                results.push_back(s);
        }
        if (results.empty())
            throw StudentNotFoundException(name);
        return results;
    }

    // ============================================================
    //  4. UPDATE STUDENT
    // ============================================================
    void updateStudent(int id, const string& field, const string& value) {
        Student* s = searchStudent(id);
        if      (field == "name")       s->setName(value);
        else if (field == "email")      s->setEmail(value);
        else if (field == "department") s->setDepartment(value);
        else if (field == "year")       s->setYearOfStudy(stoi(value));
        else throw SMSException("Unknown field: " + field);
        cout << "  ✔  Student " << id << " updated: " << field
             << " = " << value << "\n";
    }

    // ============================================================
    //  5. DISPLAY ALL STUDENTS
    // ============================================================
    void displayAllStudents() const {
        if (students.empty()) {
            cout << "  No students in the system.\n";
            return;
        }
        printDivider('-');
        cout << left
             << setw(8)  << "ID"
             << setw(25) << "Name"
             << setw(5)  << "Age"
             << setw(20) << "Department"
             << setw(6)  << "Year"
             << setw(8)  << "CGPA"
             << setw(14) << "Type" << "\n";
        printDivider('-');
        for (auto s : students)
            cout << *s << "\n"; // Uses overloaded <<
        printDivider('-');
        cout << "  Total students: " << students.size() << "\n";
    }

    // ============================================================
    //  6. ADD COURSE TO LIBRARY
    // ============================================================
    void addCourse(const Course& course) {
        for (const auto& c : courseLibrary)
            if (c == course)
                throw SMSException("Course already exists: " + course.getCourseCode());
        courseLibrary.push_back(course);
        cout << "  ✔  Course [" << course.getCourseCode()
             << "] " << course.getCourseName() << " added.\n";
    }

    // ============================================================
    //  7. ENROLL STUDENT IN COURSE
    // ============================================================
    void enrollStudent(int studentID, const string& courseCode) {
        Student* s = searchStudent(studentID);
        // Find course in library
        for (const auto& c : courseLibrary) {
            if (c.getCourseCode() == courseCode) {
                s->enrollCourse(c);
                cout << "  ✔  " << s->getName()
                     << " enrolled in " << courseCode << "\n";
                return;
            }
        }
        throw CourseNotFoundException(courseCode);
    }

    // ============================================================
    //  8. CALCULATE / DISPLAY GPA
    // ============================================================
    double calculateAndDisplayGPA(int studentID) {
        Student* s = searchStudent(studentID);
        // Virtual dispatch → correct calculateGPA() is called
        double gpa = s->calculateGPA();
        cout << "  CGPA for " << s->getName()
             << " (ID " << studentID << "): "
             << fixed << setprecision(2) << gpa << "\n";
        return gpa;
    }

    // ============================================================
    //  9. GENERATE STUDENT REPORT
    // ============================================================
    void generateReport(int studentID) const {
        Student* s = searchStudent(studentID);

        printDivider('*');
        cout << "            STUDENT ACADEMIC REPORT\n";
        printDivider('*');

        s->display();   // Virtual dispatch: correct display() called

        cout << "\n  ── GPA Summary ──\n";
        double gpa = s->calculateGPA();
        cout << "  CGPA : " << fixed << setprecision(2) << gpa << "  ";

        if      (gpa >= 3.7) cout << "(Distinction / Dean's List)\n";
        else if (gpa >= 3.0) cout << "(Merit)\n";
        else if (gpa >= 2.0) cout << "(Pass)\n";
        else                 cout << "(At Risk — Academic Probation)\n";

        // Total credits
        int totalCredits = 0;
        for (const auto& c : s->getCourses())
            totalCredits += c.getCredits();
        cout << "  Total Credits: " << totalCredits << "\n";
        printDivider('*');
    }

    // ============================================================
    //  STUDENT RANKING  (Additional Feature)
    // ============================================================
    void displayRanking() const {
        if (students.empty()) {
            cout << "  No students to rank.\n";
            return;
        }
        // Copy pointers and sort by CGPA (descending, via overloaded <)
        vector<Student*> ranked = students;
        sort(ranked.begin(), ranked.end(),
             [](Student* a, Student* b) { return *a < *b; });

        printDivider('-');
        cout << "  STUDENT RANKING (by CGPA)\n";
        printDivider('-');
        cout << left << setw(6) << "Rank"
                     << setw(8)  << "ID"
                     << setw(25) << "Name"
                     << setw(14) << "Type"
                     << "CGPA\n";
        printDivider('-');
        int rank = 1;
        for (auto s : ranked) {
            cout << left << setw(6) << rank++
                         << setw(8)  << s->getStudentID()
                         << setw(25) << s->getName()
                         << setw(14) << s->getType()
                         << fixed << setprecision(2) << s->getCGPA() << "\n";
        }
        printDivider('-');
    }

    // ============================================================
    //  TOTAL STATISTICS  (Additional Feature)
    // ============================================================
    void displayStatistics() const {
        if (students.empty()) {
            cout << "  No students in system.\n";
            return;
        }
        int ugCount = 0, pgCount = 0;
        double totalGPA = 0.0, maxGPA = 0.0, minGPA = 4.0;
        string topStudent;

        for (auto s : students) {
            double g = s->getCGPA();
            totalGPA += g;
            if (g > maxGPA) { maxGPA = g; topStudent = s->getName(); }
            if (g < minGPA) minGPA = g;
            if (s->getType() == "Undergraduate") ugCount++;
            else pgCount++;
        }
        double avgGPA = totalGPA / students.size();

        printDivider();
        cout << "         SYSTEM STATISTICS\n";
        printDivider();
        cout << "  Total Students     : " << students.size()  << "\n";
        cout << "  Undergraduate      : " << ugCount           << "\n";
        cout << "  Postgraduate       : " << pgCount           << "\n";
        cout << "  Average CGPA       : " << fixed << setprecision(2) << avgGPA << "\n";
        cout << "  Highest CGPA       : " << maxGPA << " (" << topStudent << ")\n";
        cout << "  Lowest CGPA        : " << minGPA            << "\n";
        cout << "  Courses in Library : " << courseLibrary.size() << "\n";
        printDivider();
    }

    // ============================================================
    //  UPDATE COURSE GRADE
    // ============================================================
    void updateGrade(int studentID, const string& courseCode, double gp) {
        Student* s = searchStudent(studentID);
        s->updateCourseGrade(courseCode, gp);
        cout << "  ✔  Grade updated for " << s->getName()
             << " in course " << courseCode << " → " << gp << "\n";
    }

    // ============================================================
    //  DISPLAY COURSE LIBRARY
    // ============================================================
    void displayCourses() const {
        if (courseLibrary.empty()) {
            cout << "  No courses in library.\n";
            return;
        }
        printDivider('-');
        cout << left << setw(10) << "Code"
                     << setw(30) << "Name"
                     << setw(10) << "Credits" << "\n";
        printDivider('-');
        for (const auto& c : courseLibrary)
            cout << left << setw(10) << c.getCourseCode()
                         << setw(30) << c.getCourseName()
                         << setw(10) << c.getCredits() << "\n";
        printDivider('-');
    }

    // ============================================================
    //  10. SAVE TO FILE
    // ============================================================
    void saveToFile(const string& filename) const {
        ofstream ofs(filename);
        if (!ofs.is_open())
            throw FileException(filename);

        // Save course library
        ofs << "COURSES:" << courseLibrary.size() << "\n";
        for (const auto& c : courseLibrary)
            ofs << c.serialize() << "\n";

        // Save students
        ofs << "STUDENTS:" << students.size() << "\n";
        for (auto s : students)
            ofs << s->serialize() << "\n";

        ofs.close();
        cout << "  ✔  Data saved to '" << filename << "'\n";
    }

    // ============================================================
    //  11. LOAD FROM FILE
    // ============================================================
    void loadFromFile(const string& filename) {
        ifstream ifs(filename);
        if (!ifs.is_open())
            throw FileException(filename);

        string line;

        // Load courses
        getline(ifs, line);
        int numCourses = stoi(line.substr(line.find(':') + 1));
        courseLibrary.clear();
        for (int i = 0; i < numCourses; i++) {
            getline(ifs, line);
            courseLibrary.push_back(Course::deserialize(line));
        }

        // Clear existing students
        for (auto s : students) delete s;
        students.clear();

        // Load students
        getline(ifs, line);
        int numStudents = stoi(line.substr(line.find(':') + 1));

        for (int i = 0; i < numStudents; i++) {
            getline(ifs, line);
            istringstream ss(line);
            vector<string> tokens;
            string token;
            while (getline(ss, token, '~'))
                tokens.push_back(token);

            // tokens[0] = type, [1]=id, [2]=name, [3]=age, [4]=email
            // [5]=dept, [6]=year, [7]=cgpa, [8]=numCourses, then courses
            string type    = tokens[0];
            int    id      = stoi(tokens[1]);
            string name    = tokens[2];
            int    age     = stoi(tokens[3]);
            string email   = tokens[4];
            string dept    = tokens[5];
            int    year    = stoi(tokens[6]);
            // tokens[7] = cgpa (recalculated), tokens[8] = course count
            int    nCourse = stoi(tokens[8]);

            Student* s = nullptr;

            if (type == "Undergraduate") {
                // Extra: tokens[9+nCourse*5] = major, scholarship
                string major = tokens[9 + nCourse];
                bool   schol = (tokens[10 + nCourse] == "1");
                s = new UndergraduateStudent(id, name, age, email,
                                             dept, year, major, schol);
            } else {
                string topic = tokens[9 + nCourse];
                string sup   = tokens[10 + nCourse];
                bool funded  = (tokens[11 + nCourse] == "1");
                s = new PostgraduateStudent(id, name, age, email,
                                            dept, year, topic, sup, funded);
            }

            // Restore courses
            for (int j = 0; j < nCourse; j++) {
                int base = 9 + j;
                Course c = Course::deserialize(tokens[base]);
                s->enrollCourse(c);
                s->updateCourseGrade(c.getCourseCode(), c.getGradePoints());
            }

            students.push_back(s);
        }

        ifs.close();
        cout << "  ✔  Data loaded from '" << filename << "'\n";
    }

    // ── Menu helper ───────────────────────────────────────────
    void printMenu() const {
        printHeader();
        cout << "   1.  Add Student\n";
        cout << "   2.  Delete Student\n";
        cout << "   3.  Search Student (by ID)\n";
        cout << "   4.  Search Student (by Name)\n";
        cout << "   5.  Update Student\n";
        cout << "   6.  Display All Students\n";
        cout << "   7.  Add Course\n";
        cout << "   8.  Enroll Student in Course\n";
        cout << "   9.  Update Grade\n";
        cout << "  10.  Calculate CGPA\n";
        cout << "  11.  Generate Student Report\n";
        cout << "  12.  Display Course Library\n";
        cout << "  13.  Display Student Rankings\n";
        cout << "  14.  Display Statistics\n";
        cout << "  15.  Save Data to File\n";
        cout << "  16.  Load Data from File\n";
        cout << "  17.  Exit\n";
        printDivider();
        cout << "  Choice: ";
    }

    // ── getInt / getString helpers ────────────────────────────
    static int getInt(const string& prompt) {
        int v;
        cout << "  " << prompt;
        while (!(cin >> v)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  Invalid input. " << prompt;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return v;
    }

    static string getStr(const string& prompt) {
        string s;
        cout << "  " << prompt;
        getline(cin, s);
        return s;
    }

    static double getDbl(const string& prompt) {
        double v;
        cout << "  " << prompt;
        while (!(cin >> v)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  Invalid input. " << prompt;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return v;
    }

    // ============================================================
    //  MAIN INTERACTIVE LOOP
    // ============================================================
    void run() {
        int choice = 0;
        do {
            try {
                printMenu();
                cin >> choice;
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "\n";

                switch (choice) {

                // ── 1. ADD STUDENT ────────────────────────────
                case 1: {
                    cout << "  Select type:\n"
                         << "    1. Undergraduate\n"
                         << "    2. Postgraduate\n";
                    int type = getInt("Type: ");

                    int    id   = getInt("Student ID: ");
                    string name = getStr("Full Name: ");
                    int    age  = getInt("Age: ");
                    string email = getStr("Email: ");
                    string dept  = getStr("Department: ");
                    int    year  = getInt("Year of Study: ");

                    if (type == 1) {
                        string major  = getStr("Major: ");
                        cout << "  Scholarship? (1=Yes, 0=No): ";
                        bool schol = (getInt("") == 1);
                        addStudent(new UndergraduateStudent(
                            id, name, age, email, dept, year, major, schol));
                    } else {
                        string topic = getStr("Research Topic: ");
                        string sup   = getStr("Supervisor: ");
                        cout << "  Funded? (1=Yes, 0=No): ";
                        bool funded = (getInt("") == 1);
                        addStudent(new PostgraduateStudent(
                            id, name, age, email, dept, year, topic, sup, funded));
                    }
                    break;
                }

                // ── 2. DELETE ─────────────────────────────────
                case 2:
                    deleteStudent(getInt("Student ID to delete: "));
                    break;

                // ── 3. SEARCH BY ID ───────────────────────────
                case 3: {
                    int id = getInt("Student ID: ");
                    Student* s = searchStudent(id);
                    s->display();
                    break;
                }

                // ── 4. SEARCH BY NAME ─────────────────────────
                case 4: {
                    string name = getStr("Name to search: ");
                    auto results = searchStudent(name);
                    cout << "  Found " << results.size() << " result(s):\n";
                    for (auto s : results) cout << *s << "\n";
                    break;
                }

                // ── 5. UPDATE ─────────────────────────────────
                case 5: {
                    int id     = getInt("Student ID: ");
                    string fld = getStr("Field (name/email/department/year): ");
                    string val = getStr("New Value: ");
                    updateStudent(id, fld, val);
                    break;
                }

                // ── 6. DISPLAY ALL ────────────────────────────
                case 6:
                    displayAllStudents();
                    break;

                // ── 7. ADD COURSE ─────────────────────────────
                case 7: {
                    string code = getStr("Course Code: ");
                    string name = getStr("Course Name: ");
                    int    cred = getInt("Credits: ");
                    addCourse(Course(code, name, cred));
                    break;
                }

                // ── 8. ENROLL ─────────────────────────────────
                case 8: {
                    int    id   = getInt("Student ID: ");
                    string code = getStr("Course Code: ");
                    enrollStudent(id, code);
                    break;
                }

                // ── 9. UPDATE GRADE ───────────────────────────
                case 9: {
                    int    id   = getInt("Student ID: ");
                    string code = getStr("Course Code: ");
                    double gp   = getDbl("Grade Points (0.0 – 4.0): ");
                    updateGrade(id, code, gp);
                    break;
                }

                // ── 10. CALCULATE CGPA ────────────────────────
                case 10:
                    calculateAndDisplayGPA(getInt("Student ID: "));
                    break;

                // ── 11. GENERATE REPORT ───────────────────────
                case 11:
                    generateReport(getInt("Student ID: "));
                    break;

                // ── 12. DISPLAY COURSES ───────────────────────
                case 12:
                    displayCourses();
                    break;

                // ── 13. RANKINGS ──────────────────────────────
                case 13:
                    displayRanking();
                    break;

                // ── 14. STATISTICS ────────────────────────────
                case 14:
                    displayStatistics();
                    break;

                // ── 15. SAVE ──────────────────────────────────
                case 15:
                    saveToFile(getStr("Filename (e.g. data.txt): "));
                    break;

                // ── 16. LOAD ──────────────────────────────────
                case 16:
                    loadFromFile(getStr("Filename (e.g. data.txt): "));
                    break;

                // ── 17. EXIT ──────────────────────────────────
                case 17:
                    cout << "  Thank you for using SMS. Goodbye!\n";
                    break;

                default:
                    cout << "  Invalid choice. Please enter 1-17.\n";
                }

            // ── Exception Handling ────────────────────────────
            } catch (const DuplicateStudentException& e) {
                cerr << "\n  [ERROR] " << e.what() << "\n";
            } catch (const StudentNotFoundException& e) {
                cerr << "\n  [ERROR] " << e.what() << "\n";
            } catch (const InvalidGPAException& e) {
                cerr << "\n  [ERROR] " << e.what() << "\n";
            } catch (const InvalidIDException& e) {
                cerr << "\n  [ERROR] " << e.what() << "\n";
            } catch (const FileException& e) {
                cerr << "\n  [ERROR] " << e.what() << "\n";
            } catch (const CourseNotFoundException& e) {
                cerr << "\n  [ERROR] " << e.what() << "\n";
            } catch (const SMSException& e) {
                cerr << "\n  [ERROR] " << e.what() << "\n";
            } catch (const exception& e) {
                cerr << "\n  [FATAL] Unexpected error: " << e.what() << "\n";
            }

            if (choice != 17) {
                cout << "\n  Press Enter to continue...";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }

        } while (choice != 17);
    }
};

// ============================================================
//  MAIN
// ============================================================
int main() {
    StudentManagementSystem sms;

    // ── Demo Data (auto-loaded at startup) ────────────────────
    try {
        // Courses
        sms.addCourse(Course("CS101", "Intro to Programming",     3));
        sms.addCourse(Course("CS201", "Data Structures",          3));
        sms.addCourse(Course("MA101", "Calculus I",               4));
        sms.addCourse(Course("CS301", "Algorithms",               3));
        sms.addCourse(Course("CS501", "Machine Learning",         3));
        sms.addCourse(Course("CS601", "Deep Learning Research",   3));

        // Undergraduate students
        auto* ug1 = new UndergraduateStudent(
            1001, "Alice Johnson", 20, "alice@uni.edu",
            "Computer Science", 2, "Software Engineering", true);
        ug1->enrollCourse(Course("CS101", "Intro to Programming",  3));
        ug1->updateCourseGrade("CS101", 3.7);
        ug1->enrollCourse(Course("CS201", "Data Structures",       3));
        ug1->updateCourseGrade("CS201", 3.3);
        ug1->enrollCourse(Course("MA101", "Calculus I",            4));
        ug1->updateCourseGrade("MA101", 3.0);
        sms.addStudent(ug1);

        auto* ug2 = new UndergraduateStudent(
            1002, "Bob Smith", 21, "bob@uni.edu",
            "Electrical Engineering", 3, "Embedded Systems", false);
        ug2->enrollCourse(Course("CS101", "Intro to Programming",  3));
        ug2->updateCourseGrade("CS101", 2.7);
        ug2->enrollCourse(Course("MA101", "Calculus I",            4));
        ug2->updateCourseGrade("MA101", 2.3);
        sms.addStudent(ug2);

        // Postgraduate students
        auto* pg1 = new PostgraduateStudent(
            2001, "Carol Davis", 25, "carol@uni.edu",
            "Computer Science", 1,
            "Neural Networks for NLP", "Dr. Alan Turing", true);
        pg1->enrollCourse(Course("CS501", "Machine Learning",      3));
        pg1->updateCourseGrade("CS501", 4.0);
        pg1->enrollCourse(Course("CS601", "Deep Learning Research",3));
        pg1->updateCourseGrade("CS601", 3.7);
        sms.addStudent(pg1);

        auto* pg2 = new PostgraduateStudent(
            2002, "David Lee", 27, "david@uni.edu",
            "Mathematics", 2,
            "Topology and Graph Theory", "Dr. Emmy Noether", false);
        pg2->enrollCourse(Course("CS301", "Algorithms",            3));
        pg2->updateCourseGrade("CS301", 3.3);
        sms.addStudent(pg2);

    } catch (const exception& e) {
        cerr << "[Demo Data Error] " << e.what() << "\n";
    }

    // Start the interactive menu
    sms.run();

    return 0;
}

/*
 * ============================================================
 * COMPILATION INSTRUCTIONS (VS Code / Terminal)
 * ============================================================
 *
 *  g++ -std=c++17 -Wall -Wextra -o sms StudentManagementSystem.cpp
 *  ./sms            (Linux / macOS)
 *  sms.exe          (Windows)
 *
 * ============================================================
 * OOP CONCEPTS DEMONSTRATED
 * ============================================================
 *  ✓ Abstract Base Class      — Person (pure virtual display, calculateGPA)
 *  ✓ Single Inheritance       — Student : Person
 *  ✓ Multilevel Inheritance   — Undergraduate/Postgraduate : Student : Person
 *  ✓ Runtime Polymorphism     — display(), calculateGPA(), getType() via vtable
 *  ✓ Virtual Destructor       — ~Person() virtual
 *  ✓ Operator Overloading     — ==, <, << for Student and Course
 *  ✓ Function Overloading     — searchStudent(int) / searchStudent(string)
 *  ✓ Dynamic Memory Allocation— vector<Student*> with new/delete
 *  ✓ Constructors             — Default, Parameterized, Copy in every class
 *  ✓ Encapsulation            — private members + public accessors
 *  ✓ Exception Handling       — 6 custom exception classes + try/catch chain
 *  ✓ File Handling            — ofstream (save) / ifstream (load)
 *  ✓ STL Vectors & Strings    — vector<Student*>, vector<Course>, std::string
 *  ✓ Smart pointer style      — base-class pointers for polymorphic dispatch
 * ============================================================
 */
