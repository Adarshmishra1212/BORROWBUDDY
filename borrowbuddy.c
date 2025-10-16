#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <stdbool.h>

#define MAX_USERS 100
#define MAX_NAME_LEN 50
#define MAX_UPI_LEN 20
#define PAN_LEN 11  // 10 chars + null terminator
#define MAX_TRANSACTION_HISTORY 5000
#define MAX_LOAN_AMOUNT 100000.0
#define MIN_LOAN_AMOUNT 1000.0
#define PENALTY_RATE 0.02
#define MAX_PENALTIES 3

typedef struct {
    char name[MAX_NAME_LEN];
    char upiID[MAX_UPI_LEN];
    char panCard[PAN_LEN];
    double balance;
    double loanAmount;
    time_t repaymentDeadline;
    int penalties;
    double cashback;
    char transactionHistory[MAX_TRANSACTION_HISTORY];
    bool isActive;
} User;

User users[MAX_USERS];
int userCount = 0;

// Function prototypes
bool isValidPAN(const char* pan);
bool isValidUPI(const char* upi);
bool isValidName(const char* name);
void clearInputBuffer(void);
int findUserByPAN(const char* pan);
int findUserByUPI(const char* upi);
void addTransaction(User* user, const char* transaction);
void saveUsersToFile(void);
void loadUsersFromFile(void);

bool isValidPAN(const char* pan) {
    if (strlen(pan) != 10) return false;
    
    // First 5 characters should be letters
    for (int i = 0; i < 5; i++) {
        if (!isalpha(pan[i])) return false;
    }
    
    // Next 4 characters should be numbers
    for (int i = 5; i < 9; i++) {
        if (!isdigit(pan[i])) return false;
    }
    
    // Last character should be a letter
    return isalpha(pan[9]);
}

bool isValidUPI(const char* upi) {
    if (strlen(upi) < 5 || strlen(upi) >= MAX_UPI_LEN) return false;
    
    // Check for @ symbol
    const char* atSymbol = strchr(upi, '@');
    if (!atSymbol) return false;
    
    // Verify there's content before and after @
    if (atSymbol == upi || *(atSymbol + 1) == '\0') return false;
    
    return true;
}

bool isValidName(const char* name) {
    if (strlen(name) < 2 || strlen(name) >= MAX_NAME_LEN) return false;
    
    for (int i = 0; name[i]; i++) {
        if (!isalpha(name[i]) && name[i] != ' ') return false;
    }
    
    return true;
}

void clearInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int findUserByPAN(const char* pan) {
    for (int i = 0; i < userCount; i++) {
        if (users[i].isActive && strcmp(users[i].panCard, pan) == 0) {
            return i;
        }
    }
    return -1;
}

int findUserByUPI(const char* upi) {
    for (int i = 0; i < userCount; i++) {
        if (users[i].isActive && strcmp(users[i].upiID, upi) == 0) {
            return i;
        }
    }
    return -1;
}
// Update just the addTransaction function - rest of the code remains the same

void addTransaction(User* user, const char* transaction) {
    time_t now = time(NULL);
    char timestamp[26];
    
    // Use ctime instead of ctime_r for better compatibility
    char* timeStr = ctime(&now);
    if (timeStr) {
        strncpy(timestamp, timeStr, 24);  // Copy without newline
        timestamp[24] = '\0';  // Ensure null termination
    } else {
        // Fallback if ctime fails
        strcpy(timestamp, "Unknown Time");
    }
    
    char newTransaction[100];
    snprintf(newTransaction, sizeof(newTransaction), "[%s] %s\n", timestamp, transaction);
    
    // Check if adding new transaction would exceed buffer
    if (strlen(user->transactionHistory) + strlen(newTransaction) >= MAX_TRANSACTION_HISTORY) {
        // Remove oldest transactions to make space
        char* newlinePos = strchr(user->transactionHistory + 100, '\n');
        if (newlinePos) {
            memmove(user->transactionHistory, newlinePos + 1, 
                    strlen(newlinePos + 1) + 1);
        }
    }
    
    strcat(user->transactionHistory, newTransaction);
}

void registerUser(void) {
    if (userCount >= MAX_USERS) {
        printf("Error: User limit reached!\n");
        return;
    }

    User newUser = {0};  // Initialize all fields to 0/NULL
    newUser.isActive = true;
    
    printf("Enter Name (letters and spaces only): ");
    clearInputBuffer();
    if (fgets(newUser.name, MAX_NAME_LEN, stdin) == NULL) {
        printf("Error reading name!\n");
        return;
    }
    newUser.name[strcspn(newUser.name, "\n")] = 0;  // Remove newline
    
    if (!isValidName(newUser.name)) {
        printf("Invalid name format!\n");
        return;
    }
    
    printf("Enter UPI ID: ");
    scanf("%19s", newUser.upiID);
    if (!isValidUPI(newUser.upiID)) {
        printf("Invalid UPI ID format! Must contain @ symbol.\n");
        return;
    }
    
    if (findUserByUPI(newUser.upiID) != -1) {
        printf("Error: UPI ID already registered!\n");
        return;
    }
    
    printf("Enter PAN Card Number (Format: ABCDE1234F): ");
    scanf("%10s", newUser.panCard);
    if (!isValidPAN(newUser.panCard)) {
        printf("Invalid PAN card format!\n");
        register;
    }
    
    if (findUserByPAN(newUser.panCard) != -1) {
        printf("Error: PAN already registered!\n");
        return;
    }

    users[userCount++] = newUser;
    addTransaction(&users[userCount-1], "Account Created");
    saveUsersToFile();
    printf("User registered successfully!\n");
}

void displayUserDetails(int userId) {
    if (userId < 0 || userId >= userCount || !users[userId].isActive) {
        printf("Error: Invalid User ID\n");
        return;
    }

    User user = users[userId];
    printf("\n=== User Details ===\n");
    printf("Name: %s\n", user.name);
    printf("UPI ID: %s\n", user.upiID);
    printf("PAN Card: %s\n", user.panCard);
    printf("Balance: ₹%.2f\n", user.balance);
    printf("Loan Amount: ₹%.2f\n", user.loanAmount);
    printf("Penalties: %d\n", user.penalties);
    printf("Cashback: ₹%.2f\n", user.cashback);
    
    if (user.loanAmount > 0) {
        time_t now = time(NULL);
        double daysLeft = difftime(user.repaymentDeadline, now) / (24 * 60 * 60);
        printf("Days until loan due: %.1f\n", daysLeft);
    }
    
    printf("\nTransaction History:\n%s\n", user.transactionHistory);
}

void applyLoan(int userId) {
    if (userId < 0 || userId >= userCount || !users[userId].isActive) {
        printf("Error: Invalid User ID\n");
        return;
    }

    User *user = &users[userId];
    
    if (user->loanAmount > 0) {
        printf("Error: Existing loan must be repaid first!\n");
        return;
    }
    
    if (user->penalties >= MAX_PENALTIES) {
        printf("Error: Cannot apply for new loan due to excessive penalties!\n");
        return;
    }

    double loanAmount;
    printf("Enter Loan Amount (₹%.2f - ₹%.2f): ", MIN_LOAN_AMOUNT, MAX_LOAN_AMOUNT);
    scanf("%lf", &loanAmount);
    
    if (loanAmount < MIN_LOAN_AMOUNT || loanAmount > MAX_LOAN_AMOUNT) {
        printf("Error: Invalid loan amount!\n");
        return;
    }
    
    user->loanAmount = loanAmount;
    user->balance += loanAmount;
    user->repaymentDeadline = time(NULL) + (30 * 24 * 60 * 60);  // 30 days

    char transaction[100];
    snprintf(transaction, sizeof(transaction), "Loan Applied: ₹%.2f", loanAmount);
    addTransaction(user, transaction);
    
    saveUsersToFile();
    printf("Loan of ₹%.2f applied successfully!\n", loanAmount);
}

void repayLoan(int userId) {
    if (userId < 0 || userId >= userCount || !users[userId].isActive) {
        printf("Error: Invalid User ID\n");
        return;
    }

    User *user = &users[userId];
    
    if (user->loanAmount <= 0) {
        printf("No active loan to repay!\n");
        return;
    }

    double repaymentAmount;
    printf("Current loan amount: ₹%.2f\n", user->loanAmount);
    printf("Enter Repayment Amount: ");
    scanf("%lf", &repaymentAmount);

    if (repaymentAmount <= 0) {
        printf("Error: Invalid repayment amount!\n");
        return;
    }

    if (repaymentAmount > user->balance) {
        printf("Error: Insufficient balance for repayment!\n");
        return;
    }

    if (repaymentAmount > user->loanAmount) {
        printf("Warning: Repayment amount exceeds loan amount. Adjusting to ₹%.2f\n", 
               user->loanAmount);
        repaymentAmount = user->loanAmount;
    }

    user->loanAmount -= repaymentAmount;
    user->balance -= repaymentAmount;

    char transaction[100];
    snprintf(transaction, sizeof(transaction), "Loan Repaid: ₹%.2f", repaymentAmount);
    addTransaction(user, transaction);
    
    if (user->loanAmount == 0) {
        user->repaymentDeadline = 0;
        addTransaction(user, "Loan Fully Repaid");
    }
    
    saveUsersToFile();
    printf("Repayment of ₹%.2f successful!\n", repaymentAmount);
}

void calculatePenalty(int userId) {
    if (userId < 0 || userId >= userCount || !users[userId].isActive) {
        printf("Error: Invalid User ID\n");
        return;
    }

    User *user = &users[userId];
    
    if (user->loanAmount <= 0) {
        printf("No active loan to calculate penalties for.\n");
        return;
    }

    time_t now = time(NULL);
    if (now > user->repaymentDeadline) {
        double penaltyAmount = user->loanAmount * PENALTY_RATE;
        user->loanAmount += penaltyAmount;
        user->penalties++;

        char transaction[100];
        snprintf(transaction, sizeof(transaction), "Penalty Applied: ₹%.2f", penaltyAmount);
        addTransaction(user, transaction);
        
        saveUsersToFile();
        printf("Penalty of ₹%.2f applied due to late repayment!\n", penaltyAmount);
        
        if (user->penalties >= MAX_PENALTIES) {
            printf("Warning: Maximum penalty limit reached!\n");
        }
    } else {
        double daysLeft = difftime(user->repaymentDeadline, now) / (24 * 60 * 60);
        printf("No penalties applicable. %.1f days left until repayment deadline.\n", 
               daysLeft);
    }
}

void playRewardGame(int userId) {
    if (userId < 0 || userId >= userCount || !users[userId].isActive) {
        printf("Error: Invalid User ID\n");
        return;
    }

    User *user = &users[userId];
    
    // Seed with combination of time and user-specific data
    unsigned int seed = time(NULL) ^ (unsigned int)strlen(user->transactionHistory);
    srand(seed);
    
    // More balanced reward distribution
    int reward;
    int chance = rand() % 100;
    
    if (chance < 50) {  // 50% chance of small reward
        reward = (rand() % 21) + 10;  // 10-30
    } else if (chance < 80) {  // 30% chance of medium reward
        reward = (rand() % 31) + 30;  // 30-60
    } else {  // 20% chance of large reward
        reward = (rand() % 41) + 60;  // 60-100
    }

    user->cashback += reward;
    user->balance += reward;

    char transaction[100];
    snprintf(transaction, sizeof(transaction), "Reward Game Won: ₹%d", reward);
    addTransaction(user, transaction);
    
    saveUsersToFile();
    printf("Congratulations! You won a cashback of ₹%d!\n", reward);
}

void adminViewUsers(void) {
    printf("\n=== Admin View: User Details ===\n");
    if (userCount == 0) {
        printf("No users registered.\n");
        return;
    }
    
    double totalLoans = 0, totalBalance = 0;
    int activeUsers = 0;
    
    for (int i = 0; i < userCount; i++) {
        if (!users[i].isActive) continue;
        
        printf("\nUser ID: %d\n", i);
        displayUserDetails(i);
        printf("------------------------\n");
        
        totalLoans += users[i].loanAmount;
        totalBalance += users[i].balance;
        activeUsers++;
    }
    
    printf("\n=== Summary ===\n");
    printf("Total Active Users: %d\n", activeUsers);
    printf("Total Loans Outstanding: ₹%.2f\n", totalLoans);
    printf("Total User Balances: ₹%.2f\n", totalBalance);
}

void saveUsersToFile(void) {
    FILE *file = fopen("users.dat", "wb");
    if (!file) {
        printf("Error: Could not save user data!\n");
        return;
    }
    
    fwrite(&userCount, sizeof(int), 1, file);
    fwrite(users, sizeof(User), userCount, file);
    fclose(file);
}

void loadUsersFromFile(void) {
    FILE *file = fopen("users.dat", "rb");
    if (!file) return;  // No existing file, start fresh
    
    fread(&userCount, sizeof(int), 1, file);
    if (userCount > MAX_USERS) userCount = MAX_USERS;
    
    fread(users, sizeof(User), userCount, file);
    fclose(file);
}

void deactivateUser(int userId) {
    if (userId < 0 || userId >= userCount || !users[userId].isActive) {
        printf("Error: Invalid User ID\n");
        return;
    }

    User *user = &users[userId];
    if (user->loanAmount > 0) {
        printf("Error: Cannot deactivate user with outstanding loan!\n");
        return;
    }

    user->isActive = false;
    addTransaction(user, "Account Deactivated");
    saveUsersToFile();
    printf("User account successfully deactivated.\n");
}

void addBalance(int userId) {
    if (userId < 0 || userId >= userCount || !users[userId].isActive) {
        printf("Error: Invalid User ID\n");
        return;
    }

    User *user = &users[userId];
    double amount;
    printf("Enter amount to add: ");
    scanf("%lf", &amount);

    if (amount <= 0) {
        printf("Error: Invalid amount!\n");
        return;
    }

    user->balance += amount;
    char transaction[100];
    snprintf(transaction, sizeof(transaction), "Balance Added: ₹%.2f", amount);
    addTransaction(user, transaction);
    saveUsersToFile();
    printf("Successfully added ₹%.2f to balance.\n", amount);
}

int main() {
    loadUsersFromFile();
    int choice, userId;

    while (1) {
        printf("\n=== Money Lending App ===\n");
        printf("1. Register User\n");
        printf("2. View User Details\n");
        printf("3. Apply Loan\n");
        printf("4. Repay Loan\n");
        printf("5. Calculate Penalty\n");
        printf("6. Play Reward Game\n");
        printf("7. Admin View All Users\n");
        printf("8. Add Balance\n");
        printf("9. Deactivate User\n");
        printf("10. Exit\n");
        printf("Enter your choice (1-10): ");

        if (scanf("%d", &choice) != 1) {
            printf("Error: Invalid input! Please enter a number between 1 and 10.\n");
            clearInputBuffer();
            continue;
        }

        if (choice < 1 || choice > 10) {
            printf("Invalid choice! Please enter a number between 1 and 10.\n");
            continue;
        }

        if (choice != 1 && choice != 7 && choice != 10) {
            printf("Enter User ID: ");
            if (scanf("%d", &userId) != 1) {
                printf("Error: Invalid User ID!\n");
                clearInputBuffer();
                continue;
            }
        }

        switch (choice) {
            case 1:
                registerUser();
                break;
            case 2:
                displayUserDetails(userId);
                break;
            case 3:
                applyLoan(userId);
                break;
            case 4:
                repayLoan(userId);
                break;
            case 5:
                calculatePenalty(userId);
                break;
            case 6:
                playRewardGame(userId);
                break;
            case 7:
                adminViewUsers();
                break;
            case 8:
                addBalance(userId);
                break;
            case 9:
                deactivateUser(userId);
                break;
            case 10:
                printf("Saving data and exiting...\n");
                saveUsersToFile();
                return 0; // Exit the program
            default:
                printf("Invalid choice! Please enter a number between 1 and 10.\n");
                
        }
    }
}
