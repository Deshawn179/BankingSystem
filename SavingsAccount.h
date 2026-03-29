#ifndef SAVINGS_ACCOUNT_H
#define SAVINGS_ACCOUNT_H

#include "Account.h"

class SavingsAccount : public Account {
private:
    static const double INTEREST_RATE;      // 5% p.a.
    static const double MINIMUM_BALANCE;    // R500
    static const double WITHDRAWAL_LIMIT;   // R5000 per transaction

public:
    SavingsAccount() : Account() {
        accountType = "Savings";
    }

    SavingsAccount(const string& accNum, const string& fname, const string& sname,
                   const string& saID, const string& dob, const string& mail,
                   const string& contact, const string& address, const string& pin,
                   const string& branch, double initialBalance)
        : Account(accNum, fname, sname, saID, dob, mail, contact, address, 
                  pin, "Savings", branch, initialBalance) {}

    // Override: Get minimum balance
    virtual double getMinimumBalance() const override {
        return MINIMUM_BALANCE;
    }

    // Override: Calculate monthly interest
    virtual double calculateInterest() const override {
        return (balance * INTEREST_RATE) / 12;
    }

    // Override: Apply interest
    virtual void applyInterest() override {
        double monthlyInterest = calculateInterest();
        double balanceBefore = balance;
        balance += monthlyInterest;

        // Create transaction
        Transaction trans(accountNumber, "Interest Credit", monthlyInterest, 
                         balanceBefore, balance);
        transactionHistory.push_back(trans);
        lastTransaction = SecurityManager::getCurrentTimestamp();
    }

    // Override: Withdraw with limit check
    virtual void withdraw(double amount, const string& pin) override {
        // Check withdrawal limit
        if (amount > WITHDRAWAL_LIMIT) {
            throw TransactionLimitException(WITHDRAWAL_LIMIT, amount);
        }

        // Call parent withdraw
        Account::withdraw(amount, pin);
    }

    // Override: Display account details
    virtual void displayAccountDetails() const override {
        cout << "\n========== SAVINGS ACCOUNT DETAILS ==========\n";
        cout << "Account Number: " << accountNumber << endl;
        cout << "Name: " << getFullName() << endl;
        cout << "SA ID: " << saIDNumber << endl;
        cout << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        cout << "Minimum Balance: R" << fixed << setprecision(2) << MINIMUM_BALANCE << endl;
        cout << "Interest Rate: " << fixed << setprecision(2) << (INTEREST_RATE * 100) << "% p.a." << endl;
        cout << "Max Withdrawal per Transaction: R" << fixed << setprecision(2) << WITHDRAWAL_LIMIT << endl;
        cout << "Monthly Interest (Est.): R" << fixed << setprecision(2) << calculateInterest() << endl;
        cout << "Created: " << createdDate << endl;
        cout << "Status: " << (isLocked ? "LOCKED" : "ACTIVE") << endl;
        cout << "===========================================\n";
    }

    // Override: Get account statement
    virtual string getAccountStatement() const override {
        ostringstream oss;
        oss << "\n========== SAVINGS ACCOUNT STATEMENT ==========\n";
        oss << "Account Number: " << accountNumber << endl;
        oss << "Account Holder: " << getFullName() << endl;
        oss << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        oss << "Interest Rate: " << fixed << setprecision(2) << (INTEREST_RATE * 100) << "% p.a." << endl;
        oss << "Minimum Balance: R" << fixed << setprecision(2) << MINIMUM_BALANCE << endl;
        oss << "Max Withdrawal Limit: R" << fixed << setprecision(2) << WITHDRAWAL_LIMIT << endl;
        oss << "Est. Monthly Interest: R" << fixed << setprecision(2) << calculateInterest() << endl;
        oss << "Last Transaction: " << lastTransaction << endl;
        oss << "Status: " << (isLocked ? "LOCKED" : "ACTIVE") << endl;
        oss << "==============================================\n";

        return oss.str();
    }
};

// Initialize static members
const double SavingsAccount::INTEREST_RATE = 0.05;      // 5% p.a.
const double SavingsAccount::MINIMUM_BALANCE = 500.0;
const double SavingsAccount::WITHDRAWAL_LIMIT = 5000.0;

#endif // SAVINGS_ACCOUNT_H
