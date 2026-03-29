#ifndef CHEQING_ACCOUNT_H
#define CHEQING_ACCOUNT_H

#include "Account.h"

class ChequingAccount : public Account {
private:
    static const double INTEREST_RATE;      // 0% (No interest)
    static const double MINIMUM_BALANCE;    // R100

public:
    ChequingAccount() : Account() {
        accountType = "Cheque";
    }

    ChequingAccount(const string& accNum, const string& fname, const string& sname,
                    const string& saID, const string& dob, const string& mail,
                    const string& contact, const string& address, const string& pin,
                    const string& branch, double initialBalance)
        : Account(accNum, fname, sname, saID, dob, mail, contact, address,
                  pin, "Cheque", branch, initialBalance) {}

    // Override: Get minimum balance
    virtual double getMinimumBalance() const override {
        return MINIMUM_BALANCE;
    }

    // Override: Calculate interest (always 0)
    virtual double calculateInterest() const override {
        return 0.0;  // No interest on Cheque accounts
    }

    // Override: Apply interest (no-op for cheque accounts)
    virtual void applyInterest() override {
        // Cheque accounts don't earn interest
        // Could log this or do nothing
    }

    // Override: Display account details
    virtual void displayAccountDetails() const override {
        cout << "\n========== CHEQUE ACCOUNT DETAILS ==========\n";
        cout << "Account Number: " << accountNumber << endl;
        cout << "Name: " << getFullName() << endl;
        cout << "SA ID: " << saIDNumber << endl;
        cout << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        cout << "Minimum Balance: R" << fixed << setprecision(2) << MINIMUM_BALANCE << endl;
        cout << "Interest Rate: No Interest (0%)" << endl;
        cout << "Withdrawal Limit: Unlimited per transaction" << endl;
        cout << "Created: " << createdDate << endl;
        cout << "Status: " << (isLocked ? "LOCKED" : "ACTIVE") << endl;
        cout << "==========================================\n";
    }

    // Override: Get account statement
    virtual string getAccountStatement() const override {
        ostringstream oss;
        oss << "\n========== CHEQUE ACCOUNT STATEMENT ==========\n";
        oss << "Account Number: " << accountNumber << endl;
        oss << "Account Holder: " << getFullName() << endl;
        oss << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        oss << "Interest Rate: No Interest (0%)" << endl;
        oss << "Minimum Balance: R" << fixed << setprecision(2) << MINIMUM_BALANCE << endl;
        oss << "Withdrawal Limit: Unlimited per transaction" << endl;
        oss << "Last Transaction: " << lastTransaction << endl;
        oss << "Status: " << (isLocked ? "LOCKED" : "ACTIVE") << endl;
        oss << "=============================================\n";

        return oss.str();
    }
};

// Initialize static members
const double ChequingAccount::INTEREST_RATE = 0.0;      // 0% (No interest)
const double ChequingAccount::MINIMUM_BALANCE = 100.0;

#endif // CHEQING_ACCOUNT_H
