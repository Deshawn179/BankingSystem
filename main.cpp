#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include "SystemManager.h"

using namespace std;

// Global system manager instance
SystemManager bankingSystem;

// Function prototypes
void displayMainMenu();
void displayTellerMenu(const string& tellerID);
void displayCustomerMenu();
void displayAdminMenu();
void displayAllBranches();

void handleTellerLogin();
void handleCustomerLogin();
void handleTellerOperations(const string& tellerID);
void handleCustomerOperations(Account* account);
void handleAdminOperations();

// Utility functions
string getStringInput(const string& prompt);
double getDoubleInput(const string& prompt);
int getIntInput(const string& prompt);
void pauseScreen();
void clearScreen();

// ==================== MAIN FUNCTION ====================
int main() {
    try {
        cout << "\n";
        cout << "+------------------------------------------------------+\n";
        cout << "|      STANDARD BANK - MULTI-BRANCH SYSTEM             |\n";
        cout << "|                Welcome to Our System                 |\n";
        cout << "+------------------------------------------------------+\n";

        // Main application loop
        bool running = true;
        while (running) {
            displayMainMenu();
            
            int choice;
            try {
                choice = getIntInput("Enter your choice");
                
                switch (choice) {
                    case 1:
                        handleTellerLogin();
                        break;
                    case 2:
                        handleCustomerLogin();
                        break;
                    case 3:
                        displayAllBranches();
                        break;
                    case 4:
                        handleAdminOperations();
                        break;
                    case 5:
                        running = false;
                        cout << "\nThank you for using Standard Bank. Goodbye!\n\n";
                        break;
                    default:
                        cout << "Invalid choice. Please try again.\n";
                }
            } catch (exception& e) {
                cerr << "Error: " << e.what() << endl;
            }
        }
    } catch (exception& e) {
        cerr << "CRITICAL ERROR: " << e.what() << endl;
        return 1;
    }

    return 0;
}

// ==================== MENU DISPLAYS ====================

void displayMainMenu() {
    cout << "\n+------------------- MAIN MENU ------------------------+\n";
    cout << "|  1. Teller Login                                    |\n";
    cout << "|  2. Customer Login                                  |\n";
    cout << "|  3. View All Branches                               |\n";
    cout << "|  4. Admin Panel                                     |\n";
    cout << "|  5. Exit                                            |\n";
    cout << "+------------------------------------------------------+\n";
}

void displayTellerMenu(const string& tellerID) {
    cout << "\n+------------- TELLER OPERATIONS MENU -----------------+\n";
    cout << "| Branch: " << bankingSystem.getCurrentBranch() << "\n";
    cout << "| Teller: " << tellerID << "\n";
    cout << "+------------------------------------------------------+\n";
    cout << "|  1. Register New Customer Account                    |\n";
    cout << "|  2. View Customer Details                            |\n";
    cout << "|  3. Process Deposit                                  |\n";
    cout << "|  4. Process Withdrawal (with PIN)                    |\n";
    cout << "|  5. Process Fund Transfer                            |\n";
    cout << "|  6. View Customer Account Statement                  |\n";
    cout << "|  7. Generate Daily Transaction Report                |\n";
    cout << "|  8. Generate Branch Performance Report               |\n";
    cout << "|  9. Search Customer                                  |\n";
    cout << "| 10. Reset Customer PIN                               |\n";
    cout << "| 11. Logout                                           |\n";
    cout << "+------------------------------------------------------+\n";
}

void displayCustomerMenu() {
    cout << "\n+----------- CUSTOMER SELF-SERVICE MENU ----------------+\n";
    cout << "|  1. View Account Balance                             |\n";
    cout << "|  2. View Account Statement                           |\n";
    cout << "|  3. Deposit Funds                                    |\n";
    cout << "|  4. Withdraw Funds                                   |\n";
    cout << "|  5. Transfer Funds                                   |\n";
    cout << "|  6. Change PIN                                       |\n";
    cout << "|  7. View Recent Transactions                         |\n";
    cout << "|  8. Logout                                           |\n";
    cout << "+------------------------------------------------------+\n";
}

void displayAdminMenu() {
    cout << "\n+------------------- ADMIN PANEL -----------------------+\n";
    cout << "|  1. View System Status                               |\n";
    cout << "|  2. Generate Customer Summary Report                 |\n";
    cout << "|  3. Compare Branches                                 |\n";
    cout << "|  4. Create System Backup                             |\n";
    cout << "|  5. Display Teller Details (All Branches)            |\n";
    cout << "|  6. Change Teller Password                           |\n";
    cout << "|  7. Block / Unblock Teller                           |\n";
    cout << "|  8. Delete Teller                                    |\n";
    cout << "|  9. Back to Main Menu                                |\n";
    cout << "+------------------------------------------------------+\n";
}

void displayAllBranches() {
    clearScreen();
    cout << "\n+------------------- VIEW ALL BRANCHES -----------------+\n";
    
    try {
        auto& branches = bankingSystem.getBranches();
        
        if (branches.empty()) {
            cout << "No branches available.\n";
            pauseScreen();
            return;
        }

        for (size_t i = 0; i < branches.size(); i++) {
            cout << "\n[Branch " << (i + 1) << "]\n";
            branches[i].displayBranchDetails();
        }
    } catch (exception& e) {
        cerr << "ERROR: " << e.what() << endl;
    }
    
    pauseScreen();
}

// ==================== TELLER LOGIN ====================

void handleTellerLogin() {
    clearScreen();
    cout << "\n+------------------- TELLER LOGIN ----------------------+\n";

    try {
        string tellerID = getStringInput("Enter Teller ID");
        string password = getStringInput("Enter Password");

        // Attempt login
        bankingSystem.tellerLogin(tellerID, password);
        
        cout << "Login successful!\n";
        pauseScreen();

        // Enter teller operations loop
        handleTellerOperations(tellerID);

    } catch (AccountNotFoundException& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    } catch (AccountLockedException& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    } catch (InvalidPasswordException& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    } catch (InvalidPINException& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    } catch (exception& e) {
        cerr << "\nUNEXPECTED ERROR: " << e.what() << endl;
        pauseScreen();
    }
}

// ==================== CUSTOMER LOGIN ====================

void handleCustomerLogin() {
    clearScreen();
    cout << "\n+------------------ CUSTOMER LOGIN ---------------------+\n";

    try {
        // Required account number first so I can load the correct customer profile.
        string accountNumber = getStringInput("Enter Account Number (e.g., ACC-JNB-00001)");

        Account* account = bankingSystem.findAccount(accountNumber);

        // Up to 3 PIN attempts
        // Kept a local attempt counter so the login screen gives clear attempt feedback.
        int attempts = 0;
        bool loggedIn = false;

        while (attempts < 3 && !loggedIn) {
            string pin = getStringInput("Enter 5-digit PIN");
            try {
                account->verifyPIN(pin);
                loggedIn = true;
            } catch (AccountLockedException& e) {
                // Persisted immediately so lock state is not lost if the app closes now.
                cerr << "\nERROR: " << e.what() << endl;
                bankingSystem.persistAllDataToCSV();
                pauseScreen();
                return;
            } catch (InvalidPINException&) {
                attempts++;
                int remaining = 3 - attempts;
                if (remaining > 0) {
                    cerr << "\nIncorrect PIN. " << remaining << " attempt(s) remaining.\n";
                } else {
                    cerr << "\nYour account is temporarily locked. Please see a teller to reset, or use ATM, mobile app, or online banking once lockout expires.\n";
                    bankingSystem.persistAllDataToCSV();
                    pauseScreen();
                    return;
                }
            }
        }

        if (!loggedIn) return;

        clearScreen();
        cout << "\n+-------------------------------------------------------+\n";
        cout << "|           LOGIN SUCCESSFUL                           |\n";
        cout << "+-------------------------------------------------------+\n";
        cout << "  Welcome, " << account->getFullName() << "!\n";
        cout << "  Account: " << account->getAccountNumber() << "\n";
        cout << "  Type:    " << account->getAccountType() << "\n";
        cout << "  Balance: R" << fixed << setprecision(2) << account->getBalance() << "\n";
        pauseScreen();

        // Only opened the customer menu after successful PIN authentication.
        handleCustomerOperations(account);

    } catch (AccountNotFoundException& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    } catch (exception& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    }
}

// ==================== TELLER OPERATIONS ====================

void handleTellerOperations(const string& tellerID) {
    bool tellerLoggedIn = true;

    while (tellerLoggedIn) {
        clearScreen();
        displayTellerMenu(tellerID);
        
        try {
            int choice = getIntInput("Enter your choice");
            
            switch (choice) {
                case 1: {
                    // Register new customer
                    clearScreen();
                    cout << "\n+---------------- REGISTER NEW CUSTOMER ACCOUNT --------+\n";

                    try {
                        string firstName = getStringInput("Enter First Name");
                        string surname = getStringInput("Enter Surname");
                        string saID = getStringInput("Enter SA ID Number (13 digits)");
                        string dob = getStringInput("Enter Date of Birth (DD/MM/YYYY)");
                        string email = getStringInput("Enter Email Address");
                        string contact = getStringInput("Enter Contact Number (10 digits)");
                        string address = getStringInput("Enter Physical Address");
                        
                        cout << "\nAccount Types:\n1. Savings\n2. Cheque\n3. Fixed Deposit\n4. Student\n";
                        int accountTypeChoice = getIntInput("Select Account Type");
                        
                        string accountType;
                        double minBalance = 0;
                        
                        switch (accountTypeChoice) {
                            case 1:
                                accountType = "Savings";
                                minBalance = 500.0;
                                break;
                            case 2:
                                accountType = "Cheque";
                                minBalance = 100.0;
                                break;
                            case 3:
                                accountType = "Fixed Deposit";
                                minBalance = 1000.0;
                                break;
                            case 4:
                                accountType = "Student";
                                minBalance = 50.0;
                                break;
                            default:
                                throw InvalidInputException("Invalid account type");
                        }

                        cout << "\nMinimum Initial Balance: R" << fixed << setprecision(2) << minBalance << endl;
                        double initialBalance = getDoubleInput("Enter Initial Deposit Amount");

                        if (initialBalance < minBalance) {
                            throw InvalidInputException("Initial balance below minimum for this account type");
                        }

                        // Create account
                        Account* newAccount = bankingSystem.createAccount(
                            accountType, firstName, surname, saID, dob,
                            email, contact, address, initialBalance
                        );

                        pauseScreen();

                    } catch (InvalidInputException& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 2: {
                    // View customer details
                    clearScreen();
                    cout << "\n+------------------ VIEW CUSTOMER DETAILS --------------+\n";

                    try {
                        string accountNumber = getStringInput("Enter Account Number");
                        Account* account = bankingSystem.findAccountForCurrentTeller(accountNumber);

                        if (account) {
                            account->displayAccountDetails();
                        }
                        pauseScreen();

                    } catch (AccountNotFoundException& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 3: {
                    // Process deposit
                    clearScreen();
                    cout << "\n+--------------------- PROCESS DEPOSIT -----------------+\n";

                    try {
                        string accountNumber = getStringInput("Enter Account Number");
                        double amount = getDoubleInput("Enter Deposit Amount (R)");

                        bankingSystem.processDeposit(accountNumber, amount);
                        cout << "\nDeposit completed successfully.\n";
                        pauseScreen();

                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 4: {
                    // Process withdrawal
                    clearScreen();
                    cout << "\n+------------------- PROCESS WITHDRAWAL ----------------+\n";

                    try {
                        string accountNumber = getStringInput("Enter Account Number");
                        double amount = getDoubleInput("Enter Withdrawal Amount (R)");
                        string pin = getStringInput("Enter Customer PIN (for verification)");

                        bankingSystem.processWithdrawal(accountNumber, amount, pin);
                        cout << "\nWithdrawal completed successfully.\n";
                        pauseScreen();

                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 5: {
                    // Process transfer
                    clearScreen();
                    cout << "\n+------------------ PROCESS FUND TRANSFER --------------+\n";

                    try {
                        string fromAccount = getStringInput("Enter Source Account Number");
                        string toAccount = getStringInput("Enter Destination Account Number");
                        double amount = getDoubleInput("Enter Transfer Amount (R)");
                        string pin = getStringInput("Enter Customer PIN (for verification)");

                        bankingSystem.processTransfer(fromAccount, toAccount, amount, pin);
                        cout << "\nTransfer completed successfully.\n";
                        pauseScreen();

                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 6: {
                    // View account statement
                    clearScreen();
                    cout << "\n+--------------- CUSTOMER ACCOUNT STATEMENT ------------+\n";

                    try {
                        string accountNumber = getStringInput("Enter Account Number");
                        Account* account = bankingSystem.findAccountForCurrentTeller(accountNumber);

                        if (account) {
                            cout << account->getAccountStatement();
                            account->displayTransactions(1000);
                        }
                        pauseScreen();

                    } catch (AccountNotFoundException& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 7: {
                    // Generate daily transaction report
                    clearScreen();
                    cout << bankingSystem.generateDailyTransactionReport();
                    pauseScreen();
                    break;
                }

                case 8: {
                    // Generate branch performance report
                    clearScreen();
                    cout << bankingSystem.generateBranchPerformanceReport();
                    pauseScreen();
                    break;
                }

                case 9: {
                    // Search customer
                    clearScreen();
                    cout << "\n+--------------------- SEARCH CUSTOMER -----------------+\n";

                    try {
                        string searchTerm = getStringInput("Enter Customer Name or Account Number");

                        // Try as account number first
                        try {
                            Account* account = bankingSystem.findAccountForCurrentTeller(searchTerm);
                            cout << "\n--- Search Result ---\n";
                            account->displayAccountDetails();
                        } catch (AccountNotFoundException&) {
                            // Try as name
                            auto results = bankingSystem.searchByCustomerName(searchTerm);
                            
                            if (results.empty()) {
                                cout << "No customers found.\n";
                            } else {
                                cout << "\nFound " << results.size() << " customer(s):\n\n";
                                for (size_t i = 0; i < results.size(); i++) {
                                    cout << "[" << (i + 1) << "] " << results[i]->getAccountNumber() 
                                         << " - " << results[i]->getFullName() 
                                         << " (Balance: R" << fixed << setprecision(2) 
                                         << results[i]->getBalance() << ")\n";
                                }
                            }
                        }
                        pauseScreen();

                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 10: {
                    // Reset customer PIN
                    clearScreen();
                    cout << "\n+------------------- RESET CUSTOMER PIN -----------------+\n";

                    try {
                        string accountNumber = getStringInput("Enter Account Number");

                        cout << "\n1. Auto-generate new PIN\n";
                        cout << "2. Enter PIN manually\n";
                        int resetChoice = getIntInput("Select option");

                        if (resetChoice == 1) {
                            string generatedPin = bankingSystem.resetCustomerPINAuto(accountNumber);
                            cout << "\nPIN reset successful. New PIN (show once): " << generatedPin << "\n";
                        } else if (resetChoice == 2) {
                            string newPin = getStringInput("Enter new 5-digit PIN");
                            bankingSystem.resetCustomerPINManual(accountNumber, newPin);
                            cout << "\nPIN reset successful.\n";
                        } else {
                            cout << "Invalid option selected.\n";
                        }

                        pauseScreen();
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 11: {
                    // Logout
                    bankingSystem.tellerLogout();
                    cout << "\nYou have been logged out successfully.\n";
                    pauseScreen();
                    tellerLoggedIn = false;
                    break;
                }

                default:
                    cout << "Invalid choice. Please try again.\n";
                    pauseScreen();
            }

        } catch (exception& e) {
            cerr << "ERROR: " << e.what() << endl;
            pauseScreen();
        }
    }
}

// ==================== CUSTOMER OPERATIONS ====================

void handleCustomerOperations(Account* account) {
    bool customerLoggedIn = true;

    while (customerLoggedIn) {
        clearScreen();
        displayCustomerMenu();
        cout << "  Logged in as: " << account->getFullName()
             << " | " << account->getAccountNumber()
             << " | Balance: R" << fixed << setprecision(2) << account->getBalance() << "\n";

        try {
            int choice = getIntInput("Enter your choice");

            switch (choice) {

                case 1: {
                    // View account balance
                    // Quick balance/status check before transactions.
                    clearScreen();
                    cout << "\n+-------------------- ACCOUNT BALANCE ------------------+\n";
                    cout << "  Account Number : " << account->getAccountNumber() << "\n";
                    cout << "  Account Holder : " << account->getFullName() << "\n";
                    cout << "  Account Type   : " << account->getAccountType() << "\n";
                    cout << "  Current Balance: R" << fixed << setprecision(2) << account->getBalance() << "\n";
                    cout << "  Status         : " << (account->getIsLocked() ? "LOCKED" : "ACTIVE") << "\n";
                    cout << "+-------------------------------------------------------+\n";
                    pauseScreen();
                    break;
                }

                case 2: {
                    // View account statement
                    // Full statement view with detailed transactions.
                    clearScreen();
                    cout << "\n+--------------- ACCOUNT STATEMENT ---------------------+\n";
                    cout << account->getAccountStatement();
                    account->displayTransactions(1000);
                    pauseScreen();
                    break;
                }

                case 3: {
                    // Deposit funds
                    // Routed through SystemManager for centralized validation and persistence.
                    clearScreen();
                    cout << "\n+-------------------- DEPOSIT FUNDS --------------------+\n";
                    try {
                        double amount = getDoubleInput("Enter deposit amount (R)");
                        bankingSystem.processDeposit(account->getAccountNumber(), amount);
                        cout << "  New Balance: R" << fixed << setprecision(2) << account->getBalance() << "\n";
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                    }
                    pauseScreen();
                    break;
                }

                case 4: {
                    // Withdraw funds
                    // Re-confirmed PIN here because withdrawal is a high-risk operation.
                    clearScreen();
                    cout << "\n+------------------- WITHDRAW FUNDS --------------------+\n";
                    try {
                        double amount = getDoubleInput("Enter withdrawal amount (R)");
                        string pin = getStringInput("Enter PIN to confirm");
                        bankingSystem.processWithdrawal(account->getAccountNumber(), amount, pin);
                        cout << "  New Balance: R" << fixed << setprecision(2) << account->getBalance() << "\n";
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                    }
                    pauseScreen();
                    break;
                }

                case 5: {
                    // Transfer funds
                    // Required destination and PIN in one secure flow.
                    clearScreen();
                    cout << "\n+------------------- TRANSFER FUNDS --------------------+\n";
                    try {
                        string destAccount = getStringInput("Enter destination account number");
                        double amount = getDoubleInput("Enter transfer amount (R)");
                        string pin = getStringInput("Enter PIN to confirm");
                        bankingSystem.processTransfer(account->getAccountNumber(), destAccount, amount, pin);
                        cout << "  New Balance: R" << fixed << setprecision(2) << account->getBalance() << "\n";
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                    }
                    pauseScreen();
                    break;
                }

                case 6: {
                    // Change PIN
                    // Validated current/new/confirm PIN before saving.
                    clearScreen();
                    cout << "\n+---------------------- CHANGE PIN ---------------------+\n";
                    try {
                        string currentPin = getStringInput("Enter current PIN");
                        string newPin     = getStringInput("Enter new 5-digit PIN");
                        string confirmPin = getStringInput("Confirm new PIN");

                        if (newPin != confirmPin) {
                            cerr << "\nERROR: PINs do not match.\n";
                        } else {
                            account->changePIN(currentPin, newPin);
                            bankingSystem.persistAllDataToCSV();
                            cout << "\nPIN changed successfully.\n";
                        }
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                    }
                    pauseScreen();
                    break;
                }

                case 7: {
                    // View recent transactions
                    // Kept this lightweight view for quick customer audit checks.
                    clearScreen();
                    cout << "\n+--------------- RECENT TRANSACTIONS -------------------+\n";
                    account->displayTransactions(10);
                    pauseScreen();
                    break;
                }

                case 8: {
                    // Logout
                    cout << "\nGoodbye, " << account->getFullName() << ". You have been logged out.\n";
                    pauseScreen();
                    customerLoggedIn = false;
                    break;
                }

                default:
                    cout << "Invalid choice. Please try again.\n";
                    pauseScreen();
            }

        } catch (exception& e) {
            cerr << "ERROR: " << e.what() << endl;
            pauseScreen();
        }
    }
}

// ==================== ADMIN OPERATIONS ====================

void handleAdminOperations() {
    clearScreen();
    cout << "\n+---------------- CTO ADMIN AUTHENTICATION -------------+\n";

    string adminName = getStringInput("Enter Admin Full Name");
    string adminPassword = getStringInput("Enter Admin Password");

    if (adminName != "Deshawn Ndlovu" || adminPassword != "HeadCTO179$") {
        cerr << "\nERROR: Unauthorized access. Admin panel restricted to CTO.\n";
        pauseScreen();
        return;
    }

    bool adminMenu = true;

    while (adminMenu) {
        clearScreen();
        displayAdminMenu();

        try {
            int choice = getIntInput("Enter your choice");

            switch (choice) {
                case 1: {
                    // System status
                    clearScreen();
                    bankingSystem.displaySystemStatus();
                    pauseScreen();
                    break;
                }

                case 2: {
                    // Customer summary
                    clearScreen();
                    cout << bankingSystem.generateCustomerSummary();
                    pauseScreen();
                    break;
                }

                case 3: {
                    // Compare branches
                    clearScreen();
                    cout << "\n+------------------- BRANCH COMPARISON -----------------+\n";

                    try {
                        auto& branches = bankingSystem.getBranches();
                        
                        if (branches.size() < 2) {
                            cout << "Need at least 2 branches to compare.\n";
                        } else {
                            for (size_t i = 0; i < branches.size(); i++) {
                                cout << "[" << (i + 1) << "] " << branches[i].getBranchCode() 
                                     << " - " << branches[i].getBranchName() << endl;
                            }

                            int branch1 = getIntInput("Select first branch") - 1;
                            int branch2 = getIntInput("Select second branch") - 1;

                            if (branch1 >= 0 && branch1 < (int)branches.size() &&
                                branch2 >= 0 && branch2 < (int)branches.size() &&
                                branch1 != branch2) {
                                cout << branches[branch1].compareBranches(branches[branch2]);
                            } else {
                                cout << "Invalid selection.\n";
                            }
                        }
                        pauseScreen();

                    } catch (exception& e) {
                        cerr << "ERROR: " << e.what() << endl;
                        pauseScreen();
                    }
                    break;
                }

                case 4: {
                    // Create backup
                    clearScreen();
                    cout << "\n+------------------ CREATE SYSTEM BACKUP ---------------+\n";

                    try {
                        FileManager::createSystemBackup();
                        cout << "\nBackup created successfully.\n";
                    } catch (FileIOException& e) {
                        cerr << "ERROR: " << e.what() << endl;
                    }
                    pauseScreen();
                    break;
                }

                case 5: {
                    // Display teller details + edit name/ID/branch
                    bool tellerViewMenu = true;
                    while (tellerViewMenu) {
                        clearScreen();
                        cout << "\n+--------------- TELLER DETAILS (ALL BRANCHES) ---------+\n";

                        auto& tellers = bankingSystem.getTellers();
                        if (tellers.empty()) {
                            cout << "No teller records available.\n";
                            pauseScreen();
                            break;
                        }

                        for (size_t i = 0; i < tellers.size(); i++) {
                            const Teller& teller = tellers[i];
                            cout << "\n[" << (i + 1) << "] Teller ID: " << teller.getTellerID() << "\n";
                            cout << "    Name:       " << teller.getFullName() << "\n";
                            cout << "    Branch:     " << teller.getBranchCode() << "\n";
                            cout << "    Password:   " << teller.getPasswordPlain() << "\n";
                            cout << "    Status:     " << (teller.getIsActive() ? "ACTIVE" : "INACTIVE") << "\n";
                            cout << "    Locked:     " << (teller.getIsLocked() ? "YES" : "NO") << "\n";
                            cout << "    Last Login: " << teller.getLastLogin() << "\n";
                            cout << "    Join Date:  " << teller.getJoinDate() << "\n";
                        }

                        cout << "\n+-------------------------------------------------------+\n";
                        cout << "|  1. Edit Teller Name                                 |\n";
                        cout << "|  2. Edit Teller ID                                   |\n";
                        cout << "|  3. Edit Teller Branch                               |\n";
                        cout << "|  4. Back                                             |\n";
                        cout << "+-------------------------------------------------------+\n";

                        int subChoice = getIntInput("Select Option");

                        switch (subChoice) {
                            case 1: {
                                try {
                                    string tellerID = getStringInput("Enter Teller ID to rename");
                                    string newName  = getStringInput("Enter New Full Name");
                                    bankingSystem.adminRenameTeller(tellerID, newName);
                                    cout << "\nTeller name updated successfully.\n";
                                } catch (exception& e) {
                                    cerr << "\nERROR: " << e.what() << endl;
                                }
                                pauseScreen();
                                break;
                            }
                            case 2: {
                                try {
                                    string oldID = getStringInput("Enter Current Teller ID");
                                    string newID = getStringInput("Enter New Teller ID");
                                    bankingSystem.adminChangeTellerID(oldID, newID);
                                    cout << "\nTeller ID updated successfully.\n";
                                } catch (exception& e) {
                                    cerr << "\nERROR: " << e.what() << endl;
                                }
                                pauseScreen();
                                break;
                            }
                            case 3: {
                                try {
                                    string tellerID  = getStringInput("Enter Teller ID");
                                    string newBranch = getStringInput("Enter New Branch Code");
                                    bankingSystem.adminChangeTellerBranch(tellerID, newBranch);
                                    cout << "\nTeller branch updated successfully.\n";
                                } catch (exception& e) {
                                    cerr << "\nERROR: " << e.what() << endl;
                                }
                                pauseScreen();
                                break;
                            }
                            case 4:
                                tellerViewMenu = false;
                                break;
                            default:
                                cout << "Invalid choice.\n";
                                pauseScreen();
                        }
                    }
                    break;
                }

                case 6: {
                    // Change teller password
                    clearScreen();
                    cout << "\n+---------------- CHANGE TELLER PASSWORD ---------------+\n";

                    try {
                        string tellerID = getStringInput("Enter Teller ID");
                        string newPassword = getStringInput("Enter New Password");
                        bankingSystem.adminChangeTellerPassword(tellerID, newPassword);
                        cout << "\nTeller password updated successfully.\n";
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                    }

                    pauseScreen();
                    break;
                }

                case 7: {
                    // Block/unblock teller
                    clearScreen();
                    cout << "\n+----------------- BLOCK / UNBLOCK TELLER --------------+\n";

                    try {
                        string tellerID = getStringInput("Enter Teller ID");
                        cout << "\n1. Block Teller\n";
                        cout << "2. Unblock Teller\n";
                        int action = getIntInput("Select Action");

                        if (action == 1) {
                            bankingSystem.adminBlockTeller(tellerID);
                            cout << "\nTeller blocked successfully.\n";
                        } else if (action == 2) {
                            bankingSystem.adminUnblockTeller(tellerID);
                            cout << "\nTeller unblocked successfully.\n";
                        } else {
                            cout << "Invalid selection.\n";
                        }
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                    }

                    pauseScreen();
                    break;
                }

                case 8: {
                    // Delete teller
                    clearScreen();
                    cout << "\n+--------------------- DELETE TELLER -------------------+\n";

                    try {
                        string tellerID = getStringInput("Enter Teller ID to Delete");
                        string confirm = getStringInput("Type DELETE to confirm");

                        if (confirm == "DELETE") {
                            bankingSystem.adminDeleteTeller(tellerID);
                            cout << "\nTeller deleted successfully.\n";
                        } else {
                            cout << "Delete cancelled.\n";
                        }
                    } catch (exception& e) {
                        cerr << "\nERROR: " << e.what() << endl;
                    }

                    pauseScreen();
                    break;
                }

                case 9: {
                    // Back to main menu
                    adminMenu = false;
                    break;
                }

                default:
                    cout << "Invalid choice. Please try again.\n";
                    pauseScreen();
            }

        } catch (exception& e) {
            cerr << "ERROR: " << e.what() << endl;
            pauseScreen();
        }
    }
}

// ==================== UTILITY FUNCTIONS ====================

string getStringInput(const string& prompt) {
    string input;
    
    while (true) {
        cout << prompt << ": ";
        getline(cin, input);
        
        // Removes leading/trailing whitespace
        if (!input.empty() && input.find_first_not_of(" \t\n\r") != string::npos) {
            return input;
        }
        
        cout << "Invalid input. Please try again.\n";
    }
}

double getDoubleInput(const string& prompt) {
    while (true) {
        cout << prompt << ": R";
        string input;
        getline(cin, input);
        
        if (input.empty()) {
            cout << "Invalid input. Enter numbers only (no commas or periods).\n";
            continue;
        }

        bool digitsOnly = true;
        for (char c : input) {
            if (!isdigit(static_cast<unsigned char>(c))) {
                digitsOnly = false;
                break;
            }
        }

        if (!digitsOnly) {
            cout << "Invalid input. Enter numbers only (no commas or periods).\n";
            continue;
        }

        try {
            long long value = stoll(input);
            if (value <= 0) {
                cout << "Amount must be positive. Please try again.\n";
                continue;
            }
            return static_cast<double>(value);
        } catch (exception&) {
            cout << "Amount too large. Please try again.\n";
        }
    }
}

int getIntInput(const string& prompt) {
    int value;
    
    while (true) {
        cout << prompt << ": ";
        
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        } else {
            cout << "Invalid input. Please enter a valid number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }
}

void pauseScreen() {
    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}
