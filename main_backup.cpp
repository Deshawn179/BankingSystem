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
void handleCustomerOperations();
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
    cout << "| 10. Logout                                           |\n";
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
    cout << "|  5. Display Test Teller Credentials                  |\n";
    cout << "|  6. Back to Main Menu                                |\n";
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
        string accountNumber = getStringInput("Enter Account Number (e.g., ACC-JNB-00001)");
        string pin = getStringInput("Enter 5-digit PIN");

        // Find account
        Account* account = bankingSystem.findAccount(accountNumber);
        
        if (!account) {
            throw AccountNotFoundException(accountNumber);
        }

        // Verify PIN
        account->verifyPIN(pin);
        
        cout << "\nLogin successful!\n";
        cout << "Welcome, " << account->getFullName() << "!\n";
        pauseScreen();

        // Enter customer operations menu
        handleCustomerOperations();

    } catch (AccountNotFoundException& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    } catch (InvalidPINException& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    } catch (AccountLockedException& e) {
        cerr << "\nERROR: " << e.what() << endl;
        pauseScreen();
    } catch (exception& e) {
        cerr << "\nUNEXPECTED ERROR: " << e.what() << endl;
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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      REGISTER NEW CUSTOMER ACCOUNT                     ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      VIEW CUSTOMER DETAILS                             ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

                    try {
                        string accountNumber = getStringInput("Enter Account Number");
                        Account* account = bankingSystem.findAccount(accountNumber);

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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      PROCESS DEPOSIT                                   ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      PROCESS WITHDRAWAL                                ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      PROCESS FUND TRANSFER                             ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      CUSTOMER ACCOUNT STATEMENT                        ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

                    try {
                        string accountNumber = getStringInput("Enter Account Number");
                        Account* account = bankingSystem.findAccount(accountNumber);

                        if (account) {
                            cout << account->getAccountStatement();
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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      SEARCH CUSTOMER                                   ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

                    try {
                        string searchTerm = getStringInput("Enter Customer Name or Account Number");

                        // Try as account number first
                        try {
                            Account* account = bankingSystem.findAccount(searchTerm);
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

void handleCustomerOperations() {
    // Note: In production, we would need customer login session
    // For now, this is a placeholder showing the menu structure
    cout << "\nNote: Customer self-service operations would be implemented here.\n";
    cout << "Customers typically access via ATM, mobile app, or internet banking.\n";
    cout << "For demonstration, customers can perform transactions through tellers.\n";
    pauseScreen();
}

// ==================== ADMIN OPERATIONS ====================

void handleAdminOperations() {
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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      BRANCH COMPARISON                                 ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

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
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      CREATE SYSTEM BACKUP                              ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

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
                    // Display test credentials
                    clearScreen();
                    cout << "\n╔════════════════════════════════════════════════════════╗\n";
                    cout <<   "║      TEST TELLER CREDENTIALS                           ║\n";
                    cout <<   "╚════════════════════════════════════════════════════════╝\n";

                    cout << "\n--- Default Test Tellers ---\n\n";
                    cout << "Teller ID: T001\n";
                    cout << "Name: Alice Cooper\n";
                    cout << "Password: TellerPass123\n";
                    cout << "Branch: JNB\n\n";

                    cout << "Teller ID: T002\n";
                    cout << "Name: Bob Williams\n";
                    cout << "Password: BobPass456\n";
                    cout << "Branch: JNB\n\n";

                    cout << "Teller ID: T003\n";
                    cout << "Name: Carol Davis\n";
                    cout << "Password: CarolPass789\n";
                    cout << "Branch: CPT\n\n";

                    cout << "Teller ID: T004\n";
                    cout << "Name: David Miller\n";
                    cout << "Password: DavidPass101\n";
                    cout << "Branch: DBN\n";

                    pauseScreen();
                    break;
                }

                case 6: {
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
    double value;
    
    while (true) {
        cout << prompt << ": R";
        
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            
            if (value > 0) {
                return value;
            } else {
                cout << "Amount must be positive. Please try again.\n";
            }
        } else {
            cout << "Invalid input. Please enter a valid amount.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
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
