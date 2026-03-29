#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <string>
#include <iostream>
#include "SecurityManager.h"

using namespace std;

class Transaction {
private:
    string transactionID;
    string accountNumber;
    string transactionType;      // Deposit, Withdrawal, Transfer, Interest Credit
    double amount;
    string timestamp;
    double balanceBefore;
    double balanceAfter;
    string destinationAccount;   // For transfers
    string status;               // Success, Failed
    string remarks;

public:
    // Constructor
    Transaction() 
        : transactionID(""), accountNumber(""), transactionType(""), amount(0),
          timestamp(""), balanceBefore(0), balanceAfter(0), destinationAccount("N/A"),
          status("Pending"), remarks("") {}

    Transaction(const string& accNum, const string& type, double amt, 
                double balBefore, double balAfter, const string& destAcc = "N/A")
        : accountNumber(accNum), transactionType(type), amount(amt),
          timestamp(SecurityManager::getCurrentTimestamp()),
          balanceBefore(balBefore), balanceAfter(balAfter),
          destinationAccount(destAcc), status("Success"), remarks("") {
        
        transactionID = SecurityManager::generateTransactionID();
    }

    // Getters
    string getTransactionID() const { return transactionID; }
    string getAccountNumber() const { return accountNumber; }
    string getTransactionType() const { return transactionType; }
    double getAmount() const { return amount; }
    string getTimestamp() const { return timestamp; }
    double getBalanceBefore() const { return balanceBefore; }
    double getBalanceAfter() const { return balanceAfter; }
    string getDestinationAccount() const { return destinationAccount; }
    string getStatus() const { return status; }
    string getRemarks() const { return remarks; }

    // Setters
    void setStatus(const string& stat) { status = stat; }
    void setRemarks(const string& rem) { remarks = rem; }
    void setDestinationAccount(const string& dest) { destinationAccount = dest; }
    void setTransactionID(const string& id) { transactionID = id; }
    void setTimestamp(const string& ts) { timestamp = ts; }

    void restoreFromPersistence(const string& id,
                                const string& ts,
                                const string& stat,
                                const string& rem) {
        transactionID = id;
        timestamp = ts;
        status = stat;
        remarks = rem;
    }

    // Get transaction details as formatted string
    string getDetails() const {
        return "ID: " + transactionID + " | Account: " + accountNumber + 
               " | Type: " + transactionType + " | Amount: R" + to_string(amount) +
               " | Timestamp: " + timestamp + " | Status: " + status;
    }

    // Display transaction in formatted manner
    void display() const {
        cout << "\n--- Transaction Details ---\n";
        cout << "Transaction ID: " << transactionID << endl;
        cout << "Account Number: " << accountNumber << endl;
        cout << "Type: " << transactionType << endl;
        cout << "Amount: R" << fixed << amount << endl;
        cout << "Timestamp: " << timestamp << endl;
        cout << "Balance Before: R" << fixed << balanceBefore << endl;
        cout << "Balance After: R" << fixed << balanceAfter << endl;
        
        if (destinationAccount != "N/A") {
            cout << "Destination Account: " << destinationAccount << endl;
        }
        
        cout << "Status: " << status << endl;
        if (!remarks.empty()) {
            cout << "Remarks: " << remarks << endl;
        }
    }
};

#endif // TRANSACTION_H
