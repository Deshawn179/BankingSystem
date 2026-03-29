#ifndef BRANCH_H
#define BRANCH_H

#include <string>
#include <iostream>
#include <iomanip>
#include <vector>

using namespace std;

class Branch {
private:
    string branchCode;           // e.g., JNB, CPT, DBN
    string branchName;           // Full name
    string location;             // Physical location
    string manager;              // Branch manager name
    string contactNumber;        // 10 digits
    string email;
    int totalAccounts;
    double totalBalance;
    int totalTransactions;
    string createdDate;
    bool isActive;

public:
    // Constructor
    Branch() 
        : branchCode(""), branchName(""), location(""), manager(""),
          contactNumber(""), email(""), totalAccounts(0), totalBalance(0.0),
          totalTransactions(0), createdDate(""), isActive(true) {}

    // Parameterized Constructor
    Branch(const string& code, const string& name, const string& loc,
           const string& mgr, const string& contact, const string& mail)
        : branchCode(code), branchName(name), location(loc), manager(mgr),
          contactNumber(contact), email(mail), totalAccounts(0),
          totalBalance(0.0), totalTransactions(0),
          createdDate(""), isActive(true) {}

    // ==================== GETTERS ====================
    string getBranchCode() const { return branchCode; }
    string getBranchName() const { return branchName; }
    string getLocation() const { return location; }
    string getManager() const { return manager; }
    string getContactNumber() const { return contactNumber; }
    string getEmail() const { return email; }
    int getTotalAccounts() const { return totalAccounts; }
    double getTotalBalance() const { return totalBalance; }
    int getTotalTransactions() const { return totalTransactions; }
    string getCreatedDate() const { return createdDate; }
    bool getIsActive() const { return isActive; }

    // ==================== SETTERS ====================
    void setBranchCode(const string& code) { branchCode = code; }
    void setBranchName(const string& name) { branchName = name; }
    void setLocation(const string& loc) { location = loc; }
    void setManager(const string& mgr) { manager = mgr; }
    void setContactNumber(const string& contact) { contactNumber = contact; }
    void setEmail(const string& mail) { email = mail; }
    void setIsActive(bool active) { isActive = active; }

    // ==================== ACCOUNT OPERATIONS ====================
    void resetStats() {
        totalAccounts = 0;
        totalBalance = 0.0;
        totalTransactions = 0;
    }

    void restoreStats(int accounts, double balance, int txCount) {
        totalAccounts = accounts;
        totalBalance = balance;
        totalTransactions = txCount;
    }

    void registerAccount(double initialBalance) {
        totalAccounts++;
        totalBalance += initialBalance;
    }

    void recordTransaction(double amount) {
        totalTransactions++;
    }

    void updateBalance(double change) {
        totalBalance += change;
    }

    void removeAccount(double balance) {
        if (totalAccounts > 0) {
            totalAccounts--;
        }
        totalBalance -= balance;
    }

    // ==================== BRANCH STATISTICS ====================
    double getAverageBalance() const {
        if (totalAccounts == 0) return 0.0;
        return totalBalance / totalAccounts;
    }

    double getAverageTransactionsPerAccount() const {
        if (totalAccounts == 0) return 0.0;
        return (double)totalTransactions / totalAccounts;
    }

    // ==================== DISPLAY METHODS ====================
    void displayBranchDetails() const {
        cout << "\n========== BRANCH DETAILS ==========\n";
        cout << "Branch Code: " << branchCode << endl;
        cout << "Branch Name: " << branchName << endl;
        cout << "Location: " << location << endl;
        cout << "Manager: " << manager << endl;
        cout << "Contact Number: " << contactNumber << endl;
        cout << "Email: " << email << endl;
        cout << "Total Accounts: " << totalAccounts << endl;
        cout << "Total Balance: R" << fixed << setprecision(2) << totalBalance << endl;
        cout << "Total Transactions: " << totalTransactions << endl;
        cout << "Average Balance per Account: R" << fixed << setprecision(2) << getAverageBalance() << endl;
        cout << "Average Transactions per Account: " << fixed << setprecision(2) << getAverageTransactionsPerAccount() << endl;
        cout << "Created: " << createdDate << endl;
        cout << "Status: " << (isActive ? "ACTIVE" : "INACTIVE") << endl;
        cout << "==================================\n";
    }

    // Get branch summary
    string getSummary() const {
        return "Code: " + branchCode + " | Name: " + branchName + " | Accounts: " + to_string(totalAccounts) +
               " | Total: R" + to_string((long long)totalBalance) + " | Transactions: " + to_string(totalTransactions);
    }

    // Get performance metrics as string
    string getPerformanceReport() const {
        ostringstream oss;
        oss << "\n========== BRANCH PERFORMANCE REPORT ==========\n";
        oss << "Branch Code: " << branchCode << endl;
        oss << "Branch Name: " << branchName << endl;
        oss << "Total Accounts: " << totalAccounts << endl;
        oss << "Total Balance: R" << fixed << setprecision(2) << totalBalance << endl;
        oss << "Total Transactions: " << totalTransactions << endl;
        oss << "Average Balance: R" << fixed << setprecision(2) << getAverageBalance() << endl;
        oss << "Average Transactions: " << fixed << setprecision(2) << getAverageTransactionsPerAccount() << endl;
        oss << "Status: " << (isActive ? "ACTIVE" : "INACTIVE") << endl;
        oss << "==============================================\n";
        return oss.str();
    }

    // Compare with another branch
    string compareBranches(const Branch& other) const {
        ostringstream oss;
        oss << "\n========== BRANCH COMPARISON ==========\n";
        oss << "Branch 1: " << branchCode << " | Branch 2: " << other.getBranchCode() << endl;
        oss << "\n--- Accounts ---\n";
        oss << branchCode << ": " << totalAccounts << " accounts" << endl;
        oss << other.getBranchCode() << ": " << other.getTotalAccounts() << " accounts" << endl;
        if (totalAccounts > other.getTotalAccounts()) {
            oss << branchCode << " has " << (totalAccounts - other.getTotalAccounts()) << " more accounts\n";
        } else if (totalAccounts < other.getTotalAccounts()) {
            oss << other.getBranchCode() << " has " << (other.getTotalAccounts() - totalAccounts) << " more accounts\n";
        } else {
            oss << "Both branches have equal accounts\n";
        }

        oss << "\n--- Total Balance ---\n";
        oss << branchCode << ": R" << fixed << setprecision(2) << totalBalance << endl;
        oss << other.getBranchCode() << ": R" << fixed << setprecision(2) << other.getTotalBalance() << endl;
        if (totalBalance > other.getTotalBalance()) {
            oss << branchCode << " has R" << fixed << setprecision(2) << (totalBalance - other.getTotalBalance()) << " more\n";
        } else if (totalBalance < other.getTotalBalance()) {
            oss << other.getBranchCode() << " has R" << fixed << setprecision(2) << (other.getTotalBalance() - totalBalance) << " more\n";
        }

        oss << "\n--- Transactions ---\n";
        oss << branchCode << ": " << totalTransactions << " transactions" << endl;
        oss << other.getBranchCode() << ": " << other.getTotalTransactions() << " transactions" << endl;

        oss << "==========================================\n";
        return oss.str();
    }

    // ==================== STATUS METHODS ====================
    void activateBranch() {
        isActive = true;
    }

    void deactivateBranch() {
        isActive = false;
    }

    bool isValid() const {
        return (!branchCode.empty() && !branchName.empty() && isActive);
    }
};

#endif // BRANCH_H
