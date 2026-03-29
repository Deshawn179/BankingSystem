#ifndef TELLER_H
#define TELLER_H

#include <string>
#include <iostream>
#include <iomanip>
#include "SecurityManager.h"
#include "Exceptions.h"

using namespace std;

class Teller {
private:
    string tellerID;              // e.g., T001, T002
    string fullName;
    string passwordHash;          // Encrypted password
    string passwordPlain;         // CTO/admin display and management
    string branchCode;
    bool isLocked;
    int failedLoginAttempts;
    string lastLogin;
    string joinDate;
    bool isActive;

public:
    // Constructor
    Teller() 
                : tellerID(""), fullName(""), passwordHash(""), passwordPlain(""), branchCode(""),
          isLocked(false), failedLoginAttempts(0), lastLogin(""),
          joinDate(""), isActive(true) {}

    // Parameterized Constructor
    Teller(const string& id, const string& name, const string& password,
           const string& branch)
        : tellerID(id), fullName(name), 
                    passwordHash(SecurityManager::encryptPassword(password)),
                    passwordPlain(password),
          branchCode(branch), isLocked(false), failedLoginAttempts(0),
          lastLogin("Never"), joinDate(SecurityManager::getCurrentTimestamp()),
          isActive(true) {}

    // ==================== GETTERS ====================
    string getTellerID() const { return tellerID; }
    string getFullName() const { return fullName; }
    string getBranchCode() const { return branchCode; }

    // ==================== SETTERS (CTO admin use) ====================
    void setTellerID(const string& newID) { tellerID = newID; }
    void setFullName(const string& newName) { fullName = newName; }
    void setBranchCode(const string& newBranch) { branchCode = newBranch; }
    string getPasswordPlain() const { return passwordPlain; }
    bool getIsLocked() const { return isLocked; }
    int getFailedAttempts() const { return failedLoginAttempts; }
    string getLastLogin() const { return lastLogin; }
    string getJoinDate() const { return joinDate; }
    bool getIsActive() const { return isActive; }

    // ==================== AUTHENTICATION ====================
    // Verify teller password
    bool verifyPassword(const string& inputPassword) {
        if (isLocked) {
            if (!isActive) {
                throw AccountLockedException("This teller account has been locked by the CTO. Please see your branch manager.");
            }
            throw AccountLockedException();
        }

        if (!SecurityManager::verifyPassword(passwordHash, inputPassword)) {
            failedLoginAttempts++;
            if (failedLoginAttempts >= 3) {
                isLocked = true;
                throw AccountLockedException();
            }
            throw InvalidPasswordException();
        }

        // Success: reset attempts and update last login
        failedLoginAttempts = 0;
        lastLogin = SecurityManager::getCurrentTimestamp();
        return true;
    }

    // Change password (requires old password)
    void changePassword(const string& oldPassword, const string& newPassword) {
        
        if (!SecurityManager::validatePassword(newPassword)) {
            throw InvalidInputException("Password must be min 6 chars with uppercase, lowercase, and digits");
        }

        verifyPassword(oldPassword);  // Throws if invalid
        passwordHash = SecurityManager::encryptPassword(newPassword);
        passwordPlain = newPassword;
    }

    // CTO/admin password set (no old password required)
    void setPasswordByAdmin(const string& newPassword) {
        if (!SecurityManager::validatePassword(newPassword)) {
            throw InvalidInputException("Password must be min 6 chars with uppercase, lowercase, and digits");
        }

        passwordHash = SecurityManager::encryptPassword(newPassword);
        passwordPlain = newPassword;
        failedLoginAttempts = 0;
        isLocked = false;
    }

    // ==================== ACCOUNT MANAGEMENT ====================
    void restoreFromPersistence(const string& plainPassword,
                                const string& storedLastLogin,
                                const string& storedJoinDate,
                                bool locked,
                                bool active,
                                int failedAttempts = 0) {
        passwordPlain = plainPassword;
        passwordHash = SecurityManager::encryptPassword(plainPassword);
        lastLogin = storedLastLogin;
        joinDate = storedJoinDate;
        isLocked = locked;
        isActive = active;
        failedLoginAttempts = failedAttempts;
    }

    void lockAccount() {
        isLocked = true;
    }

    void unlockAccount() {
        isLocked = false;
        failedLoginAttempts = 0;
    }

    void deactivateAccount() {
        isActive = false;
    }

    void activateAccount() {
        isActive = true;
        isLocked = false;
        failedLoginAttempts = 0;
    }

    // ==================== DISPLAY METHODS ====================
    void displayTellerInfo() const {
        cout << "\n========== TELLER INFORMATION ==========\n";
        cout << "Teller ID: " << tellerID << endl;
        cout << "Name: " << fullName << endl;
        cout << "Branch: " << branchCode << endl;
        cout << "Status: " << (isActive ? "ACTIVE" : "INACTIVE") << endl;
        cout << "Account Status: " << (isLocked ? "LOCKED" : "UNLOCKED") << endl;
        cout << "Join Date: " << joinDate << endl;
        cout << "Last Login: " << lastLogin << endl;
        cout << "Failed Attempts: " << failedLoginAttempts << " / 3" << endl;
        cout << "======================================\n";
    }

    // Get teller summary
    string getSummary() const {
        return "ID: " + tellerID + " | Name: " + fullName + " | Branch: " + branchCode +
               " | Status: " + (isActive ? "ACTIVE" : "INACTIVE") +
               " | Locked: " + (isLocked ? "YES" : "NO");
    }

    // ==================== VALIDATION ====================
    bool isValid() const {
        return (!tellerID.empty() && !fullName.empty() && !branchCode.empty() && isActive && !isLocked);
    }

    // Check if teller belongs to branch
    bool isBelongsToBranch(const string& branch) const {
        return (branchCode == branch);
    }
};

#endif // TELLER_H
