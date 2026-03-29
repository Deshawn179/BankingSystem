#ifndef STUDENT_ACCOUNT_H
#define STUDENT_ACCOUNT_H

#include "Account.h"
#include <ctime>

class StudentAccount : public Account {
private:
    static const double INTEREST_RATE;      // 2% p.a.
    static const double MINIMUM_BALANCE;    // R50
    static const int MAX_AGE;               // Account closes at 25

public:
    StudentAccount() : Account() {
        accountType = "Student";
    }

    StudentAccount(const string& accNum, const string& fname, const string& sname,
                   const string& saID, const string& dob, const string& mail,
                   const string& contact, const string& address, const string& pin,
                   const string& branch, double initialBalance)
        : Account(accNum, fname, sname, saID, dob, mail, contact, address,
                  pin, "Student", branch, initialBalance) {}

    // Override: Get minimum balance
    virtual double getMinimumBalance() const override {
        return MINIMUM_BALANCE;
    }

    // Calculate age from date of birth
    int calculateAge() const {
        // Parse DOB (format: DD/MM/YYYY)
        int day, month, year;
        sscanf(dateOfBirth.c_str(), "%d/%d/%d", &day, &month, &year);

        time_t now = time(0);
        tm* timeinfo = localtime(&now);
        
        int currentYear = 1900 + timeinfo->tm_year;
        int currentMonth = timeinfo->tm_mon + 1;
        int currentDay = timeinfo->tm_mday;

        int age = currentYear - year;
        if (currentMonth < month || (currentMonth == month && currentDay < day)) {
            age--;
        }

        return age;
    }

    // Check if account is still eligible (age < 25)
    bool isStillEligible() const {
        return (calculateAge() < MAX_AGE);
    }

    // Override: Calculate interest
    virtual double calculateInterest() const override {
        if (!isStillEligible()) {
            return 0.0;  // No interest for accounts over age limit
        }
        return (balance * INTEREST_RATE) / 12;
    }

    // Override: Apply interest
    virtual void applyInterest() override {
        if (!isStillEligible()) {
            // Account should be closed
            isLocked = true;
            return;
        }

        double monthlyInterest = calculateInterest();
        double balanceBefore = balance;
        balance += monthlyInterest;

        Transaction trans(accountNumber, "Interest Credit", monthlyInterest,
                         balanceBefore, balance);
        transactionHistory.push_back(trans);
        lastTransaction = SecurityManager::getCurrentTimestamp();
    }

    // Override: Check if account should be closed
    void checkAccountEligibility() {
        if (!isStillEligible()) {
            isLocked = true;
            
            // Create closure transaction record
            Transaction closureTrans(accountNumber, "Account Closed - Age Limit Reached",
                                    0.0, balance, balance);
            closureTrans.setStatus("Closed");
            transactionHistory.push_back(closureTrans);
        }
    }

    // Override: Display account details
    virtual void displayAccountDetails() const override {
        cout << "\n========== STUDENT ACCOUNT DETAILS ==========\n";
        cout << "Account Number: " << accountNumber << endl;
        cout << "Name: " << getFullName() << endl;
        cout << "SA ID: " << saIDNumber << endl;
        cout << "Date of Birth: " << dateOfBirth << endl;
        cout << "Current Age: " << calculateAge() << " years" << endl;
        cout << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        cout << "Minimum Balance: R" << fixed << setprecision(2) << MINIMUM_BALANCE << endl;
        cout << "Interest Rate: " << fixed << setprecision(2) << (INTEREST_RATE * 100) << "% p.a." << endl;
        cout << "Max Student Age: " << MAX_AGE << " years" << endl;
        cout << "Monthly Interest (Est.): R" << fixed << setprecision(2) << calculateInterest() << endl;
        cout << "Status: " << (isStillEligible() ? "ACTIVE" : "CLOSED - AGE LIMIT EXCEEDED") << endl;
        cout << "Created: " << createdDate << endl;
        cout << "============================================\n";
    }

    // Override: Get account statement
    virtual string getAccountStatement() const override {
        ostringstream oss;
        oss << "\n========== STUDENT ACCOUNT STATEMENT ==========\n";
        oss << "Account Number: " << accountNumber << endl;
        oss << "Account Holder: " << getFullName() << endl;
        oss << "Age: " << calculateAge() << " years" << endl;
        oss << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        oss << "Interest Rate: " << fixed << setprecision(2) << (INTEREST_RATE * 100) << "% p.a." << endl;
        oss << "Minimum Balance: R" << fixed << setprecision(2) << MINIMUM_BALANCE << endl;
        oss << "Est. Monthly Interest: R" << fixed << setprecision(2) << calculateInterest() << endl;
        oss << "Account Valid Until Age: " << MAX_AGE << endl;
        oss << "Status: " << (isStillEligible() ? "ACTIVE" : "CLOSED") << endl;
        oss << "Last Transaction: " << lastTransaction << endl;
        oss << "==============================================\n";

        return oss.str();
    }
};

// Initialize static members
const double StudentAccount::INTEREST_RATE = 0.02;      // 2% p.a.
const double StudentAccount::MINIMUM_BALANCE = 50.0;
const int StudentAccount::MAX_AGE = 25;

#endif // STUDENT_ACCOUNT_H
