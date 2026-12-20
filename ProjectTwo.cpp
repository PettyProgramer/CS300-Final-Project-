// Geoffrey Townsend
// CS 300 - Project Two: ABCU Advising Assistance Program
// Build: g++ -std=c++11 -Wall -Wextra ProjectTwo.cpp -o ProjectTwo

#include <cctype>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using std::cin;
using std::cout;
using std::string;
using std::vector;

struct Course {
    string number;
    string title;
    vector<string> prerequisites;
};

// Each node owns its two subtrees, so replacing the catalog frees the old tree.
struct CourseNode {
    Course course;
    std::unique_ptr<CourseNode> left;
    std::unique_ptr<CourseNode> right;

    explicit CourseNode(const Course& value) : course(value) {}
};

using CourseTree = std::unique_ptr<CourseNode>;

string trim(const string& text) {
    const string whitespace = " \t\r\n";
    const size_t first = text.find_first_not_of(whitespace);
    if (first == string::npos) {
        return "";
    }
    return text.substr(first, text.find_last_not_of(whitespace) - first + 1);
}

// Normalize both file entries and advisor input so "csci400" matches "CSCI400".
string courseKey(string number) {
    number = trim(number);
    for (char& ch : number) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return number;
}

// Only commas outside quotes separate fields. Two quotes inside a quoted
// title represent one literal quote. Keep empty fields for column validation.
bool splitCsvRow(const string& line, vector<string>& fields) {
    string field;
    bool inQuotes = false;
    bool afterQuote = false;

    for (size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (inQuotes) {
            if (ch != '"') {
                field += ch;
            } else if (i + 1 < line.size() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                inQuotes = false;
                afterQuote = true;
            }
        } else if (ch == ',') {
            fields.push_back(trim(field));
            field.clear();
            afterQuote = false;
        } else if (afterQuote) {
            if (!std::isspace(static_cast<unsigned char>(ch))) {
                return false;
            }
        } else if (ch == '"') {
            if (!trim(field).empty()) {
                return false;
            }
            field.clear();
            inQuotes = true;
        } else {
            field += ch;
        }
    }
    fields.push_back(trim(field));
    return !inQuotes;
}

bool parseCourseRow(const string& line, Course& course) {
    vector<string> fields;
    if (!splitCsvRow(line, fields) || fields.size() < 2 ||
        fields[0].empty() || fields[1].empty()) {
        return false;
    }

    course.number = courseKey(fields[0]);
    course.title = fields[1];
    // The supplied file pads unused prerequisite columns with empty fields.
    for (size_t i = 2; i < fields.size(); ++i) {
        if (!fields[i].empty()) {
            course.prerequisites.push_back(courseKey(fields[i]));
        }
    }
    return true;
}

// Insert by course number. A duplicate would make a lookup ambiguous.
bool insertCourse(CourseTree& node, const Course& course) {
    if (!node) {
        node.reset(new CourseNode(course));
        return true;
    }
    if (course.number < node->course.number) {
        return insertCourse(node->left, course);
    }
    if (course.number > node->course.number) {
        return insertCourse(node->right, course);
    }
    return false;
}

const Course* findCourse(const CourseTree& root, const string& number) {
    const CourseNode* current = root.get();
    while (current) {
        if (number == current->course.number) {
            return &current->course;
        }
        current = number < current->course.number
                    ? current->left.get() : current->right.get();
    }
    return nullptr;
}

// Search from the root because a prerequisite can be anywhere in the tree.
bool checkPrerequisites(const CourseTree& node, const CourseTree& root) {
    if (!node) {
        return true;
    }
    const Course& course = node->course;
    for (const string& number : course.prerequisites) {
        if (number == course.number) {
            cout << course.number << " cannot be its own prerequisite.\n";
            return false;
        }
        if (!findCourse(root, number)) {
            cout << course.number << " requires missing course " << number << ".\n";
            return false;
        }
    }
    return checkPrerequisites(node->left, root) &&
           checkPrerequisites(node->right, root);
}

void loadCourses(const string& fileName, CourseTree& catalog) {
    std::ifstream file(fileName);
    if (!file) {
        cout << "Could not open file: " << fileName << ". Check the file name or path.\n";
        return;
    }

    // Build separately so a failed reload never erases a working catalog.
    CourseTree candidate;
    string line;
    size_t lineNumber = 0;
    size_t count = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        // Some spreadsheet exports put a UTF-8 byte order mark on line one.
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        if (trim(line).empty()) {
            continue;
        }

        Course course;
        if (!parseCourseRow(line, course)) {
            cout << "Invalid data on line " << lineNumber
                 << ". Check the course number, title, and CSV quotes.\n";
            return;
        }
        if (!insertCourse(candidate, course)) {
            cout << "Duplicate course " << course.number << " on line "
                 << lineNumber << ".\n";
            return;
        }
        ++count;
    }

    if (file.bad() || !file.eof()) {
        cout << "Could not finish reading " << fileName << ".\n";
        return;
    }
    if (!candidate) {
        cout << "The file contains no courses.\n";
        return;
    }
    // Validate after reading every row: prerequisites may appear later in the file.
    if (!checkPrerequisites(candidate, candidate)) {
        return;
    }
    catalog = std::move(candidate);
    cout << "Loaded " << count << (count == 1 ? " course.\n" : " courses.\n");
}

// In-order traversal prints every course, including math, in ascending order.
void printCourseList(const CourseTree& node) {
    if (!node) {
        return;
    }
    printCourseList(node->left);
    cout << node->course.number << ", " << node->course.title << '\n';
    printCourseList(node->right);
}

void printCourse(const CourseTree& catalog, const string& number) {
    const Course* course = findCourse(catalog, number);
    if (!course) {
        cout << "Course not found: " << number << ".\n";
        return;
    }
    cout << course->number << ", " << course->title << '\n';
    if (course->prerequisites.empty()) {
        cout << "Prerequisites: None\n";
        return;
    }

    // Keep the sample's summary, then give advisors the matching titles.
    cout << "Prerequisites: ";
    for (size_t i = 0; i < course->prerequisites.size(); ++i) {
        if (i > 0) {
            cout << ", ";
        }
        cout << course->prerequisites[i];
    }
    cout << '\n';
    for (const string& prerequisite : course->prerequisites) {
        const Course* required = findCourse(catalog, prerequisite);
        if (required) {
            cout << "    " << required->number << ", " << required->title << '\n';
        }
    }
}

void printMenu() {
    cout << "\n   1. Load Data Structure.\n"
         << "   2. Print Course List.\n"
         << "   3. Print Course.\n"
         << "   9. Exit\n\n"
         << "What would you like to do? ";
}

int main() {
    CourseTree catalog;
    string choice;
    cout << "Welcome to the course planner.\n";

    while (true) {
        printMenu();
        // Read the entire choice so partial numbers like "2abc" are rejected.
        if (!std::getline(cin, choice)) {
            break;
        }
        choice = trim(choice);
        if (choice == "9") {
            break;
        } else if (choice == "1") {
            cout << "Enter the course data file name: ";
            string fileName;
            if (!std::getline(cin, fileName)) {
                break;
            }
            fileName = trim(fileName);
            // Windows "Copy as path" surrounds the file name with quotes.
            if (fileName.size() >= 2 && fileName.front() == '"' && fileName.back() == '"') {
                fileName = fileName.substr(1, fileName.size() - 2);
            }
            if (fileName.empty()) {
                cout << "Please enter a file name.\n";
            } else {
                loadCourses(fileName, catalog);
            }
        } else if (choice == "2" || choice == "3") {
            if (!catalog) {
                cout << "Please load a course file using option 1 first.\n";
                continue;
            }
            if (choice == "2") {
                cout << "Here is a sample schedule:\n\n";
                printCourseList(catalog);
            } else {
                cout << "What course do you want to know about? ";
                string number;
                if (!std::getline(cin, number)) {
                    break;
                }
                number = courseKey(number);
                if (number.empty()) {
                    cout << "Please enter a course number.\n";
                } else {
                    printCourse(catalog, number);
                }
            }
        } else if (choice.empty()) {
            cout << "Please enter 1, 2, 3, or 9.\n";
        } else {
            cout << choice << " is not a valid option.\n";
        }
    }

    cout << "Thank you for using the course planner!\n";
    return 0;
}
