#ifndef SYSTEM_MANAGER_H
#define SYSTEM_MANAGER_H

#include <string>
#include <vector>
#include <iostream>
#include <iomanip>
#include <ctime>
#include <fstream>
#include <sstream>
#include "Teller.h"
#include "Branch.h"
#include "Account.h"
#include "SavingsAccount.h"
#include "ChequingAccount.h"
#include "FixedDepositAccount.h"
#include "StudentAccount.h"
#include "Transaction.h"
#include "FileManager.h"
#include "SecurityManager.h"
#include "Exceptions.h"

using namespace std;

class SystemManager {
private:
    // Central orchestrator for auth, account, transaction, and reporting flows.
    vector<Teller> tellers;
    vector<Branch> branches;
    vector<Account*> accounts;
    vector<Transaction> transactions;
    
    string currentUserID;          // Currently logged-in teller ID
    string currentBranch;          // Current branch context
    bool isSystemInitialized;

    vector<string> splitCSVLine(const string& line) {
        // Kept this helper for CSV fallback loading and migration support.
        vector<string> fields;
        string field;
        stringstream ss(line);

        while (getline(ss, field, ',')) {
            fields.push_back(field);
        }

        return fields;
    }

    string normalizeAccountType(const string& type) {
        if (type == "FixedDeposit") {
            return "Fixed Deposit";
        }
        return type;
    }

    string toLegacyAccountNumber(const string& modernAcc) {
        // Convert ACC-XXX-00003 -> ACC003
        size_t lastDash = modernAcc.rfind('-');
        if (lastDash == string::npos) {
            return modernAcc;
        }

        string suffix = modernAcc.substr(lastDash + 1);
        if (suffix.empty()) {
            return modernAcc;
        }

        try {
            int numeric = stoi(suffix);
            ostringstream oss;
            oss << "ACC" << setfill('0') << setw(3) << numeric;
            return oss.str();
        } catch (exception&) {
            return modernAcc;
        }
    }

    bool parseBool(const string& value) {
        return (value == "Yes" || value == "YES" || value == "yes" || value == "true" || value == "TRUE" || value == "1");
    }

    string getFieldOrEmpty(const vector<string>& fields, size_t idx) {
        if (idx < fields.size()) {
            return fields[idx];
        }
        return "";
    }

    string defaultPasswordForTeller(const string& tellerID) {
        if (tellerID == "T001") return "Deshawn179$";
        if (tellerID == "T002") return "BobPass456";
        if (tellerID == "T003") return "CarolPass789";
        if (tellerID == "T004") return "DavidPass101";
        return "TempPass123";
    }

    void enforceTellerBranchAccess(const Account* account) const {
        // Enforced branch boundaries for teller operations.
        if (!currentUserID.empty() && account && account->getBranchCode() != currentBranch) {
            throw InvalidInputException("Access denied. Teller can only access customers in branch " + currentBranch);
        }
    }

    Account* buildAccountFromRecord(const FileManager::CustomerRecord& record) {
        // Rebuilt concrete account objects from binary records.
        Account* loaded = nullptr;
        const string normalizedType = normalizeAccountType(record.accountType);

        if (normalizedType == "Savings") {
            loaded = new SavingsAccount(record.accountNumber, record.firstName, record.surname,
                                        record.saID, record.dob, record.email, record.contact,
                                        record.address, "", record.branch, record.balance);
        } else if (normalizedType == "Cheque") {
            loaded = new ChequingAccount(record.accountNumber, record.firstName, record.surname,
                                         record.saID, record.dob, record.email, record.contact,
                                         record.address, "", record.branch, record.balance);
        } else if (normalizedType == "Fixed Deposit") {
            loaded = new FixedDepositAccount(record.accountNumber, record.firstName, record.surname,
                                             record.saID, record.dob, record.email, record.contact,
                                             record.address, "", record.branch, record.balance);
        } else if (normalizedType == "Student") {
            loaded = new StudentAccount(record.accountNumber, record.firstName, record.surname,
                                        record.saID, record.dob, record.email, record.contact,
                                        record.address, "", record.branch, record.balance);
        }

        if (loaded) {
            loaded->restorePersistedSecurity(record.pinHash, record.createdDate, record.lastTransaction,
                                             record.isLocked, record.failedAttempts, record.lockUntilEpoch);
        }
        return loaded;
    }

    vector<FileManager::CustomerRecord> buildCustomerRecords() const {
        // Flattened runtime accounts into serializable binary records.
        vector<FileManager::CustomerRecord> records;
        records.reserve(accounts.size());

        for (const auto* account : accounts) {
            FileManager::CustomerRecord rec;
            rec.accountNumber = account->getAccountNumber();
            rec.firstName = account->getFirstName();
            rec.surname = account->getSurname();
            rec.saID = account->getSAIDNumber();
            rec.dob = account->getDateOfBirth();
            rec.email = account->getEmail();
            rec.contact = account->getContactNumber();
            rec.address = account->getPhysicalAddress();
            rec.accountType = account->getAccountType();
            rec.branch = account->getBranchCode();
            rec.balance = account->getBalance();
            rec.createdDate = account->getCreatedDate();
            rec.lastTransaction = account->getLastTransaction();
            rec.pinHash = account->getPINHash();
            rec.isLocked = account->getIsLocked();
            rec.failedAttempts = account->getFailedAttempts();
            rec.lockUntilEpoch = account->getLockUntilEpoch();
            records.push_back(rec);
        }

        return records;
    }

    vector<FileManager::TransactionRecord> buildTransactionRecords() const {
        vector<FileManager::TransactionRecord> records;
        records.reserve(transactions.size());

        for (const auto& tx : transactions) {
            FileManager::TransactionRecord rec;
            rec.transactionID = tx.getTransactionID();
            rec.accountNumber = tx.getAccountNumber();
            rec.transactionType = tx.getTransactionType();
            rec.amount = tx.getAmount();
            rec.timestamp = tx.getTimestamp();
            rec.balanceBefore = tx.getBalanceBefore();
            rec.balanceAfter = tx.getBalanceAfter();
            rec.destinationAccount = tx.getDestinationAccount();
            rec.status = tx.getStatus();
            rec.remarks = tx.getRemarks();
            records.push_back(rec);
        }

        return records;
    }

    vector<FileManager::TellerRecord> buildTellerRecords() const {
        vector<FileManager::TellerRecord> records;
        records.reserve(tellers.size());

        for (const auto& teller : tellers) {
            FileManager::TellerRecord rec;
            rec.tellerID = teller.getTellerID();
            rec.fullName = teller.getFullName();
            rec.branchCode = teller.getBranchCode();
            rec.passwordPlain = teller.getPasswordPlain();
            rec.lastLogin = teller.getLastLogin();
            rec.joinDate = teller.getJoinDate();
            rec.isLocked = teller.getIsLocked();
            rec.isActive = teller.getIsActive();
            rec.failedAttempts = teller.getFailedAttempts();
            records.push_back(rec);
        }

        return records;
    }

    vector<FileManager::BranchRecord> buildBranchRecords() const {
        vector<FileManager::BranchRecord> records;
        records.reserve(branches.size());

        for (const auto& branch : branches) {
            FileManager::BranchRecord rec;
            rec.branchCode = branch.getBranchCode();
            rec.branchName = branch.getBranchName();
            rec.location = branch.getLocation();
            rec.manager = branch.getManager();
            rec.contactNumber = branch.getContactNumber();
            rec.email = branch.getEmail();
            rec.totalAccounts = branch.getTotalAccounts();
            rec.totalBalance = branch.getTotalBalance();
            rec.totalTransactions = branch.getTotalTransactions();
            rec.isActive = branch.getIsActive();
            records.push_back(rec);
        }

        return records;
    }

    bool loadBranchesFromBinary() {
        // Loaded branches first because other modules rely on branch context.
        vector<FileManager::BranchRecord> records;
        if (!FileManager::loadBranchesBinary(records, FileManager::getBranchesFilePath())) {
            return false;
        }

        branches.clear();
        for (const auto& rec : records) {
            Branch branch(rec.branchCode, rec.branchName, rec.location, rec.manager, rec.contactNumber, rec.email);
            branch.restoreStats(rec.totalAccounts, rec.totalBalance, rec.totalTransactions);
            branch.setIsActive(rec.isActive);
            branches.push_back(branch);
        }

        return true;
    }

    bool loadTellersFromBinary() {
        vector<FileManager::TellerRecord> records;
        if (!FileManager::loadTellersBinary(records, FileManager::getTellersFilePath())) {
            return false;
        }

        tellers.clear();
        for (const auto& rec : records) {
            Teller loaded(rec.tellerID, rec.fullName, rec.passwordPlain, rec.branchCode);
            loaded.restoreFromPersistence(rec.passwordPlain, rec.lastLogin, rec.joinDate,
                                         rec.isLocked, rec.isActive, rec.failedAttempts);
            tellers.push_back(loaded);
        }

        return true;
    }

    bool loadAccountsFromBinary() {
        // Cleared old objects before rebuilding to avoid duplicate in-memory states.
        vector<FileManager::CustomerRecord> records;
        if (!FileManager::loadCustomersBinary(records, FileManager::getCustomersFilePath())) {
            return false;
        }

        for (auto* acc : accounts) {
            delete acc;
        }
        accounts.clear();

        for (const auto& rec : records) {
            Account* loaded = buildAccountFromRecord(rec);
            if (loaded) {
                accounts.push_back(loaded);
            }
        }

        return true;
    }

    bool loadTransactionsFromBinary() {
        // Replayed persisted transactions and re-attach them to account histories.
        vector<FileManager::TransactionRecord> records;
        if (!FileManager::loadTransactionsBinary(records, FileManager::getTransactionsFilePath())) {
            return false;
        }

        transactions.clear();
        for (auto* acc : accounts) {
            acc->getTransactionHistory().clear();
        }

        for (const auto& rec : records) {
            Transaction tx(rec.accountNumber, rec.transactionType, rec.amount,
                           rec.balanceBefore, rec.balanceAfter, rec.destinationAccount);
            tx.restoreFromPersistence(rec.transactionID, rec.timestamp, rec.status, rec.remarks);
            transactions.push_back(tx);

            Account* matchedAcc = nullptr;
            for (auto* acc : accounts) {
                if (acc->getAccountNumber() == rec.accountNumber) {
                    matchedAcc = acc;
                    break;
                }
            }
            if (!matchedAcc) {
                string legacyNum = toLegacyAccountNumber(rec.accountNumber);
                if (legacyNum != rec.accountNumber) {
                    for (auto* acc : accounts) {
                        if (acc->getAccountNumber() == legacyNum) {
                            matchedAcc = acc;
                            break;
                        }
                    }
                }
            }

            if (matchedAcc) {
                matchedAcc->getTransactionHistory().push_back(tx);
                // Refreshed lastTransaction timestamp from persisted transaction order.
                matchedAcc->restorePersistedSecurity(matchedAcc->getPINHash(), "", rec.timestamp,
                                                     matchedAcc->getIsLocked(), matchedAcc->getFailedAttempts(),
                                                     matchedAcc->getLockUntilEpoch());
            }
        }

        return true;
    }

    void loadTellersFromCSV() {
        // Kept CSV loader for backward compatibility with earlier project phases.
        string csvPath = FileManager::getTellersFilePath() + ".csv";
        ifstream file(csvPath);

        if (!file.is_open()) {
            return;
        }

        string line;
        getline(file, line); // header

        while (getline(file, line)) {
            if (line.empty()) {
                continue;
            }

            vector<string> fields = splitCSVLine(line);
            if (fields.size() < 7) {
                continue;
            }

            string tellerID = fields[0];
            string fullName = fields[1];
            string branch = fields[2];

            bool newFormat = (fields.size() >= 9);
            string password = newFormat ? fields[3] : defaultPasswordForTeller(tellerID);
            string lastLogin = newFormat ? fields[4] : fields[3];
            string joinDate = newFormat ? fields[5] : fields[4];
            bool isLocked = parseBool(newFormat ? fields[6] : fields[5]);
            bool isActive = parseBool(newFormat ? fields[7] : fields[6]);
            int failedAttempts = 0;
            if (newFormat) {
                try {
                    failedAttempts = stoi(fields[8]);
                } catch (exception&) {
                    failedAttempts = 0;
                }
            }

            bool exists = false;
            for (const auto& teller : tellers) {
                if (teller.getTellerID() == tellerID) {
                    exists = true;
                    break;
                }
            }
            if (exists) {
                continue;
            }

            Teller loaded(tellerID, fullName, password, branch);
            loaded.restoreFromPersistence(password, lastLogin, joinDate, isLocked, isActive, failedAttempts);
            tellers.push_back(loaded);
        }
    }

    void loadTransactionsFromCSV() {
        // Kept this as migration fallback when binary files are not yet available.
        string csvPath = FileManager::getTransactionsFilePath() + ".csv";
        ifstream file(csvPath);
        if (!file.is_open()) {
            return;
        }

        string line;
        getline(file, line); // header

        while (getline(file, line)) {
            if (line.empty()) {
                continue;
            }

            vector<string> fields = splitCSVLine(line);
            // Expected minimum fields:
            // ID,Account,Type,Amount,Timestamp,BalBefore,BalAfter,Dest,Status[,Remarks]
            if (fields.size() < 9) {
                continue;
            }

            string txID = fields[0];
            string accountNumber = fields[1];
            string txType = fields[2];
            string timestamp = fields[4];
            string dest = fields[7];
            string status = fields[8];
            string remarks = getFieldOrEmpty(fields, 9);

            double amount = 0.0;
            double balBefore = 0.0;
            double balAfter = 0.0;
            try {
                amount = stod(fields[3]);
                balBefore = stod(fields[5]);
                balAfter = stod(fields[6]);
            } catch (exception&) {
                continue;
            }

            Transaction tx(accountNumber, txType, amount, balBefore, balAfter, dest);
            tx.restoreFromPersistence(txID, timestamp, status, remarks);

            transactions.push_back(tx);

            // Attach transaction to account history.
            // IMPORTANT: exact match first, then legacy fallback.
            // Without this order, ACC-DBN-00002 transactions get wrongly
            // attached to legacy account ACC002 (same numeric suffix) and
            // the real DBN account history stays empty after restart.
            Account* matchedAcc = nullptr;
            for (auto* acc : accounts) {
                if (acc->getAccountNumber() == accountNumber) {
                    matchedAcc = acc;
                    break;
                }
            }
            if (!matchedAcc) {
                string legacyNum = toLegacyAccountNumber(accountNumber);
                if (legacyNum != accountNumber) {
                    for (auto* acc : accounts) {
                        if (acc->getAccountNumber() == legacyNum) {
                            matchedAcc = acc;
                            break;
                        }
                    }
                }
            }
            if (matchedAcc) {
                matchedAcc->getTransactionHistory().push_back(tx);
                matchedAcc->restorePersistedSecurity(matchedAcc->getPINHash(), "", timestamp);
            }
        }
    }

    void loadAccountsFromCSV() {
        // Kept this fallback path to protect existing historical data during migration.
        string csvPath = FileManager::getCustomersFilePath() + ".csv";
        ifstream file(csvPath);

        if (!file.is_open()) {
            return;
        }

        string line;
        // Skip header
        getline(file, line);

        while (getline(file, line)) {
            if (line.empty()) {
                continue;
            }

            vector<string> fields = splitCSVLine(line);
            if (fields.size() < 8) {
                continue;
            }

            string accountNumber = fields[0];
            string fullName = fields[1];
            string saID = fields[2];

            bool hasExtendedFormat = (fields.size() >= 11);

            string dob = hasExtendedFormat ? fields[3] : "01/01/2000";
            string email = hasExtendedFormat ? fields[4] : fields[3];
            string contact = hasExtendedFormat ? fields[5] : fields[4];
            string accountType = normalizeAccountType(hasExtendedFormat ? fields[6] : fields[5]);
            string branch = hasExtendedFormat ? fields[7] : fields[6];

            double balance = 0.0;
            try {
                balance = stod(hasExtendedFormat ? fields[8] : fields[7]);
            } catch (exception&) {
                continue;
            }

            string createdDate = hasExtendedFormat ? fields[9] : "";
            string storedPinHash = hasExtendedFormat ? SecurityManager::fromHex(fields[10]) : "";

            // Avoid duplicates if ever called more than once.
            bool exists = false;
            for (auto* acc : accounts) {
                if (acc->getAccountNumber() == accountNumber) {
                    exists = true;
                    break;
                }
            }
            if (exists) {
                continue;
            }

            string firstName = fullName;
            string surname = "";
            size_t spacePos = fullName.find(' ');
            if (spacePos != string::npos) {
                firstName = fullName.substr(0, spacePos);
                surname = fullName.substr(spacePos + 1);
            }

            // Address is not currently persisted in CSV export.
            string address = "N/A";
            string defaultPin = "";

            Account* loaded = nullptr;
            if (accountType == "Savings") {
                loaded = new SavingsAccount(accountNumber, firstName, surname, saID, dob, email, contact, address, defaultPin, branch, balance);
            } else if (accountType == "Cheque") {
                loaded = new ChequingAccount(accountNumber, firstName, surname, saID, dob, email, contact, address, defaultPin, branch, balance);
            } else if (accountType == "Fixed Deposit") {
                loaded = new FixedDepositAccount(accountNumber, firstName, surname, saID, dob, email, contact, address, defaultPin, branch, balance);
            } else if (accountType == "Student") {
                loaded = new StudentAccount(accountNumber, firstName, surname, saID, dob, email, contact, address, defaultPin, branch, balance);
            }

            if (loaded) {
                loaded->restorePersistedSecurity(storedPinHash, createdDate);
                accounts.push_back(loaded);
            }
        }
    }

    void loadLegacyAccountsExportCSV() {
        const string legacyPath = "./data/accounts_export.csv";
        ifstream file(legacyPath);
        if (!file.is_open()) {
            return;
        }

        string line;
        getline(file, line); // header

        while (getline(file, line)) {
            if (line.empty()) {
                continue;
            }

            vector<string> fields = splitCSVLine(line);
            // Legacy format: AccountNumber,Name,SAID,Type,Balance,Branch,...
            if (fields.size() < 6) {
                continue;
            }

            string accountNumber = fields[0];
            string fullName = fields[1];
            string saID = fields[2];
            string accountType = normalizeAccountType(fields[3]);
            string branch = fields[5];

            bool exists = false;
            for (auto* acc : accounts) {
                if (acc->getAccountNumber() == accountNumber) {
                    exists = true;
                    break;
                }
            }
            if (exists) {
                continue;
            }

            double balance = 0.0;
            try {
                balance = stod(fields[4]);
            } catch (exception&) {
                continue;
            }

            string firstName = fullName;
            string surname = "";
            size_t spacePos = fullName.find(' ');
            if (spacePos != string::npos) {
                firstName = fullName.substr(0, spacePos);
                surname = fullName.substr(spacePos + 1);
            }

            string dob = "01/01/2000";
            string email = "N/A";
            string contact = "0000000000";
            string address = "N/A";
            string defaultPin = "";

            Account* loaded = nullptr;
            if (accountType == "Savings") {
                loaded = new SavingsAccount(accountNumber, firstName, surname, saID, dob, email, contact, address, defaultPin, branch, balance);
            } else if (accountType == "Cheque") {
                loaded = new ChequingAccount(accountNumber, firstName, surname, saID, dob, email, contact, address, defaultPin, branch, balance);
            } else if (accountType == "Fixed Deposit") {
                loaded = new FixedDepositAccount(accountNumber, firstName, surname, saID, dob, email, contact, address, defaultPin, branch, balance);
            } else if (accountType == "Student") {
                loaded = new StudentAccount(accountNumber, firstName, surname, saID, dob, email, contact, address, defaultPin, branch, balance);
            }

            if (loaded) {
                accounts.push_back(loaded);
            }
        }
    }

    void persistAllDataToCSV_internal() {
        // Saved binary first because .dat is the primary assignment persistence format.
        FileManager::saveCustomersBinary(buildCustomerRecords(), FileManager::getCustomersFilePath());
        FileManager::saveTransactionsBinary(buildTransactionRecords(), FileManager::getTransactionsFilePath());
        FileManager::saveTellersBinary(buildTellerRecords(), FileManager::getTellersFilePath());
        FileManager::saveBranchesBinary(buildBranchRecords(), FileManager::getBranchesFilePath());

        // Keep CSV mirrors for manual inspection and backward compatibility.
        FileManager::exportAccountsToCSV(accounts, FileManager::getCustomersFilePath() + ".csv");
        FileManager::exportTransactionsToCSV(transactions, FileManager::getTransactionsFilePath() + ".csv");
        FileManager::exportTellersToCSV(tellers, FileManager::getTellersFilePath() + ".csv");
        FileManager::exportBranchesToCSV(branches, FileManager::getBranchesFilePath() + ".csv");
    }

public:
    void persistAllDataToCSV() {
        persistAllDataToCSV_internal();
    }
    // Constructor
    SystemManager() 
        : currentUserID(""), currentBranch(""), isSystemInitialized(false) {
        initializeSystem();
    }

    // Destructor - clean up accounts and save data
    ~SystemManager() {
        // Save all data to CSV files before cleanup
        try {
            cout << "Saving system data...\n";
            persistAllDataToCSV();
            cout << "Data saved successfully.\n";
        } catch (exception& e) {
            cerr << "Error saving data: " << e.what() << endl;
        }
        
        // Clean up accounts
        for (auto acc : accounts) {
            delete acc;
        }
        accounts.clear();
    }

    // ==================== SYSTEM INITIALIZATION ====================
    
    void initializeSystem() {
        cout << "Initializing Banking System...\n";

        // Config should not block core runtime setup.
        try {
            FileManager::initializeSystemConfig();
        } catch (exception& e) {
            cerr << "Config initialization warning: " << e.what() << endl;
        }

        // Tried binary-first startup so I satisfy true .dat persistence requirements.
        bool branchesLoaded = loadBranchesFromBinary();
        if (!branchesLoaded || branches.empty()) {
            if (branches.empty()) {
                createDefaultBranches();
            }
        }

        // Used fallback to CSV/defaults only when binary data is unavailable.
        bool tellersLoaded = loadTellersFromBinary();
        if (!tellersLoaded || tellers.empty()) {
            loadTellersFromCSV();
            if (tellers.empty()) {
                createDefaultTellers();
            }
        }

        bool accountsLoaded = loadAccountsFromBinary();
        if (!accountsLoaded || accounts.empty()) {
            loadAccountsFromCSV();
            loadLegacyAccountsExportCSV();
        }

        bool transactionsLoaded = loadTransactionsFromBinary();
        if (!transactionsLoaded || transactions.empty()) {
            loadTransactionsFromCSV();
        }
        rebuildBranchStats();

        // Ensure first run after migration writes fresh binary files.
        persistAllDataToCSV_internal();

        isSystemInitialized = true;
        cout << "System initialized successfully.\n";
    }

    // Create default branches (for testing)
    void createDefaultBranches() {
        branches.push_back(Branch("JNB", "Johannesburg Main", "Sandton, Johannesburg", "Mr. Smith", "0115551234", "jnb@standardbank.co.za"));
        branches.push_back(Branch("CPT", "Cape Town Branch", "City Center, Cape Town", "Ms. Johnson", "0214472890", "cpt@standardbank.co.za"));
        branches.push_back(Branch("DBN", "Durban Market", "Point, Durban", "Mr. Dlamini", "0312234567", "dbn@standardbank.co.za"));
        
        cout << "Default branches created: " << branches.size() << endl;
    }

    // Create default tellers (for testing)
    void createDefaultTellers() {
        // Format: Teller(ID, Name, Password, BranchCode)
        tellers.push_back(Teller("T001", "Alice Cooper", "Deshawn179$", "JNB"));
        tellers.push_back(Teller("T002", "Bob Williams", "BobPass456", "JNB"));
        tellers.push_back(Teller("T003", "Carol Davis", "CarolPass789", "CPT"));
        tellers.push_back(Teller("T004", "David Miller", "DavidPass101", "DBN"));
        
        cout << "Default tellers created: " << tellers.size() << endl;
    }

    // ==================== TELLER AUTHENTICATION ====================
    
    bool tellerLogin(const string& tellerID, const string& password) {
        if (tellers.empty()) {
            createDefaultTellers();
        }

        // Find teller
        Teller* teller = nullptr;
        for (auto& t : tellers) {
            if (t.getTellerID() == tellerID) {
                teller = &t;
                break;
            }
        }

        if (!teller) {
            throw AccountNotFoundException("Teller: " + tellerID);
        }

        // Verify password
        teller->verifyPassword(password);  // Throws if invalid
        
        // Set current user context
        // Saved teller and branch context for scoped operations.
        currentUserID = tellerID;
        currentBranch = teller->getBranchCode();
        
        cout << "Teller " << teller->getFullName() << " logged in to branch " << currentBranch << endl;
        return true;
    }

    void adminChangeTellerPassword(const string& tellerID, const string& newPassword) {
        for (auto& teller : tellers) {
            if (teller.getTellerID() == tellerID) {
                teller.setPasswordByAdmin(newPassword);
                persistAllDataToCSV();
                return;
            }
        }

        throw AccountNotFoundException("Teller: " + tellerID);
    }

    void adminBlockTeller(const string& tellerID) {
        for (auto& teller : tellers) {
            if (teller.getTellerID() == tellerID) {
                teller.lockAccount();
                teller.deactivateAccount();
                persistAllDataToCSV();
                return;
            }
        }

        throw AccountNotFoundException("Teller: " + tellerID);
    }

    void adminUnblockTeller(const string& tellerID) {
        for (auto& teller : tellers) {
            if (teller.getTellerID() == tellerID) {
                teller.unlockAccount();
                teller.activateAccount();
                persistAllDataToCSV();
                return;
            }
        }

        throw AccountNotFoundException("Teller: " + tellerID);
    }

    void adminDeleteTeller(const string& tellerID) {
        for (auto it = tellers.begin(); it != tellers.end(); ++it) {
            if (it->getTellerID() == tellerID) {
                tellers.erase(it);
                if (currentUserID == tellerID) {
                    currentUserID = "";
                    currentBranch = "";
                }
                persistAllDataToCSV();
                return;
            }
        }

        throw AccountNotFoundException("Teller: " + tellerID);
    }

    void adminRenameTeller(const string& tellerID, const string& newName) {
        if (newName.empty()) throw InvalidInputException("Teller name cannot be empty");
        for (auto& teller : tellers) {
            if (teller.getTellerID() == tellerID) {
                teller.setFullName(newName);
                persistAllDataToCSV();
                return;
            }
        }
        throw AccountNotFoundException("Teller: " + tellerID);
    }

    void adminChangeTellerID(const string& oldID, const string& newID) {
        if (newID.empty()) throw InvalidInputException("Teller ID cannot be empty");
        for (auto& t : tellers) {
            if (t.getTellerID() == newID)
                throw InvalidInputException("Teller ID " + newID + " is already in use");
        }
        for (auto& teller : tellers) {
            if (teller.getTellerID() == oldID) {
                teller.setTellerID(newID);
                if (currentUserID == oldID) currentUserID = newID;
                persistAllDataToCSV();
                return;
            }
        }
        throw AccountNotFoundException("Teller: " + oldID);
    }

    void adminChangeTellerBranch(const string& tellerID, const string& newBranch) {
        if (newBranch.empty()) throw InvalidInputException("Branch code cannot be empty");
        for (auto& teller : tellers) {
            if (teller.getTellerID() == tellerID) {
                teller.setBranchCode(newBranch);
                if (currentUserID == tellerID) currentBranch = newBranch;
                persistAllDataToCSV();
                return;
            }
        }
        throw AccountNotFoundException("Teller: " + tellerID);
    }

    void tellerLogout() {
        currentUserID = "";
        currentBranch = "";
        cout << "Teller logged out.\n";
    }

    string getCurrentTellerID() const { return currentUserID; }
    string getCurrentBranch() const { return currentBranch; }

    // ==================== ACCOUNT CREATION ====================
    
    Account* createAccount(const string& accountType, const string& firstName,
                          const string& surname, const string& saID,
                          const string& dob, const string& email,
                          const string& contact, const string& address,
                          double initialBalance) {
        
        // Validate inputs
        if (!SecurityManager::validateSAID(saID)) {
            throw InvalidInputException("Invalid SA ID Number");
        }
        if (!SecurityManager::validateEmail(email)) {
            throw InvalidInputException("Invalid email address");
        }
        if (!SecurityManager::validateContactNumber(contact)) {
            throw InvalidInputException("Invalid contact number");
        }

        // Generate unique account number and PIN
        string accountNumber = generateAccountNumber();
        string pin = SecurityManager::generatePIN();

        // Create account based on type
        Account* newAccount = nullptr;
        
        if (accountType == "Savings") {
            newAccount = new SavingsAccount(accountNumber, firstName, surname, saID,
                                           dob, email, contact, address, pin,
                                           currentBranch, initialBalance);
        } else if (accountType == "Cheque") {
            newAccount = new ChequingAccount(accountNumber, firstName, surname, saID,
                                            dob, email, contact, address, pin,
                                            currentBranch, initialBalance);
        } else if (accountType == "Fixed Deposit") {
            newAccount = new FixedDepositAccount(accountNumber, firstName, surname, saID,
                                               dob, email, contact, address, pin,
                                               currentBranch, initialBalance);
        } else if (accountType == "Student") {
            newAccount = new StudentAccount(accountNumber, firstName, surname, saID,
                                           dob, email, contact, address, pin,
                                           currentBranch, initialBalance);
        } else {
            throw InvalidInputException("Unknown account type: " + accountType);
        }

        // Add to system
        accounts.push_back(newAccount);
        
        // Update branch statistics
        for (auto& branch : branches) {
            if (branch.getBranchCode() == currentBranch) {
                branch.registerAccount(initialBalance);
                break;
            }
        }

        cout << "\n========== ACCOUNT CREATED SUCCESSFULLY ==========\n";
        cout << "Account Number: " << accountNumber << endl;
        cout << "Account Type: " << accountType << endl;
        cout << "Account Holder: " << firstName << " " << surname << endl;
        cout << "Branch: " << currentBranch << endl;
        cout << "Initial Balance: R" << fixed << setprecision(2) << initialBalance << endl;
        cout << "PIN (shown once): " << pin << endl;
        cout << "IMPORTANT: Customer must save this PIN securely!\n";
        cout << "=================================================\n";

        try {
            persistAllDataToCSV();
        } catch (exception& e) {
            cerr << "Autosave warning: " << e.what() << endl;
        }

        return newAccount;
    }

    // Generate unique account number (ACC-BRANCH-XXXXX)
    string generateAccountNumber() {
        int counter = 1;
        int maxCounter = 0;

        string prefix = "ACC-" + currentBranch + "-";
        for (auto* account : accounts) {
            string accNum = account->getAccountNumber();
            if (accNum.rfind(prefix, 0) == 0) {
                string suffix = accNum.substr(prefix.length());
                try {
                    int value = stoi(suffix);
                    if (value > maxCounter) {
                        maxCounter = value;
                    }
                } catch (exception&) {
                    // Ignore malformed account numbers.
                }
            }
        }

        counter = maxCounter + 1;
        ostringstream oss;
        oss << "ACC-" << currentBranch << "-" << setfill('0') << setw(5) << counter;
        return oss.str();
    }

    // ==================== ACCOUNT SEARCH ====================
    
    Account* findAccount(const string& accountNumber) {
        for (auto account : accounts) {
            if (account->getAccountNumber() == accountNumber) {
                return account;
            }
        }

        string legacyEquivalent = toLegacyAccountNumber(accountNumber);
        if (legacyEquivalent != accountNumber) {
            for (auto account : accounts) {
                if (account->getAccountNumber() == legacyEquivalent) {
                    return account;
                }
            }
        }

        throw AccountNotFoundException(accountNumber);
    }

    Account* findAccountForCurrentTeller(const string& accountNumber) {
        // Routed teller lookups through one branch-restricted path.
        Account* account = findAccount(accountNumber);
        enforceTellerBranchAccess(account);
        return account;
    }

    // Binary search for account (requires sorted list)
    Account* binarySearchAccount(const string& accountNumber) {
        int left = 0, right = accounts.size() - 1;

        while (left <= right) {
            int mid = (left + right) / 2;
            string midAccNum = accounts[mid]->getAccountNumber();

            if (midAccNum == accountNumber) {
                return accounts[mid];
            } else if (midAccNum < accountNumber) {
                left = mid + 1;
            } else {
                right = mid - 1;
            }
        }

        throw AccountNotFoundException(accountNumber);
    }

    // Search accounts by customer name
    vector<Account*> searchByCustomerName(const string& name) {
        vector<Account*> results;
        
        for (auto account : accounts) {
            if (!currentUserID.empty() && account->getBranchCode() != currentBranch) {
                continue;
            }

            if (account->getFullName().find(name) != string::npos) {
                results.push_back(account);
            }
        }

        return results;
    }

    // Search accounts by branch
    vector<Account*> getAccountsByBranch(const string& branchCode) {
        vector<Account*> results;
        
        for (auto account : accounts) {
            if (account->getBranchCode() == branchCode) {
                results.push_back(account);
            }
        }

        return results;
    }

    // ==================== TRANSACTION PROCESSING ====================
    
    void processDeposit(const string& accountNumber, double amount) {
        Account* account = findAccount(accountNumber);
        // Enforced branch ownership before a teller can transact on an account.
        enforceTellerBranchAccess(account);
        account->deposit(amount);
        
        // Record transaction
        Transaction trans(accountNumber, "Deposit", amount, account->getBalance() - amount, account->getBalance());
        transactions.push_back(trans);
        
        // Update branch
        updateBranchBalance(account->getBranchCode(), amount);

        try {
            persistAllDataToCSV();
        } catch (exception& e) {
            cerr << "Autosave warning: " << e.what() << endl;
        }
        
        cout << "Deposit of R" << fixed << setprecision(2) << amount << " completed successfully.\n";
    }

    void processWithdrawal(const string& accountNumber, double amount, const string& pin) {
        
        Account* account = findAccount(accountNumber);
        enforceTellerBranchAccess(account);
        double balBefore = account->getBalance();
        
        account->withdraw(amount, pin);
        
        // Record transaction
        double balAfter = account->getBalance();
        Transaction trans(accountNumber, "Withdrawal", amount, balBefore, balAfter);
        transactions.push_back(trans);
        
        // Update branch
        updateBranchBalance(account->getBranchCode(), -amount);

        try {
            persistAllDataToCSV();
        } catch (exception& e) {
            cerr << "Autosave warning: " << e.what() << endl;
        }
        
        cout << "Withdrawal of R" << fixed << setprecision(2) << amount << " completed successfully.\n";
    }

    void processTransfer(const string& fromAccount, const string& toAccount, double amount, const string& pin) {
        
        Account* source = findAccount(fromAccount);
        enforceTellerBranchAccess(source);
        Account* destination = findAccount(toAccount);
        
        double balBefore = source->getBalance();
        source->transfer(*destination, amount, pin);
        
        // Record outgoing transfer for source account
        Transaction trans(fromAccount, "Transfer", amount, balBefore, source->getBalance(), toAccount);
        transactions.push_back(trans);

        // Record incoming transfer for destination so it persists to CSV
        // (Account::transfer() adds it to in-memory history; this ensures
        //  it survives a restart by also being in the global transactions list.)
        double destBalAfter = destination->getBalance();
        Transaction destTrans(toAccount, "Transfer Received", amount,
                              destBalAfter - amount, destBalAfter, fromAccount);
        transactions.push_back(destTrans);

        try {
            persistAllDataToCSV();
        } catch (exception& e) {
            cerr << "Autosave warning: " << e.what() << endl;
        }
        
        cout << "Transfer of R" << fixed << setprecision(2) << amount << " from " << fromAccount 
             << " to " << toAccount << " completed successfully.\n";
    }

    string resetCustomerPINAuto(const string& accountNumber) {
        Account* account = findAccount(accountNumber);
        enforceTellerBranchAccess(account);
        string newPin = SecurityManager::generatePIN();
        account->resetPINByTeller(newPin);

        try {
            persistAllDataToCSV();
        } catch (exception& e) {
            cerr << "Autosave warning: " << e.what() << endl;
        }

        return newPin;
    }

    void resetCustomerPINManual(const string& accountNumber, const string& newPin) {
        Account* account = findAccount(accountNumber);
        enforceTellerBranchAccess(account);
        account->resetPINByTeller(newPin);

        try {
            persistAllDataToCSV();
        } catch (exception& e) {
            cerr << "Autosave warning: " << e.what() << endl;
        }
    }

    // ==================== REPORTING ====================
    
    string generateDailyTransactionReport() {
        ostringstream oss;
        int depositCount = 0, withdrawalCount = 0, transferCount = 0, otherCount = 0;
        int successCount = 0, failedCount = 0, pendingCount = 0;
        double depositTotal = 0.0, withdrawalTotal = 0.0, transferTotal = 0.0;

        for (const auto& trans : transactions) {
            // Scoped teller reports to their branch; admin view stays global.
            if (!currentUserID.empty()) {
                Account* txAccount = nullptr;
                for (auto* acc : accounts) {
                    if (acc->getAccountNumber() == trans.getAccountNumber()) {
                        txAccount = acc;
                        break;
                    }
                }
                if (!txAccount || txAccount->getBranchCode() != currentBranch) {
                    continue;
                }
            }

            const string type = trans.getTransactionType();
            const string status = trans.getStatus();
            const double amount = trans.getAmount();

            if (type == "Deposit") {
                depositCount++;
                depositTotal += amount;
            } else if (type == "Withdrawal") {
                withdrawalCount++;
                withdrawalTotal += amount;
            } else if (type == "Transfer") {
                transferCount++;
                transferTotal += amount;
            } else {
                otherCount++;
            }

            if (status == "Success") {
                successCount++;
            } else if (status == "Failed") {
                failedCount++;
            } else {
                pendingCount++;
            }
        }

        oss << "\n========== DAILY TRANSACTION REPORT ==========\n";
        oss << "Report Generated: " << SecurityManager::getCurrentTimestamp() << endl;
        int visibleTransactions = depositCount + withdrawalCount + transferCount + otherCount;
        oss << "Total Transactions: " << visibleTransactions << endl;
        if (!currentUserID.empty()) {
            oss << "Branch Scope: " << currentBranch << endl;
        }
        oss << "\n--- Summary by Type ---\n";
        oss << "Deposits: " << depositCount << " | Total: R" << fixed << setprecision(2) << depositTotal << endl;
        oss << "Withdrawals: " << withdrawalCount << " | Total: R" << fixed << setprecision(2) << withdrawalTotal << endl;
        oss << "Transfers: " << transferCount << " | Total: R" << fixed << setprecision(2) << transferTotal << endl;
        oss << "Other Types: " << otherCount << endl;
        oss << "\n--- Status Summary ---\n";
        oss << "Success: " << successCount << " | Failed: " << failedCount << " | Pending: " << pendingCount << endl;
        oss << "\n--- Transactions ---\n";

        for (const auto& trans : transactions) {
            if (!currentUserID.empty()) {
                Account* txAccount = nullptr;
                for (auto* acc : accounts) {
                    if (acc->getAccountNumber() == trans.getAccountNumber()) {
                        txAccount = acc;
                        break;
                    }
                }
                if (!txAccount || txAccount->getBranchCode() != currentBranch) {
                    continue;
                }
            }
            oss << trans.getDetails() << endl;
        }

        oss << "==============================================\n";
        return oss.str();
    }

    // Recompute branch totals from the loaded accounts and transactions lists.
    // This is called once after all CSV loads so branch stats are always
    // accurate after a restart (they are in-memory only and reset to 0 on init).
    void rebuildBranchStats() {
        // Reset all branch counters first
        for (auto& branch : branches) {
            branch.resetStats();
        }

        // Tally accounts per branch
        for (const auto* acc : accounts) {
            for (auto& branch : branches) {
                if (branch.getBranchCode() == acc->getBranchCode()) {
                    branch.registerAccount(acc->getBalance());
                    break;
                }
            }
        }

        // Tally transactions per branch
        for (const auto& tx : transactions) {
            for (const auto* acc : accounts) {
                if (acc->getAccountNumber() == tx.getAccountNumber()) {
                    for (auto& branch : branches) {
                        if (branch.getBranchCode() == acc->getBranchCode()) {
                            branch.recordTransaction(tx.getAmount());
                            break;
                        }
                    }
                    break;
                }
            }
        }
    }

    string generateBranchPerformanceReport() {
        ostringstream oss;
        oss << "\n========== BRANCH PERFORMANCE REPORT ==========\n";

        if (!currentUserID.empty()) {
            // Only showed the current branch to teller users.
            for (const auto& branch : branches) {
                if (branch.getBranchCode() == currentBranch) {
                    oss << branch.getPerformanceReport();
                    break;
                }
            }
        } else {
            for (const auto& branch : branches) {
                oss << branch.getPerformanceReport();
            }
        }

        oss << "==============================================\n";
        return oss.str();
    }

    string generateCustomerSummary() {
        ostringstream oss;
        oss << "\n========== CUSTOMER ACCOUNT SUMMARY ==========\n";
        oss << "Total Accounts: " << accounts.size() << endl;
        oss << "\n--- Accounts ---\n";

        for (const auto* acc : accounts) {
            oss << acc->getAccountNumber() << " | " << acc->getFullName() << " | R" 
                << fixed << setprecision(2) << acc->getBalance() << " | " 
                << acc->getAccountType() << endl;
        }

        oss << "==============================================\n";
        return oss.str();
    }

    // ==================== UTILITY METHODS ====================
    
    void updateBranchBalance(const string& branchCode, double change) {
        for (auto& branch : branches) {
            if (branch.getBranchCode() == branchCode) {
                branch.updateBalance(change);
                break;
            }
        }
    }

    int getTotalAccounts() const { return accounts.size(); }
    int getTotalTransactions() const { return transactions.size(); }
    int getTotalBranches() const { return branches.size(); }
    int getTotalTellers() const { return tellers.size(); }

    vector<Branch>& getBranches() { return branches; }
    vector<Teller>& getTellers() { return tellers; }
    vector<Account*>& getAccounts() { return accounts; }
    vector<Transaction>& getTransactions() { return transactions; }

    bool isInitialized() const { return isSystemInitialized; }

    // Display system status
    void displaySystemStatus() {
        cout << "\n========== BANKING SYSTEM STATUS ==========\n";
        cout << "Total Accounts: " << accounts.size() << endl;
        cout << "Total Transactions: " << transactions.size() << endl;
        cout << "Total Branches: " << branches.size() << endl;
        cout << "Total Tellers: " << tellers.size() << endl;
        cout << "Current User: " << (currentUserID.empty() ? "None" : currentUserID) << endl;
        cout << "Current Branch: " << (currentBranch.empty() ? "None" : currentBranch) << endl;
        cout << "System Status: " << (isSystemInitialized ? "INITIALIZED" : "NOT INITIALIZED") << endl;
        cout << "=========================================\n";
    }
};

#endif // SYSTEM_MANAGER_H
