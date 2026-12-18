// Charles Kwena
// CS 300 - Project Two: ABCU Advising Assistance Program
// Southern New Hampshire University

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct Course {
    string number;
    string title;
    vector<string> prerequisites;
};

// Each node owns its children, so memory is released automatically.
class CourseTree {
private:
    struct Node {
        Course course;
        unique_ptr<Node> left;
        unique_ptr<Node> right;
        explicit Node(const Course& value) : course(value) {}
    };

    unique_ptr<Node> root;

    static bool insertNode(unique_ptr<Node>& node, const Course& course) {
        if (!node) {
            node.reset(new Node(course));
            return true;
        }
        if (course.number < node->course.number) {
            return insertNode(node->left, course);
        }
        if (course.number > node->course.number) {
            return insertNode(node->right, course);
        }
        return false; // Duplicate course numbers are invalid.
    }

    // In-order traversal visits course numbers from lowest to highest.
    static void printInOrder(const Node* node) {
        if (!node) {
            return;
        }
        printInOrder(node->left.get());
        cout << node->course.number << ", " << node->course.title << '\n';
        printInOrder(node->right.get());
    }

public:
    bool insert(const Course& course) {
        return insertNode(root, course);
    }

    const Course* search(const string& number) const {
        const Node* current = root.get();
        while (current) {
            if (number == current->course.number) {
                return &current->course;
            }
            current = number < current->course.number
                ? current->left.get() : current->right.get();
        }
        return nullptr;
    }

    void printCourses() const {
        printInOrder(root.get());
    }

    // Replace the old tree only after an entire new file is validated.
    void replaceWith(CourseTree& other) {
        root.swap(other.root);
    }
};

string trim(const string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) {
        return "";
    }
    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

string uppercase(string value) {
    transform(value.begin(), value.end(), value.begin(),
        [](unsigned char character) { return static_cast<char>(toupper(character)); });
    return value;
}

// Split a CSV row, allowing quoted fields and escaped double quotes.
// A malformed quoted field is rejected instead of silently losing data.
bool splitCsv(const string& line, vector<string>& fields) {
    string field;
    bool inQuotes = false;
    bool closedQuote = false;
    fields.clear();

    for (size_t i = 0; i < line.size(); ++i) {
        const char character = line[i];
        if (inQuotes) {
            if (character == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    inQuotes = false;
                    closedQuote = true;
                }
            } else {
                field += character;
            }
        } else if (character == ',') {
            fields.push_back(trim(field));
            field.clear();
            closedQuote = false;
        } else if (character == '"') {
            if (closedQuote || !trim(field).empty()) {
                return false;
            }
            field.clear();
            inQuotes = true;
        } else if (closedQuote) {
            if (!isspace(static_cast<unsigned char>(character))) {
                return false;
            }
        } else {
            field += character;
        }
    }
    if (inQuotes) {
        return false;
    }
    fields.push_back(trim(field));
    return true;
}

bool validCourseNumber(const string& number) {
    if (number.empty()) {
        return false;
    }
    return all_of(number.begin(), number.end(), [](unsigned char character) {
        return isalnum(character) != 0;
    });
}

// Read and validate courses first, then verify prerequisite references.
// This supports prerequisites listed anywhere in the input file.
bool loadCourses(const string& filename, CourseTree& tree) {
    ifstream input(filename);
    if (!input) {
        cout << "Error: Unable to open file " << filename << ".\n";
        return false;
    }

    CourseTree pendingTree;
    vector<Course> courses;
    string line;
    size_t lineNumber = 0;
    while (getline(input, line)) {
        ++lineNumber;
        // Remove a UTF-8 byte order mark if the file contains one.
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        if (trim(line).empty()) {
            continue;
        }

        vector<string> fields;
        if (!splitCsv(line, fields) || fields.size() < 2 ||
            !validCourseNumber(fields[0]) || fields[1].empty()) {
            cout << "Error: Invalid course record on line " << lineNumber << ".\n";
            return false;
        }

        Course course;
        course.number = uppercase(fields[0]);
        course.title = fields[1];
        for (size_t i = 2; i < fields.size(); ++i) {
            if (fields[i].empty()) {
                continue; // Empty optional prerequisite fields are allowed.
            }
            const string prerequisite = uppercase(fields[i]);
            if (!validCourseNumber(prerequisite) || prerequisite == course.number) {
                cout << "Error: Invalid prerequisite on line " << lineNumber << ".\n";
                return false;
            }
            if (find(course.prerequisites.begin(), course.prerequisites.end(),
                     prerequisite) == course.prerequisites.end()) {
                course.prerequisites.push_back(prerequisite);
            }
        }
        if (!pendingTree.insert(course)) {
            cout << "Error: Duplicate course number " << course.number << ".\n";
            return false;
        }
        courses.push_back(course);
    }

    if (input.bad() || courses.empty()) {
        cout << "Error: File could not be read or contains no courses.\n";
        return false;
    }

    for (const Course& course : courses) {
        for (const string& prerequisite : course.prerequisites) {
            if (!pendingTree.search(prerequisite)) {
                cout << "Error: Prerequisite " << prerequisite << " for "
                     << course.number << " was not found in the file.\n";
                return false;
            }
        }
    }

    tree.replaceWith(pendingTree);
    cout << "Course data loaded successfully. (" << courses.size() << " courses)\n";
    return true;
}

void printCourse(const CourseTree& tree, const string& number) {
    const Course* course = tree.search(uppercase(trim(number)));
    if (!course) {
        cout << "Course not found.\n";
        return;
    }
    cout << course->number << ", " << course->title << '\n';
    if (course->prerequisites.empty()) {
        cout << "Prerequisites: None\n";
        return;
    }
    cout << "Prerequisites:\n";
    for (const string& number : course->prerequisites) {
        const Course* prerequisite = tree.search(number);
        if (prerequisite) {
            cout << "  " << prerequisite->number << ", " << prerequisite->title << '\n';
        }
    }
}

void displayMenu() {
    cout << "\n1. Load Data Structure.\n"
         << "2. Print Course List.\n"
         << "3. Print Course.\n"
         << "9. Exit\n\n"
         << "What would you like to do? ";
}

int main() {
    CourseTree tree;
    bool loaded = false;
    string choice;
    cout << "Welcome to the course planner.\n";

    // Read complete input lines to reject entries such as 2abc or 1.5.
    while (true) {
        displayMenu();
        if (!getline(cin, choice)) {
            break;
        }
        choice = trim(choice);
        if (choice == "1") {
            string filename;
            cout << "Enter the course data file name: ";
            if (!getline(cin, filename)) {
                break;
            }
            filename = trim(filename);
            if (filename.size() >= 2 && filename.front() == '"' && filename.back() == '"') {
                filename = filename.substr(1, filename.size() - 2);
            }
            if (loadCourses(filename, tree)) {
                loaded = true;
            }
        } else if (choice == "2") {
            if (!loaded) {
                cout << "Error: Please load the course data first.\n";
            } else {
                cout << "Here is a sample schedule:\n\n";
                tree.printCourses();
            }
        } else if (choice == "3") {
            if (!loaded) {
                cout << "Error: Please load the course data first.\n";
            } else {
                string number;
                cout << "What course do you want to know about? ";
                if (!getline(cin, number)) {
                    break;
                }
                printCourse(tree, number);
            }
        } else if (choice == "9") {
            break;
        } else {
            cout << "Invalid option. Please enter 1, 2, 3, or 9.\n";
        }
    }
    cout << "Thank you for using the course planner!\n";
    return 0;
}
