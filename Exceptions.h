
#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <exception>
#include <string>

using namespace std;

// Base banking exception class
class BankingException : public exception {
protected:
    string message;
public:
    BankingException(const string& msg) : message(msg) {}
    virtual const char* what() const noexcept override {
        return message.c_str();
    }
};

// Password Verification Exception
class InvalidPasswordException : public BankingException {
public:
    InvalidPasswordException() : BankingException("Invalid password entered. Please try again.") {}
};

// PIN Verification Exception
class InvalidPINException : public BankingException {
public:
    InvalidPINException() : BankingException("Invalid PIN entered. Please try again.") {}
};

// Insufficient Funds Exception
class InsufficientFundsException : public BankingException {
public:
    InsufficientFundsException(double required, double available) 
        : BankingException("Insufficient funds. Required: " + to_string(required) + 
                          ", Available: " + to_string(available)) {}
};

// Account Not Found Exception
class AccountNotFoundException : public BankingException {
public:
    AccountNotFoundException(const string& accNum) 
        : BankingException("Account not found: " + accNum) {}
};

// Invalid Input Exception
class InvalidInputException : public BankingException {
public:
    InvalidInputException(const string& field) 
        : BankingException("Invalid input for field: " + field) {}
};

// Fixed Deposit Locked Exception
class FixedDepositLockedException : public BankingException {
public:
    FixedDepositLockedException() 
        : BankingException("Fixed Deposit account is locked. Cannot withdraw before maturity date.") {}

    FixedDepositLockedException(const string& maturityDate)
        : BankingException("Account is locked until " + maturityDate) {}
};

// Account Locked Exception
class AccountLockedException : public BankingException {
public:
    AccountLockedException() 
        : BankingException("Account is locked due to multiple failed login attempts.") {}

    AccountLockedException(const string& customMessage)
        : BankingException(customMessage) {}
};

// Transaction Limit Exceeded Exception
class TransactionLimitException : public BankingException {
public:
    TransactionLimitException(double limit, double attempted)
        : BankingException("Transaction amount exceeds limit. Max: " + to_string(limit) + 
                          ", Attempted: " + to_string(attempted)) {}
};

// File I/O Exception
class FileIOException : public BankingException {
public:
    FileIOException(const string& operation, const string& filename)
        : BankingException("File I/O error during " + operation + " with file: " + filename) {}
};

// Minimum Balance Violation Exception
class MinimumBalanceException : public BankingException {
public:
    MinimumBalanceException(double minRequired, double resultingBalance)
        : BankingException("Operation would violate minimum balance. Min required: " + 
                          to_string(minRequired) + ", Resulting balance: " + to_string(resultingBalance)) {}
};

#endif // EXCEPTIONS_H
