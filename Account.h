#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <string>
#include <vector>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <ctime>
#include "SecurityManager.h"
#include "Transaction.h"
#include "Exceptions.h"

using namespace std;

class Account {
protected:
    // Kept identity, profile, security, and ledger state together in this base model.
    string accountNumber;
    string firstName;
    string surname;
    string saIDNumber;
    string dateOfBirth;
    string email;
    string contactNumber;
    string physicalAddress;
    double balance;
    string pinHash;              // Encrypted PIN
    string accountType;
    string branchCode;
    string createdDate;
    string lastTransaction;
    bool isLocked;
    int failedAttempts;
    long long lockUntilEpoch;
    vector<Transaction> transactionHistory;

public:
    // Constructor
    Account() 
        : accountNumber(""), firstName(""), surname(""), saIDNumber(""),
          dateOfBirth(""), email(""), contactNumber(""), physicalAddress(""),
          balance(0.0), pinHash(""), accountType(""), branchCode(""),
          createdDate(""), lastTransaction(""), isLocked(false), failedAttempts(0),
          lockUntilEpoch(0) {}

    // Parameterized Constructor
    Account(const string& accNum, const string& fname, const string& sname,
            const string& saID, const string& dob, const string& mail,
            const string& contact, const string& address, const string& pin,
            const string& type, const string& branch, double initialBalance)
        : accountNumber(accNum), firstName(fname), surname(sname),
          saIDNumber(saID), dateOfBirth(dob), email(mail),
          contactNumber(contact), physicalAddress(address),
          pinHash(SecurityManager::hashPIN(pin)), accountType(type),
          branchCode(branch), balance(initialBalance),
          createdDate(SecurityManager::getCurrentTimestamp()),
          lastTransaction("None"), isLocked(false), failedAttempts(0), lockUntilEpoch(0) {}

    // Virtual Destructor
    virtual ~Account() {}

    // ==================== GETTERS ====================
    string getAccountNumber() const { return accountNumber; }
    string getFirstName() const { return firstName; }
    string getSurname() const { return surname; }
    string getFullName() const { return firstName + " " + surname; }
    string getSAIDNumber() const { return saIDNumber; }
    string getDateOfBirth() const { return dateOfBirth; }
    string getEmail() const { return email; }
    string getContactNumber() const { return contactNumber; }
    string getPhysicalAddress() const { return physicalAddress; }
    double getBalance() const { return balance; }
    string getAccountType() const { return accountType; }
    string getBranchCode() const { return branchCode; }
    string getCreatedDate() const { return createdDate; }
    string getLastTransaction() const { return lastTransaction; }
    string getPINHash() const { return pinHash; }
    bool getIsLocked() const { return isLocked; }
    int getFailedAttempts() const { return failedAttempts; }
    long long getLockUntilEpoch() const { return lockUntilEpoch; }
    vector<Transaction>& getTransactionHistory() { return transactionHistory; }

    // ==================== SETTERS ====================
    void setEmail(const string& mail) { email = mail; }
    void setContactNumber(const string& contact) { contactNumber = contact; }
    void setPhysicalAddress(const string& address) { physicalAddress = address; }

    // Restore persisted security state (used when loading from CSV).
    void restorePersistedSecurity(const string& storedPinHash,
                                  const string& storedCreatedDate = "",
                                  const string& storedLastTransaction = "",
                                  bool storedIsLocked = false,
                                  int storedFailedAttempts = 0,
                                  long long storedLockUntilEpoch = 0) {
        // Restored security fields to preserve behavior after restart.
        if (!storedPinHash.empty()) {
            pinHash = storedPinHash;
        }
        if (!storedCreatedDate.empty()) {
            createdDate = storedCreatedDate;
        }
        if (!storedLastTransaction.empty()) {
            lastTransaction = storedLastTransaction;
        }
        isLocked = storedIsLocked;
        failedAttempts = storedFailedAttempts;
        lockUntilEpoch = storedLockUntilEpoch;
    }

    // ==================== PIN OPERATIONS ====================
    // Verify PIN
    bool verifyPIN(const string& inputPin) {
        // Used epoch time to enforce temporary lock windows consistently.
        const long long nowEpoch = static_cast<long long>(time(nullptr));

        if (isLocked) {
            if (lockUntilEpoch > 0 && nowEpoch >= lockUntilEpoch) {
                // Temporary lock has expired; auto-unlock and continue verification.
                isLocked = false;
                failedAttempts = 0;
                lockUntilEpoch = 0;
            } else {
                // Returned the assignment-required customer recovery guidance.
                throw AccountLockedException(
                    "Your account is temporarily locked. Please see a teller to reset, or use ATM, mobile app, or online banking once lockout expires."
                );
            }
        }

        // Legacy-import recovery: if no persisted hash exists,
        // bind the first valid PIN entered and continue.
        if (pinHash.empty()) {
            // Bound first valid PIN for legacy records.
            if (!SecurityManager::validatePIN(inputPin)) {
                throw InvalidPINException();
            }
            pinHash = SecurityManager::hashPIN(inputPin);
            failedAttempts = 0;
            lockUntilEpoch = 0;
            return true;
        }

        if (!SecurityManager::verifyPIN(inputPin, pinHash)) {
            failedAttempts++;
            
            if (failedAttempts >= 3) {
                isLocked = true;
                // Applied a temporary 5-minute lockout after three failed attempts.
                lockUntilEpoch = nowEpoch + 300; // 5-minute temporary lockout
                throw AccountLockedException(
                    "Your account is temporarily locked. Please see a teller to reset, or use ATM, mobile app, or online banking once lockout expires."
                );
            }
            
            throw InvalidPINException();
        }
        
        failedAttempts = 0;  // Reset on successful verification
        lockUntilEpoch = 0;
        return true;
    }

    // Change PIN (requires current PIN verification)
    void changePIN(const string& currentPin, const string& newPin) {
        // Enforced PIN format before hashing so only valid 5-digit values are accepted.
        if (!SecurityManager::validatePIN(newPin)) {
            throw InvalidInputException("PIN must be 5 digits");
        }
        
        verifyPIN(currentPin);  // This will throw if invalid
        pinHash = SecurityManager::hashPIN(newPin);
    }

    // Teller/admin reset path (no current PIN required).
    void resetPINByTeller(const string& newPin) {
        // Used this reset path for teller/admin assisted recovery.
        if (!SecurityManager::validatePIN(newPin)) {
            throw InvalidInputException("PIN must be 5 digits");
        }

        pinHash = SecurityManager::hashPIN(newPin);
        failedAttempts = 0;
        isLocked = false;
        lockUntilEpoch = 0;
        lastTransaction = SecurityManager::getCurrentTimestamp();
    }

    // ==================== ACCOUNT OPERATIONS ====================
    // Deposit funds
    virtual void deposit(double amount, const string& pin = "") {
        // Allowed optional PIN to support teller and self-service flows.
        if (!SecurityManager::validateAmount(amount)) {
            throw InvalidInputException("Amount must be positive with max 2 decimal places");
        }

        if (!pin.empty()) {
            verifyPIN(pin);
        }

        double balanceBefore = balance;
        balance += amount;

        // Create transaction record
        // Appended each successful operation to account history.
        Transaction trans(accountNumber, "Deposit", amount, balanceBefore, balance);
        transactionHistory.push_back(trans);
        lastTransaction = SecurityManager::getCurrentTimestamp();
    }

    // Withdraw funds
    virtual void withdraw(double amount, const string& pin) {
        // Always verified PIN for withdrawals to protect high-risk operations.
        if (!SecurityManager::validateAmount(amount)) {
            throw InvalidInputException("Amount must be positive with max 2 decimal places");
        }

        verifyPIN(pin);

        double minBalance = getMinimumBalance();
        if ((balance - amount) < minBalance) {
            throw MinimumBalanceException(minBalance, balance - amount);
        }

        double balanceBefore = balance;
        balance -= amount;

        // Create transaction record
        Transaction trans(accountNumber, "Withdrawal", amount, balanceBefore, balance);
        transactionHistory.push_back(trans);
        lastTransaction = SecurityManager::getCurrentTimestamp();
    }

    // Transfer funds (to another account)
    void transfer(Account& destination, double amount, const string& pin) {
        // Implemented transfer as debit source plus credit destination.
        if (!SecurityManager::validateAmount(amount)) {
            throw InvalidInputException("Amount must be positive with max 2 decimal places");
        }

        // Withdraw from this account
        double balanceBefore = balance;
        withdraw(amount, pin);

        // Deposit to destination account
        destination.balance += amount;

        // Update transaction records with destination
        transactionHistory.back().setDestinationAccount(destination.getAccountNumber());
        
        Transaction destTrans(destination.getAccountNumber(), "Transfer Received", amount, 
                             destination.balance - amount, destination.balance, accountNumber);
        destination.transactionHistory.push_back(destTrans);
        destination.lastTransaction = SecurityManager::getCurrentTimestamp();
    }

    // ==================== ABSTRACT/VIRTUAL METHODS ====================
    // Calculate interest (to be implemented in derived classes)
    virtual double calculateInterest() const = 0;

    // Apply interest (to be implemented in derived classes)
    virtual void applyInterest() = 0;

    // Get minimum balance (to be implemented in derived classes)
    virtual double getMinimumBalance() const = 0;

    // Get account statement
    virtual string getAccountStatement() const {
        ostringstream oss;
        oss << "\n========== ACCOUNT STATEMENT ==========\n";
        oss << "Account Number: " << accountNumber << endl;
        oss << "Account Holder: " << getFullName() << endl;
        oss << "Account Type: " << accountType << endl;
        oss << "Branch Code: " << branchCode << endl;
        oss << "Current Balance: R" << fixed << setprecision(2) << balance << endl;
        oss << "Created Date: " << createdDate << endl;
        oss << "Last Transaction: " << lastTransaction << endl;
        oss << "Status: " << (isLocked ? "LOCKED" : "ACTIVE") << endl;
        oss << "========================================\n";

        return oss.str();
    }

    // ==================== DISPLAY METHODS ====================
    virtual void displayAccountDetails() const {
        cout << "\n========== ACCOUNT DETAILS ==========\n";
        cout << "Account Number: " << accountNumber << endl;
        cout << "Name: " << getFullName() << endl;
        cout << "SA ID: " << saIDNumber << endl;
        cout << "Date of Birth: " << dateOfBirth << endl;
        cout << "Email: " << email << endl;
        cout << "Contact: " << contactNumber << endl;
        cout << "Address: " << physicalAddress << endl;
        cout << "Account Type: " << accountType << endl;
        cout << "Branch: " << branchCode << endl;
        cout << "Balance: R" << fixed << setprecision(2) << balance << endl;
        cout << "Minimum Balance: R" << fixed << setprecision(2) << getMinimumBalance() << endl;
        cout << "Created: " << createdDate << endl;
        cout << "Status: " << (isLocked ? "LOCKED" : "ACTIVE") << endl;
        cout << "====================================\n";
    }

    // Display recent transactions
    void displayTransactions(int count = 5) const {
        cout << "\n========== RECENT TRANSACTIONS ==========\n";
        
        int start = max(0, (int)transactionHistory.size() - count);
        
        if (transactionHistory.empty()) {
            cout << "No transactions yet.\n";
        } else {
            for (size_t i = start; i < transactionHistory.size(); i++) {
                cout << "[" << (i + 1) << "] " << transactionHistory[i].getDetails() << endl;
            }
        }
        
        cout << "=========================================\n";
    }

    // Lock account
    void lockAccount() {
        isLocked = true;
    }

    // Unlock account (admin function)
    void unlockAccount() {
        isLocked = false;
        failedAttempts = 0;
        lockUntilEpoch = 0;
    }

    // Check if account is locked
    bool isAccountLocked() const {
        return isLocked;
    }
};

#endif // ACCOUNT_H
