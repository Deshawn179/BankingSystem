#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <fstream>
#include <string>
#include <vector>
#include <ctime>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include "Exceptions.h"
#include "SecurityManager.h"

using namespace std;

class FileManager {
private:
    // Centralized persistence paths to avoid scattered hardcoded values.
    static constexpr const char* DATA_DIR = "./data";
    static constexpr const char* CUSTOMERS_FILE = "./data/customers.dat";
    static constexpr const char* TRANSACTIONS_FILE = "./data/transactions.dat";
    static constexpr const char* TELLERS_FILE = "./data/tellers.dat";
    static constexpr const char* BRANCHES_FILE = "./data/branches.dat";
    static constexpr const char* CONFIG_FILE = "./data/system_config.txt";
    static constexpr const char* BACKUP_DIR = "./backups";

    static bool ensureDirectoryExists(const string& dirPath) {
        // Created missing folders at runtime for first-run safety.
        #ifdef _WIN32
            system(("mkdir " + dirPath).c_str());
        #else
            system(("mkdir -p " + dirPath).c_str());
        #endif
        return true;
    }

    static string getBackupFilename(const string& originalFile) {
        // Suffixed backups with a timestamp so each backup is unique and traceable.
        time_t now = time(0);
        tm* timeinfo = localtime(&now);
        char buffer[100];
        strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", timeinfo);

        size_t dotPos = originalFile.rfind('.');
        if (dotPos == string::npos) {
            return originalFile + "_backup_" + string(buffer);
        }
        return originalFile.substr(0, dotPos) + "_backup_" + string(buffer) + originalFile.substr(dotPos);
    }

    static void writeString(ofstream& out, const string& value) {
        // Stored string length first, then raw bytes, so binary reads are deterministic.
        uint32_t len = static_cast<uint32_t>(value.size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (len > 0) {
            out.write(value.data(), len);
        }
    }

    static bool readString(ifstream& in, string& value) {
        // Read the exact length I wrote, which keeps record boundaries consistent.
        uint32_t len = 0;
        in.read(reinterpret_cast<char*>(&len), sizeof(len));
        if (!in.good()) {
            return false;
        }

        value.clear();
        if (len > 0) {
            value.resize(len);
            in.read(&value[0], len);
            if (!in.good()) {
                return false;
            }
        }
        return true;
    }

    static void writeBool(ofstream& out, bool value) {
        // Normalized booleans into a fixed one-byte representation in binary files.
        uint8_t b = value ? 1 : 0;
        out.write(reinterpret_cast<const char*>(&b), sizeof(b));
    }

    static bool readBool(ifstream& in, bool& value) {
        uint8_t b = 0;
        in.read(reinterpret_cast<char*>(&b), sizeof(b));
        if (!in.good()) {
            return false;
        }
        value = (b != 0);
        return true;
    }

    template<typename T>
    static void writePod(ofstream& out, const T& value) {
        // Used this helper for fixed-size primitive values (ints, doubles, etc.).
        out.write(reinterpret_cast<const char*>(&value), sizeof(T));
    }

    template<typename T>
    static bool readPod(ifstream& in, T& value) {
        in.read(reinterpret_cast<char*>(&value), sizeof(T));
        return in.good();
    }

    static void writeHeader(ofstream& out, const string& magic) {
        // Wrote a magic marker + version so I can validate file format safely.
        const uint32_t version = 1;
        out.write(magic.data(), static_cast<streamsize>(magic.size()));
        writePod(out, version);
    }

    static bool readAndValidateHeader(ifstream& in, const string& magic) {
        // Verified file identity before loading records.
        string found(magic.size(), '\0');
        in.read(&found[0], static_cast<streamsize>(magic.size()));
        if (!in.good() || found != magic) {
            return false;
        }

        uint32_t version = 0;
        if (!readPod(in, version)) {
            return false;
        }
        return (version == 1);
    }

public:
    // Used dedicated record structs so binary save/load stays explicit and maintainable.
    struct CustomerRecord {
        string accountNumber;
        string firstName;
        string surname;
        string saID;
        string dob;
        string email;
        string contact;
        string address;
        string accountType;
        string branch;
        double balance = 0.0;
        string createdDate;
        string lastTransaction;
        string pinHash;
        bool isLocked = false;
        int failedAttempts = 0;
        int64_t lockUntilEpoch = 0;
    };

    struct TransactionRecord {
        string transactionID;
        string accountNumber;
        string transactionType;
        double amount = 0.0;
        string timestamp;
        double balanceBefore = 0.0;
        double balanceAfter = 0.0;
        string destinationAccount;
        string status;
        string remarks;
    };

    struct TellerRecord {
        string tellerID;
        string fullName;
        string branchCode;
        string passwordPlain;
        string lastLogin;
        string joinDate;
        bool isLocked = false;
        bool isActive = true;
        int failedAttempts = 0;
    };

    struct BranchRecord {
        string branchCode;
        string branchName;
        string location;
        string manager;
        string contactNumber;
        string email;
        int totalAccounts = 0;
        double totalBalance = 0.0;
        int totalTransactions = 0;
        bool isActive = true;
    };

    static string getCustomersFilePath() { return string(CUSTOMERS_FILE); }
    static string getTransactionsFilePath() { return string(TRANSACTIONS_FILE); }
    static string getTellersFilePath() { return string(TELLERS_FILE); }
    static string getBranchesFilePath() { return string(BRANCHES_FILE); }

    static bool fileExists(const string& filename) {
        ifstream file(filename);
        return file.good();
    }

    static bool createBackup(const string& originalFile) {
        try {
            // Skipped backup creation if source file does not exist yet.
            if (!fileExists(originalFile)) {
                return false;
            }

            ensureDirectoryExists(BACKUP_DIR);
            string backupFile = string(BACKUP_DIR) + "/" + getBackupFilename(originalFile);

            ifstream src(originalFile, ios::binary);
            ofstream dst(backupFile, ios::binary);
            if (!src.is_open() || !dst.is_open()) {
                throw FileIOException("backup", originalFile);
            }

            dst << src.rdbuf();
            return true;
        } catch (exception&) {
            throw FileIOException("backup", originalFile);
        }
    }

    static bool initializeSystemConfig() {
        try {
            // Rebuilt config each run to keep defaults available.
            ensureDirectoryExists(DATA_DIR);

            ofstream file(CONFIG_FILE);
            if (!file.is_open()) {
                throw FileIOException("initialize", CONFIG_FILE);
            }

            time_t now = time(0);
            file << "# Multi-Branch Banking System Configuration\n";
            file << "# Created: " << ctime(&now) << "\n";
            file << "SYSTEM_NAME=Standard Bank Multi-Branch System\n";
            file << "VERSION=1.0\n";
            file << "DATABASE_DIR=./data\n";
            file << "BACKUP_DIR=./backups\n";
            file << "MAX_LOGIN_ATTEMPTS=3\n";
            file << "SESSION_TIMEOUT=3600\n";
            return true;
        } catch (exception&) {
            throw FileIOException("initialize config", CONFIG_FILE);
        }
    }

    static bool createSystemBackup() {
        try {
            // Backed up all core data files in one operation for recovery testing.
            createBackup(CUSTOMERS_FILE);
            createBackup(TRANSACTIONS_FILE);
            createBackup(TELLERS_FILE);
            createBackup(BRANCHES_FILE);
            return true;
        } catch (exception&) {
            throw FileIOException("system backup", "multiple files");
        }
    }

    static bool saveCustomersBinary(const vector<CustomerRecord>& records, const string& filename) {
        // Persisted customers to true binary .dat as the primary data source.
        ofstream out(filename, ios::binary);
        if (!out.is_open()) {
            throw FileIOException("write customers binary", filename);
        }

        writeHeader(out, "CUSTBIN");
        uint32_t count = static_cast<uint32_t>(records.size());
        writePod(out, count);

        for (const auto& r : records) {
            writeString(out, r.accountNumber);
            writeString(out, r.firstName);
            writeString(out, r.surname);
            writeString(out, r.saID);
            writeString(out, r.dob);
            writeString(out, r.email);
            writeString(out, r.contact);
            writeString(out, r.address);
            writeString(out, r.accountType);
            writeString(out, r.branch);
            writePod(out, r.balance);
            writeString(out, r.createdDate);
            writeString(out, r.lastTransaction);
            writeString(out, r.pinHash);
            writeBool(out, r.isLocked);
            writePod(out, r.failedAttempts);
            writePod(out, r.lockUntilEpoch);
        }

        return out.good();
    }

    static bool loadCustomersBinary(vector<CustomerRecord>& records, const string& filename) {
        records.clear();
        // Returned false when missing so callers can use fallback loaders.
        ifstream in(filename, ios::binary);
        if (!in.is_open()) {
            return false;
        }

        if (!readAndValidateHeader(in, "CUSTBIN")) {
            return false;
        }

        uint32_t count = 0;
        if (!readPod(in, count)) {
            return false;
        }

        for (uint32_t i = 0; i < count; i++) {
            CustomerRecord r;
            if (!readString(in, r.accountNumber) ||
                !readString(in, r.firstName) ||
                !readString(in, r.surname) ||
                !readString(in, r.saID) ||
                !readString(in, r.dob) ||
                !readString(in, r.email) ||
                !readString(in, r.contact) ||
                !readString(in, r.address) ||
                !readString(in, r.accountType) ||
                !readString(in, r.branch) ||
                !readPod(in, r.balance) ||
                !readString(in, r.createdDate) ||
                !readString(in, r.lastTransaction) ||
                !readString(in, r.pinHash) ||
                !readBool(in, r.isLocked) ||
                !readPod(in, r.failedAttempts) ||
                !readPod(in, r.lockUntilEpoch)) {
                return false;
            }
            records.push_back(r);
        }

        return true;
    }

    static bool saveTransactionsBinary(const vector<TransactionRecord>& records, const string& filename) {
        // Wrote transactions in order to preserve replay sequence.
        ofstream out(filename, ios::binary);
        if (!out.is_open()) {
            throw FileIOException("write transactions binary", filename);
        }

        writeHeader(out, "TXNBIN1");
        uint32_t count = static_cast<uint32_t>(records.size());
        writePod(out, count);

        for (const auto& r : records) {
            writeString(out, r.transactionID);
            writeString(out, r.accountNumber);
            writeString(out, r.transactionType);
            writePod(out, r.amount);
            writeString(out, r.timestamp);
            writePod(out, r.balanceBefore);
            writePod(out, r.balanceAfter);
            writeString(out, r.destinationAccount);
            writeString(out, r.status);
            writeString(out, r.remarks);
        }

        return out.good();
    }

    static bool loadTransactionsBinary(vector<TransactionRecord>& records, const string& filename) {
        records.clear();
        ifstream in(filename, ios::binary);
        if (!in.is_open()) {
            return false;
        }

        if (!readAndValidateHeader(in, "TXNBIN1")) {
            return false;
        }

        uint32_t count = 0;
        if (!readPod(in, count)) {
            return false;
        }

        for (uint32_t i = 0; i < count; i++) {
            TransactionRecord r;
            if (!readString(in, r.transactionID) ||
                !readString(in, r.accountNumber) ||
                !readString(in, r.transactionType) ||
                !readPod(in, r.amount) ||
                !readString(in, r.timestamp) ||
                !readPod(in, r.balanceBefore) ||
                !readPod(in, r.balanceAfter) ||
                !readString(in, r.destinationAccount) ||
                !readString(in, r.status) ||
                !readString(in, r.remarks)) {
                return false;
            }
            records.push_back(r);
        }

        return true;
    }

    static bool saveTellersBinary(const vector<TellerRecord>& records, const string& filename) {
        // Stored teller auth state in binary so lock/active fields persist accurately.
        ofstream out(filename, ios::binary);
        if (!out.is_open()) {
            throw FileIOException("write tellers binary", filename);
        }

        writeHeader(out, "TELBIN1");
        uint32_t count = static_cast<uint32_t>(records.size());
        writePod(out, count);

        for (const auto& r : records) {
            writeString(out, r.tellerID);
            writeString(out, r.fullName);
            writeString(out, r.branchCode);
            writeString(out, r.passwordPlain);
            writeString(out, r.lastLogin);
            writeString(out, r.joinDate);
            writeBool(out, r.isLocked);
            writeBool(out, r.isActive);
            writePod(out, r.failedAttempts);
        }

        return out.good();
    }

    static bool loadTellersBinary(vector<TellerRecord>& records, const string& filename) {
        records.clear();
        ifstream in(filename, ios::binary);
        if (!in.is_open()) {
            return false;
        }

        if (!readAndValidateHeader(in, "TELBIN1")) {
            return false;
        }

        uint32_t count = 0;
        if (!readPod(in, count)) {
            return false;
        }

        for (uint32_t i = 0; i < count; i++) {
            TellerRecord r;
            if (!readString(in, r.tellerID) ||
                !readString(in, r.fullName) ||
                !readString(in, r.branchCode) ||
                !readString(in, r.passwordPlain) ||
                !readString(in, r.lastLogin) ||
                !readString(in, r.joinDate) ||
                !readBool(in, r.isLocked) ||
                !readBool(in, r.isActive) ||
                !readPod(in, r.failedAttempts)) {
                return false;
            }
            records.push_back(r);
        }

        return true;
    }

    static bool saveBranchesBinary(const vector<BranchRecord>& records, const string& filename) {
        // Persisted branch metrics so reporting can rebuild quickly on startup.
        ofstream out(filename, ios::binary);
        if (!out.is_open()) {
            throw FileIOException("write branches binary", filename);
        }

        writeHeader(out, "BRNBIN1");
        uint32_t count = static_cast<uint32_t>(records.size());
        writePod(out, count);

        for (const auto& r : records) {
            writeString(out, r.branchCode);
            writeString(out, r.branchName);
            writeString(out, r.location);
            writeString(out, r.manager);
            writeString(out, r.contactNumber);
            writeString(out, r.email);
            writePod(out, r.totalAccounts);
            writePod(out, r.totalBalance);
            writePod(out, r.totalTransactions);
            writeBool(out, r.isActive);
        }

        return out.good();
    }

    static bool loadBranchesBinary(vector<BranchRecord>& records, const string& filename) {
        records.clear();
        ifstream in(filename, ios::binary);
        if (!in.is_open()) {
            return false;
        }

        if (!readAndValidateHeader(in, "BRNBIN1")) {
            return false;
        }

        uint32_t count = 0;
        if (!readPod(in, count)) {
            return false;
        }

        for (uint32_t i = 0; i < count; i++) {
            BranchRecord r;
            if (!readString(in, r.branchCode) ||
                !readString(in, r.branchName) ||
                !readString(in, r.location) ||
                !readString(in, r.manager) ||
                !readString(in, r.contactNumber) ||
                !readString(in, r.email) ||
                !readPod(in, r.totalAccounts) ||
                !readPod(in, r.totalBalance) ||
                !readPod(in, r.totalTransactions) ||
                !readBool(in, r.isActive)) {
                return false;
            }
            records.push_back(r);
        }

        return true;
    }

    template<typename T>
    static bool exportTransactionsToCSV(const vector<T>& transactions, const string& filename) {
        try {
            ofstream file(filename);
            if (!file.is_open()) {
                throw FileIOException("export to CSV", filename);
            }

            file << "TransactionID,AccountNumber,Type,Amount,Timestamp,BalanceBefore,BalanceAfter,DestinationAccount,Status,Remarks\n";
            for (const auto& trans : transactions) {
                file << trans.getTransactionID() << ","
                     << trans.getAccountNumber() << ","
                     << trans.getTransactionType() << ","
                     << fixed << setprecision(2) << trans.getAmount() << ","
                     << trans.getTimestamp() << ","
                     << fixed << setprecision(2) << trans.getBalanceBefore() << ","
                     << fixed << setprecision(2) << trans.getBalanceAfter() << ","
                     << trans.getDestinationAccount() << ","
                     << trans.getStatus() << ","
                     << trans.getRemarks() << "\n";
            }
            return true;
        } catch (exception&) {
            throw FileIOException("export transactions", filename);
        }
    }

    template<typename T>
    static bool exportAccountsToCSV(const vector<T*>& accounts, const string& filename) {
        try {
            ofstream file(filename);
            if (!file.is_open()) {
                throw FileIOException("export to CSV", filename);
            }

            file << "AccountNumber,CustomerName,SAIDNumber,DOB,Email,Contact,AccountType,Branch,Balance,Created,PINHash\n";
            for (const auto& account : accounts) {
                file << account->getAccountNumber() << ","
                     << account->getFullName() << ","
                     << account->getSAIDNumber() << ","
                     << account->getDateOfBirth() << ","
                     << account->getEmail() << ","
                     << account->getContactNumber() << ","
                     << account->getAccountType() << ","
                     << account->getBranchCode() << ","
                     << fixed << setprecision(2) << account->getBalance() << ","
                     << account->getCreatedDate() << ","
                     << SecurityManager::toHex(account->getPINHash()) << "\n";
            }
            return true;
        } catch (exception&) {
            throw FileIOException("export accounts", filename);
        }
    }

    template<typename T>
    static bool exportTellersToCSV(const vector<T>& tellers, const string& filename) {
        try {
            ofstream file(filename);
            if (!file.is_open()) {
                throw FileIOException("export to CSV", filename);
            }

            file << "TellerID,FullName,BranchCode,Password,LastLogin,JoinDate,IsLocked,IsActive,FailedAttempts\n";
            for (const auto& teller : tellers) {
                file << teller.getTellerID() << ","
                     << teller.getFullName() << ","
                     << teller.getBranchCode() << ","
                     << teller.getPasswordPlain() << ","
                     << teller.getLastLogin() << ","
                     << teller.getJoinDate() << ","
                     << (teller.getIsLocked() ? "Yes" : "No") << ","
                     << (teller.getIsActive() ? "Yes" : "No") << ","
                     << teller.getFailedAttempts() << "\n";
            }
            return true;
        } catch (exception&) {
            throw FileIOException("export tellers", filename);
        }
    }

    template<typename T>
    static bool exportBranchesToCSV(const vector<T>& branches, const string& filename) {
        try {
            ofstream file(filename);
            if (!file.is_open()) {
                throw FileIOException("export to CSV", filename);
            }

            file << "BranchCode,BranchName,Location,Manager,TotalAccounts,TotalBalance,TotalTransactions,AverageBalance\n";
            for (const auto& branch : branches) {
                file << branch.getBranchCode() << ","
                     << branch.getBranchName() << ","
                     << branch.getLocation() << ","
                     << branch.getManager() << ","
                     << branch.getTotalAccounts() << ","
                     << fixed << setprecision(2) << branch.getTotalBalance() << ","
                     << branch.getTotalTransactions() << ","
                     << fixed << setprecision(2) << branch.getAverageBalance() << "\n";
            }
            return true;
        } catch (exception&) {
            throw FileIOException("export branches", filename);
        }
    }

    static void displayFileInfo() {
        cout << "\n========== FILE MANAGER STATUS ==========\n";
        cout << "Customers File: " << (fileExists(CUSTOMERS_FILE) ? "EXISTS" : "NOT FOUND") << endl;
        cout << "Transactions File: " << (fileExists(TRANSACTIONS_FILE) ? "EXISTS" : "NOT FOUND") << endl;
        cout << "Tellers File: " << (fileExists(TELLERS_FILE) ? "EXISTS" : "NOT FOUND") << endl;
        cout << "Branches File: " << (fileExists(BRANCHES_FILE) ? "EXISTS" : "NOT FOUND") << endl;
        cout << "Config File: " << (fileExists(CONFIG_FILE) ? "EXISTS" : "NOT FOUND") << endl;
        cout << "========================================\n";
    }
};

#endif // FILE_MANAGER_H
