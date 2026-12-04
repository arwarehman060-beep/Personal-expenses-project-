#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <algorithm>

using namespace std;

struct Expense {
    int id;
    double amount;
    string category;
    string date;        // Use YYYY-MM-DD
    string description;
};

const string DATA_FILE = "expenses.txt";

string cleanField(string value) {
    // Keep the file format simple by replacing the delimiter.
    replace(value.begin(), value.end(), '|', '/');
    return value;
}

string readText(const string& prompt) {
    string value;
    cout << prompt;
    getline(cin, value);
    return cleanField(value);
}

int readInt(const string& prompt) {
    while (true) {
        cout << prompt;
        string line;
        getline(cin, line);
        stringstream ss(line);
        int value;
        char extra;
        if (ss >> value && !(ss >> extra)) return value;
        cout << "Please enter a valid whole number.\n";
    }
}

double readAmount(const string& prompt) {
    while (true) {
        cout << prompt;
        string line;
        getline(cin, line);
        stringstream ss(line);
        double value;
        char extra;
        if (ss >> value && !(ss >> extra) && value > 0) return value;
        cout << "Please enter a valid amount greater than 0.\n";
    }
}

vector<Expense> loadExpenses() {
    vector<Expense> expenses;
    ifstream file(DATA_FILE);
    if (!file.is_open()) return expenses;

    string line;
    while (getline(file, line)) {
        stringstream ss(line);
        string idText, amountText, category, date, description;

        if (getline(ss, idText, '|') &&
            getline(ss, amountText, '|') &&
            getline(ss, category, '|') &&
            getline(ss, date, '|') &&
            getline(ss, description)) {
            try {
                Expense e;
                e.id = stoi(idText);
                e.amount = stod(amountText);
                e.category = category;
                e.date = date;
                e.description = description;
                expenses.push_back(e);
            } catch (...) {
                // Ignore damaged or incomplete records.
            }
        }
    }
    return expenses;
}

bool saveExpenses(const vector<Expense>& expenses) {
    ofstream file(DATA_FILE);
    if (!file.is_open()) {
        cout << "Error: Could not save the expense file.\n";
        return false;
    }

    for (const Expense& e : expenses) {
        file << e.id << '|'
             << fixed << setprecision(2) << e.amount << '|'
             << cleanField(e.category) << '|'
             << cleanField(e.date) << '|'
             << cleanField(e.description) << '\n';
    }
    return true;
}

int nextId(const vector<Expense>& expenses) {
    int largest = 0;
    for (const Expense& e : expenses) largest = max(largest, e.id);
    return largest + 1;
}

void printHeading(const string& heading) {
    cout << "\n============================================================\n";
    cout << "  " << heading << '\n';
    cout << "============================================================\n";
}

void addExpense(vector<Expense>& expenses) {
    printHeading("ADD NEW EXPENSE");

    Expense e;
    e.id = nextId(expenses);
    e.amount = readAmount("Enter amount (Rs): ");
    e.category = readText("Enter category (Food/Transport/Education etc.): ");
    e.date = readText("Enter date (YYYY-MM-DD): ");
    e.description = readText("Enter description: ");

    if (e.category.empty() || e.date.empty() || e.description.empty()) {
        cout << "Category, date and description cannot be empty. Expense not added.\n";
        return;
    }

    expenses.push_back(e);
    if (saveExpenses(expenses))
        cout << "Expense added successfully! Your Expense ID is " << e.id << ".\n";
}

void viewExpenses(const vector<Expense>& expenses) {
    printHeading("ALL EXPENSES");

    if (expenses.empty()) {
        cout << "No expenses found. Add an expense first.\n";
        return;
    }

    cout << left << setw(6) << "ID"
         << right << setw(12) << "Amount"
         << "   " << left << setw(16) << "Category"
         << setw(14) << "Date" << "Description\n";
    cout << string(75, '-') << '\n';

    for (const Expense& e : expenses) {
        cout << left << setw(6) << e.id
             << right << setw(12) << fixed << setprecision(2) << e.amount
             << "   " << left << setw(16) << e.category
             << setw(14) << e.date << e.description << '\n';
    }
}

void searchExpense(const vector<Expense>& expenses) {
    printHeading("SEARCH EXPENSE");

    if (expenses.empty()) {
        cout << "No expenses available to search.\n";
        return;
    }

    int id = readInt("Enter Expense ID: ");
    for (const Expense& e : expenses) {
        if (e.id == id) {
            cout << "\nExpense found:\n";
            cout << "ID: " << e.id << '\n'
                 << "Amount: Rs " << fixed << setprecision(2) << e.amount << '\n'
                 << "Category: " << e.category << '\n'
                 << "Date: " << e.date << '\n'
                 << "Description: " << e.description << '\n';
            return;
        }
    }
    cout << "No expense found with ID " << id << ".\n";
}

void categoryWiseExpenses(const vector<Expense>& expenses) {
    printHeading("CATEGORY-WISE EXPENSES");

    if (expenses.empty()) {
        cout << "No expenses available.\n";
        return;
    }

    vector<pair<string, double>> totals;
    for (const Expense& e : expenses) {
        auto it = find_if(totals.begin(), totals.end(),
            [&](const pair<string, double>& item) {
                return item.first == e.category;
            });

        if (it == totals.end()) totals.push_back({e.category, e.amount});
        else it->second += e.amount;
    }

    for (const auto& item : totals) {
        cout << left << setw(20) << item.first
             << "Rs " << fixed << setprecision(2) << item.second << '\n';
    }
}

void totalExpenses(const vector<Expense>& expenses) {
    printHeading("TOTAL EXPENSES");

    double total = 0;
    for (const Expense& e : expenses) total += e.amount;

    cout << "Number of expenses: " << expenses.size() << '\n';
    cout << "Total amount: Rs " << fixed << setprecision(2) << total << '\n';
}

void monthlySummary(const vector<Expense>& expenses) {
    printHeading("MONTHLY SUMMARY");

    string month = readText("Enter month (YYYY-MM): ");
    if (month.size() != 7 || month[4] != '-') {
        cout << "Please use the YYYY-MM format, for example 2026-12.\n";
        return;
    }

    double total = 0;
    int count = 0;

    for (const Expense& e : expenses) {
        if (e.date.size() >= 7 && e.date.substr(0, 7) == month) {
            cout << "ID: " << e.id << " | Rs " << fixed << setprecision(2)
                 << e.amount << " | " << e.category << " | "
                 << e.date << " | " << e.description << '\n';
            total += e.amount;
            count++;
        }
    }

    cout << "\nExpenses in " << month << ": " << count << '\n';
    cout << "Monthly total: Rs " << fixed << setprecision(2) << total << '\n';
}

void updateExpense(vector<Expense>& expenses) {
    printHeading("UPDATE EXPENSE");

    if (expenses.empty()) {
        cout << "No expenses available to update.\n";
        return;
    }

    int id = readInt("Enter Expense ID to update: ");
    for (Expense& e : expenses) {
        if (e.id == id) {
            cout << "Leave a field blank to keep its current value.\n";

            string amountText = readText("New amount (current Rs " +
                to_string(e.amount) + "): ");
            if (!amountText.empty()) {
                stringstream ss(amountText);
                double newAmount;
                char extra;
                if ((ss >> newAmount) && !(ss >> extra) && newAmount > 0)
                    e.amount = newAmount;
                else
                    cout << "Invalid amount; keeping the old amount.\n";
            }

            string category = readText("New category (current " + e.category + "): ");
            string date = readText("New date (current " + e.date + "): ");
            string description = readText("New description (current " + e.description + "): ");

            if (!category.empty()) e.category = category;
            if (!date.empty()) e.date = date;
            if (!description.empty()) e.description = description;

            if (saveExpenses(expenses))
                cout << "Expense updated successfully.\n";
            return;
        }
    }
    cout << "No expense found with ID " << id << ".\n";
}

void deleteExpense(vector<Expense>& expenses) {
    printHeading("DELETE EXPENSE");

    if (expenses.empty()) {
        cout << "No expenses available to delete.\n";
        return;
    }

    int id = readInt("Enter Expense ID to delete: ");
    auto it = find_if(expenses.begin(), expenses.end(),
        [&](const Expense& e) { return e.id == id; });

    if (it == expenses.end()) {
        cout << "No expense found with ID " << id << ".\n";
        return;
    }

    string confirm = readText("Are you sure you want to delete it? (Y/N): ");
    if (confirm == "Y" || confirm == "y") {
        expenses.erase(it);
        if (saveExpenses(expenses))
            cout << "Expense deleted successfully.\n";
    } else {
        cout << "Delete cancelled.\n";
    }
}

void showMenu() {
    printHeading("PERSONAL EXPENSE TRACKER");
    cout << "1. Add New Expense\n";
    cout << "2. View All Expenses\n";
    cout << "3. Search Expense\n";
    cout << "4. Category-wise Expenses\n";
    cout << "5. Total Expenses\n";
    cout << "6. Monthly Summary\n";
    cout << "7. Update Expense\n";
    cout << "8. Delete Expense\n";
    cout << "9. Exit\n";
    cout << "------------------------------------------------------------\n";
}

int main() {
    vector<Expense> expenses = loadExpenses();
    int choice;

    do {
        showMenu();
        choice = readInt("Enter your choice (1-9): ");

        switch (choice) {
            case 1: addExpense(expenses); break;
            case 2: viewExpenses(expenses); break;
            case 3: searchExpense(expenses); break;
            case 4: categoryWiseExpenses(expenses); break;
            case 5: totalExpenses(expenses); break;
            case 6: monthlySummary(expenses); break;
            case 7: updateExpense(expenses); break;
            case 8: deleteExpense(expenses); break;
            case 9: cout << "\nThank you for using Personal Expense Tracker!\n"; break;
            default: cout << "Invalid choice. Please select from 1 to 9.\n";
        }

        if (choice != 9) {
            cout << "\nPress Enter to return to the main menu...";
            string pause;
            getline(cin, pause);
        }

    } while (choice != 9);

    return 0;
}
