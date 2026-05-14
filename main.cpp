#include <iostream>
#include <vector>
#include <ctime>
#include <cstdio>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <cctype>

using namespace std;

const double DAILY_PENALTY_RATE = 10.0; // amount of penalty
const string DELETE_PASSWORD = "admin123"; //pass to delete records

// -------------------------------------------- STRUCT -------------------------------------------- //
struct Record {
    string name;
    string title;
    string borrowDate;
    string dueDate;
    string returnDate;
    string status;
    double penalty;
};

vector<Record> records;

// prints horizontal lines for cleaner output sections
void printDivider(int width = 74, char fill = '=') {
    cout << string(width, fill) << '\n';
}

// prints text fields in aligned label: value format
void printLabelValue(const string& label, const string& value, int width = 14) {
    cout << left << setw(width) << (label + ":") << value << '\n';
}

// prints decimal values like penalty in aligned format
void printLabelValue(const string& label, double value, int width = 14) {
    cout << left << setw(width) << (label + ":")
         << fixed << setprecision(2) << value << '\n';
}

// removes spaces before and after the input
string trim(const string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos) {
        return "";
    }

    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

// converts text to lowercase for easier matching
string normalizeText(const string& text) {
    string normalized = trim(text);

    transform(normalized.begin(), normalized.end(), normalized.begin(),
              [](unsigned char ch) { return static_cast<char>(tolower(ch)); });

    return normalized;
}

// checks if the date format is valid before using it
bool parseDate(const string& date, tm& parsedDate) {
    int y, m, d;
    if (sscanf(date.c_str(), "%d-%d-%d", &y, &m, &d) != 3) {
        return false;
    }

    tm temp = {};
    temp.tm_year = y - 1900;
    temp.tm_mon = m - 1;
    temp.tm_mday = d;
    temp.tm_hour = 12;

    if (mktime(&temp) == -1) {
        return false;
    }

    if (temp.tm_year != y - 1900 || temp.tm_mon != m - 1 || temp.tm_mday != d) {
        return false;
    }

    parsedDate = temp;
    return true;
}

// -------------------------------------------- DATE -------------------------------------------- //
// gets the current date based on the system date
string getTodayDate() {
    time_t t = time(0);
    tm* now = localtime(&t);

    char buffer[11];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", now);
    return string(buffer);
}

// adds the borrowed days to get the due date
string addDaysToDate(const string& date, int daysToAdd) {
    tm parsedDate;
    if (!parseDate(date, parsedDate)) {
        return "";
    }

    parsedDate.tm_mday += daysToAdd;
    if (mktime(&parsedDate) == -1) {
        return "";
    }

    char buffer[11];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", &parsedDate);
    return string(buffer);
}

// finds the number of days between two dates
int daysBetweenDates(const string& startDate, const string& endDate) {
    tm start = {}, end = {};

    if (!parseDate(startDate, start) || !parseDate(endDate, end)) {
        return 0;
    }

    time_t startTime = mktime(&start);
    time_t endTime = mktime(&end);

    if (startTime == -1 || endTime == -1) {
        return 0;
    }

    double difference = difftime(endTime, startTime);
    return static_cast<int>(difference / (60 * 60 * 24));
}

// -------------------------------------------- LOGIC -------------------------------------------- //
// computes the penalty based on how many days late the return is
double calculatePenalty(string due, string ret, int &daysLate) {
    int difference = daysBetweenDates(due, ret);

    if (difference > 0) {
        daysLate = difference;
        return daysLate * DAILY_PENALTY_RATE;
    }

    daysLate = 0;
    return 0;
}

// saves a new borrowed book record
void borrowBook(string name, string title, int days) {
    name = trim(name);
    title = trim(title);

    // change days==0 to test penalty
    if (name.empty() || title.empty() || days <= 0) {
        cout << "ERROR\n";
        return;
    }

    string today = getTodayDate();

    Record r;
    r.name = name;
    r.title = title;
    r.borrowDate = today;
    r.dueDate = addDaysToDate(today, days);
    r.returnDate = "";
    r.status = "Borrowed";
    r.penalty = 0;

    records.push_back(r);
    cout << '\n';
    printDivider(52, '-');
    cout << "BORROWED SUCCESSFULLY\n";
    printDivider(52, '-');
    printLabelValue("Name", r.name);
    printLabelValue("Book Title", r.title);
    printLabelValue("Borrow Date", r.borrowDate);
    printLabelValue("Due Date", r.dueDate);
    printLabelValue("Status", r.status);
    printDivider(52, '-');
}

// updates a record when a borrowed book is returned
void returnBook(string name, string title) {
    string normalizedName = normalizeText(name);
    string normalizedTitle = normalizeText(title);

    // matches the borrower and title, then checks if it is still borrowed
    for (auto &r : records) {
        if (normalizeText(r.name) == normalizedName &&
            normalizeText(r.title) == normalizedTitle &&
            r.status == "Borrowed") {

            string today = getTodayDate();
            int daysLate;

            double penalty = calculatePenalty(r.dueDate, today, daysLate);

            r.returnDate = today;
            r.penalty = penalty;

            if (penalty > 0) {
                r.status = "Returned Late";
                cout << '\n';
                printDivider(52, '-');
                cout << "BOOK RETURNED LATE\n";
                printDivider(52, '-');
                printLabelValue("Name", r.name);
                printLabelValue("Book Title", r.title);
                printLabelValue("Return Date", r.returnDate);
                printLabelValue("Status", r.status);
                printLabelValue("Days Late", to_string(daysLate));
                printLabelValue("Penalty", penalty);
                printDivider(52, '-');
            } else {
                r.status = "Returned On Time";
                cout << '\n';
                printDivider(52, '-');
                cout << "BOOK RETURNED SUCCESSFULLY\n";
                printDivider(52, '-');
                printLabelValue("Name", r.name);
                printLabelValue("Book Title", r.title);
                printLabelValue("Return Date", r.returnDate);
                printLabelValue("Status", r.status);
                printDivider(52, '-');
            }

            return;
        }
    }

    cout << "NOT FOUND\n";
}

// displays all saved records in table format
void showRecords() {
    cout << '\n';
    printDivider();
    cout << left
         << setw(8) << "No."
         << setw(20) << "Name"
         << setw(24) << "Book Title"
         << setw(18) << "Status"
         << "Penalty" << '\n';
    printDivider(74, '-');

    if (records.empty()) {
        cout << "No records found.\n";
        printDivider();
        return;
    }

    for (size_t i = 0; i < records.size(); i++) {
        cout << left
             << setw(8) << (i + 1)
             << setw(20) << records[i].name
             << setw(24) << records[i].title
             << setw(18) << records[i].status
             << fixed << setprecision(2) << records[i].penalty << '\n';
    }
    printDivider();
}

// deletes a record only if the password is correct
void removeRecord(int index, string password) {
    if (password != DELETE_PASSWORD) {
        cout << "INVALID PASSWORD\n";
        return;
    }

    if (index < 0 || static_cast<size_t>(index) >= records.size()) {
        cout << "\nNOT FOUND\n";
        return;
    }

    records.erase(records.begin() + index);
    cout << "REMOVED\n";
}

// -------------------------------------------- MAIN MENU -------------------------------------------- //
int main() {

    int choice;

    do {
        cout << '\n';
        printDivider(66);
        cout << "      LIBRARY BOOK BORROWING AND RETURN MONITORING SYSTEM\n";
        cout << "                 WITH LATE PENALTY CALCULATOR\n";
        printDivider(66);
        cout << "\nSelect an option:\n\n";
        cout << "  [1] Borrow Book\n";
        cout << "  [2] Return Book\n";
        cout << "  [3] Show Records\n";
        cout << "  [4] Delete Record\n";
        cout << "  [5] Exit\n";
        cout << "\nChoice: ";
        // prevents infinite loop if the user enters letters
        if (!(cin >> choice)) {
            if (cin.eof()) {
                break;
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "\nInvalid input. Please enter a number from 1 to 5.\n";
            continue;
        }

        if (choice == 1) {
            string name, title;
            int days;

            // reads whole line input for names and titles with spaces
            cout << "Name: ";
            cin.ignore();
            getline(cin, name);

            cout << "Title: ";
            getline(cin, title);

            cout << "Days: ";
            cin >> days;

            borrowBook(name, title, days);

        } else if (choice == 2) {
            string name, title;

            cout << "Name: ";
            cin.ignore();
            getline(cin, name);

            cout << "Title: ";
            getline(cin, title);

            returnBook(name, title);

        } else if (choice == 3) {
            showRecords();

        } else if (choice == 4) {
            int recordNumber;
            string password;

            // shows records first so the user can choose what to delete
            showRecords();

            if (records.empty()) {
                continue;
            }

            cout << "Record number to delete: ";
            // makes sure the record number is numeric
            if (!(cin >> recordNumber)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "\nInvalid input. Please enter a valid record number.\n";
                continue;
            }

            cout << "Password: ";
            cin >> password;

            removeRecord(recordNumber - 1, password);
        }

    } while (choice != 5);

    return 0;
}
