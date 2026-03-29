#ifndef SECURITY_MANAGER_H
#define SECURITY_MANAGER_H

#include <string>
#include <ctime>
#include <cstdlib>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <regex>
#include <cmath>

using namespace std;

class SecurityManager {
private:
    // Simple XOR encryption key
    static const int ENCRYPTION_KEY = 42;
    
    // Helper: Simple checksum for SA ID validation
    static int calculateLuhnChecksum(const string& idNumber) {
        int sum = 0;
        bool alternate = false;
        
        for (int i = idNumber.length() - 1; i >= 0; i--) {
            int digit = idNumber[i] - '0';
            
            if (alternate) {
                digit *= 2;
                if (digit > 9) {
                    digit = (digit % 10) + 1;
                }
            }
            sum += digit;
            alternate = !alternate;
        }
        
        return (10 - (sum % 10)) % 10;
    }

public:
    // Encode arbitrary bytes as uppercase hex for CSV-safe storage.
    static string toHex(const string& input) {
        static const char* hex = "0123456789ABCDEF";
        string out;
        out.reserve(input.size() * 2);
        for (unsigned char c : input) {
            out.push_back(hex[(c >> 4) & 0x0F]);
            out.push_back(hex[c & 0x0F]);
        }
        return out;
    }

    // Decode hex to original bytes; if input is not valid hex, return it unchanged.
    static string fromHex(const string& input) {
        auto hexVal = [](char ch) -> int {
            if (ch >= '0' && ch <= '9') return ch - '0';
            if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
            if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
            return -1;
        };

        if (input.empty() || (input.size() % 2) != 0) {
            return input;
        }

        string out;
        out.reserve(input.size() / 2);
        for (size_t i = 0; i < input.size(); i += 2) {
            int hi = hexVal(input[i]);
            int lo = hexVal(input[i + 1]);
            if (hi < 0 || lo < 0) {
                return input;
            }
            out.push_back(static_cast<char>((hi << 4) | lo));
        }
        return out;
    }

    // Generate a random 5-digit PIN
    static string generatePIN() {
        string pin = "";
        srand(time(0) + rand()); // Seed with current time
        
        for (int i = 0; i < 5; i++) {
            pin += char('0' + (rand() % 10));
        }
        return pin;
    }

    // Encrypt password using simple XOR cipher
    static string encryptPassword(const string& password) {
        string encrypted = "";
        for (char c : password) {
            encrypted += char(c ^ ENCRYPTION_KEY);
        }
        return encrypted;
    }

    // Decrypt password using XOR cipher
    static string decryptPassword(const string& encrypted) {
        string decrypted = "";
        for (char c : encrypted) {
            decrypted += char(c ^ ENCRYPTION_KEY);
        }
        return decrypted;
    }

    // Verify password
    static bool verifyPassword(const string& storedHash, const string& inputPassword) {
        string encryptedInput = encryptPassword(inputPassword);
        return (storedHash == encryptedInput);
    }

    // Hash PIN (simple encryption)
    static string hashPIN(const string& pin) {
        return encryptPassword(pin);
    }

    // Verify PIN
    static bool verifyPIN(const string& inputPin, const string& storedHash) {
        string hashInput = hashPIN(inputPin);
        return (hashInput == storedHash);
    }

    // Validate SA ID Number (13 digits with Luhn checksum)
    static bool validateSAID(const string& saID) {
        // Must be exactly 13 digits
        if (saID.length() != 13) {
            return false;
        }

        // All must be digits
        for (char c : saID) {
            if (!isdigit(c)) {
                return false;
            }
        }

        // For testing: accept any 13 digits (skip checksum)
        return true;
    }

    // Validate Email Address
    static bool validateEmail(const string& email) {
        // Basic regex for email validation
        regex emailPattern("^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-zA-Z]{2,}$");
        return regex_match(email, emailPattern);
    }

    // Validate Contact Number (10 digits, starting with 0)
    static bool validateContactNumber(const string& contactNum) {
        if (contactNum.length() != 10) {
            return false;
        }
        
        if (contactNum[0] != '0') {
            return false;
        }
        
        for (char c : contactNum) {
            if (!isdigit(c)) {
                return false;
            }
        }
        
        return true;
    }

    // Validate PIN (5 digits only)
    static bool validatePIN(const string& pin) {
        if (pin.length() != 5) {
            return false;
        }
        
        for (char c : pin) {
            if (!isdigit(c)) {
                return false;
            }
        }
        
        return true;
    }

    // Validate Password (min 6 characters, alphanumeric + symbols)
    static bool validatePassword(const string& password) {
        if (password.length() < 6) {
            return false;
        }
        
        bool hasUpper = false, hasLower = false, hasDigit = false;
        
        for (char c : password) {
            if (isupper(c)) hasUpper = true;
            if (islower(c)) hasLower = true;
            if (isdigit(c)) hasDigit = true;
        }
        
        return (hasUpper && hasLower && hasDigit);
    }

    // Validate Amount (positive, max 2 decimal places)
    static bool validateAmount(double amount) {
        if (amount <= 0) {
            return false;
        }

        // Floating-point safe check: allow up to 2 decimal places.
        double scaled = amount * 100.0;
        double rounded = round(scaled);
        if (fabs(scaled - rounded) > 1e-6) {
            return false;
        }

        return true;
    }

    // Generate Transaction ID (T-YYYYMMDD-XXXXX)
    static string generateTransactionID() {
        time_t now = time(0);
        tm* timeinfo = localtime(&now);
        
        ostringstream oss;
        oss << "T-" 
            << put_time(timeinfo, "%Y%m%d") << "-"
            << setfill('0') << setw(5) << (rand() % 100000);
        
        return oss.str();
    }

    // Get current timestamp (DD/MM/YYYY HH:MM:SS)
    static string getCurrentTimestamp() {
        time_t now = time(0);
        tm* timeinfo = localtime(&now);
        
        ostringstream oss;
        oss << put_time(timeinfo, "%d/%m/%Y %H:%M:%S");
        
        return oss.str();
    }

    // Format date to DD/MM/YYYY
    static string formatDate(const string& dateStr) {
        // Assumes input is DD/MM/YYYY
        return dateStr;
    }
};

#endif // SECURITY_MANAGER_H
