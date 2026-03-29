#ifndef FIXED_DEPOSIT_ACCOUNT_H
#define FIXED_DEPOSIT_ACCOUNT_H

#include "Account.h"
#include <ctime>

class FixedDepositAccount : public Account {
private:
    static const double INTEREST_RATE;      // 8% p.a.
    static const double MINIMUM_BALANCE;    // R1000
    static const int LOCK_PERIOD_MONTHS;    // 12 months
    static const double EARLY_WITHDRAWAL_PENALTY;  // 2%
    
    time_t maturityDate;  // Date when account matures
    bool earlyWithdrawalApproved;

public:
    FixedDepositAccount() : Account(), maturityDate(0), earlyWithdrawalApproved(false) {
        accountType = "Fixed Deposit";
    }

    FixedDepositAccount(const string& accNum, const string& fname, const string& sname,
                        const string& saID, const string& dob, const string& mail,
                        const string& contact, const string& address, const string& pin,
                        const string& branch, double initialBalance)
        : Account(accNum, fname, sname, saID, dob, mail, contact, address,
              pin, "Fixed Deposit", branch, initialBalance),
          earlyWithdrawalApproved(false) {
        
        // Calculate maturity date (12 months from now)
        maturityDate = time(0) + (365 * 24 * 60 * 60);  // Approximately 12 months
    }

    // Override: Get minimum balance
    virtual double getMinimumBalance() const override {
        return MINIMUM_BALANCE;
    }

    // Get maturity date
    time_t getMaturityDate() const {
        return maturityDate;
    }

    // Check if account is still locked (before maturity)
    bool isMaturityLocked() const {
        return time(0) < maturityDate;
    }

    // Admin/business override for approved early withdrawal.
    void setEarlyWithdrawalApproval(bool approved) {
        earlyWithdrawalApproved = approved;
    }

    string getMaturityDateString() const {
        tm* maturityInfo = localtime(&maturityDate);
        char buffer[32];
        strftime(buffer, sizeof(buffer), "%d/%m/%Y", maturityInfo);
        return string(buffer);
    }

    // Override: Calculate interest
    virtual double calculateInterest() const override {
        if (!isMaturityLocked()) {
            return 0.0;  // Interest only calculated at maturity
        }
        return (balance * INTEREST_RATE) / 12;
    }

    // Override: Apply interest (at maturity)
    virtual void applyInterest() override {
        if (isMaturityLocked()) {
            // During lock period, don't actually apply, but can calculate for display
            return;
        }

        // At maturity, apply interest
        double interest = balance * INTEREST_RATE;
        double balanceBefore = balance;
        balance += interest;

        Transaction trans(accountNumber, "Interest Credit - Maturity", interest,
                         balanceBefore, balance);
        transactionHistory.push_back(trans);
        lastTransaction = SecurityManager::getCurrentTimestamp();
    }

    // Override: Withdraw with lock and penalty checks
    virtual void withdraw(double amount, const string& pin) override {
        
        if (!SecurityManager::validateAmount(amount)) {
            throw InvalidInputException("Amount must be positive with max 2 decimal places");
        }

        verifyPIN(pin);

        if (isMaturityLocked() && !earlyWithdrawalApproved) {
            throw FixedDepositLockedException(getMaturityDateString());
        }

        if (isMaturityLocked() && earlyWithdrawalApproved) {
            // Early withdrawal penalty: 2% of requested amount (approved override)
            double penalty = amount * EARLY_WITHDRAWAL_PENALTY;
            double totalDeduction = amount + penalty;

            if ((balance - totalDeduction) < MINIMUM_BALANCE) {
                throw MinimumBalanceException(MINIMUM_BALANCE, balance - totalDeduction);
            }

            // Apply penalty
            double balanceBefore = balance;
            balance -= totalDeduction;

            Transaction trans(accountNumber, "Early Withdrawal (Penalty Applied)", 
                             totalDeduction, balanceBefore, balance);
            trans.setRemarks("Early withdrawal penalty: " + to_string(penalty));
            transactionHistory.push_back(trans);
            lastTransaction = SecurityManager::getCurrentTimestamp();

            // Reset one-time approval after use.
            earlyWithdrawalApproved = false;
        } else {
            // Normal withdrawal after maturity
            Account::withdraw(amount, pin);
        }
    }

    // Override: Prevent deposit after creation
    virtual void deposit(double amount, const string& pin = "") override {
        throw InvalidInputException("Cannot deposit into a Fixed Deposit account after creation");
    }

    // Override: Display account details
    virtual void displayAccountDetails() const override {
        cout << "\n========== FIXED DEPOSIT ACCOUNT DETAILS ==========\n";
        cout << "Account Number: " << accountNumber << endl;
        cout << "Name: " << getFullName() << endl;
        cout << "SA ID: " << saIDNumber << endl;
        cout << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        cout << "Minimum Balance: R" << fixed << setprecision(2) << MINIMUM_BALANCE << endl;
        cout << "Interest Rate: " << fixed << setprecision(2) << (INTEREST_RATE * 100) << "% p.a." << endl;
        cout << "Maturity Period: " << LOCK_PERIOD_MONTHS << " months" << endl;
        cout << "Early Withdrawal Penalty: " << fixed << setprecision(2) << (EARLY_WITHDRAWAL_PENALTY * 100) << "%" << endl;
        cout << "Status: " << (isMaturityLocked() ? "LOCKED (Cannot withdraw)" : "MATURED (Can withdraw)") << endl;
        cout << "Created: " << createdDate << endl;
        cout << "===================================================\n";
    }

    // Override: Get account statement
    virtual string getAccountStatement() const override {
        ostringstream oss;
        oss << "\n========== FIXED DEPOSIT ACCOUNT STATEMENT ==========\n";
        oss << "Account Number: " << accountNumber << endl;
        oss << "Account Holder: " << getFullName() << endl;
        oss << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        oss << "Interest Rate: " << fixed << setprecision(2) << (INTEREST_RATE * 100) << "% p.a." << endl;
        oss << "Maturity Period: " << LOCK_PERIOD_MONTHS << " months" << endl;
        oss << "Early Withdrawal Penalty: " << fixed << setprecision(2) << (EARLY_WITHDRAWAL_PENALTY * 100) << "%" << endl;
        oss << "Status: " << (isMaturityLocked() ? "LOCKED" : "MATURED") << endl;
        oss << "Last Transaction: " << lastTransaction << endl;
        oss << "=====================================================\n";

        return oss.str();
    }
};

// Initialize static members
const double FixedDepositAccount::INTEREST_RATE = 0.08;        // 8% p.a.
const double FixedDepositAccount::MINIMUM_BALANCE = 1000.0;
const int FixedDepositAccount::LOCK_PERIOD_MONTHS = 12;
const double FixedDepositAccount::EARLY_WITHDRAWAL_PENALTY = 0.02;  // 2%

#endif // FIXED_DEPOSIT_ACCOUNT_H
