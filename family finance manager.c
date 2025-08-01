#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int id;
    char name[50];
    char password[20];
} User;

typedef struct {
    int userId;
    char type[10];  // "income" or "expense"
    float amount;
    char category[30];
    char date[11];  // YYYY-MM-DD
} Transaction;

typedef struct {
    int userId;
    float goalAmount;
    char month[10]; // e.g., "July"
} SavingGoal;

int login();
void addTransaction(int userId, const char *type);
void showSummary(int userId);
void setSavingsGoal(int userId);
void viewBarGraph(int userId);
void clearBuffer();
int scale(float amount);

int main() {
    int choice;
    int loggedInUserId = login();

    if (loggedInUserId == -1) {
        printf("Login failed. Exiting...\n");
        return 0;
    }

    do {
        printf("\n--- Family Finance Manager ---\n");
        printf("1. Add Income\n");
        printf("2. Add Expense\n");
        printf("3. Show Monthly Summary\n");
        printf("4. Set Savings Goal\n");
        printf("5. View Bar Graph Summary\n");
        printf("6. Logout\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
        clearBuffer();

        switch(choice) {
            case 1:
                addTransaction(loggedInUserId, "income");
                break;
            case 2:
                addTransaction(loggedInUserId, "expense");
                break;
            case 3:
                showSummary(loggedInUserId);
                break;
            case 4:
                setSavingsGoal(loggedInUserId);
                break;
            case 5:
                viewBarGraph(loggedInUserId);
                break;
            case 6:
                printf("Logging out...\n");
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 6);

    return 0;
}

int login() {
    FILE *file = fopen("users.dat", "rb+");
    if (!file) file = fopen("users.dat", "wb+");

    User u;
    char name[50], password[20];
    int idCounter = 1;

    printf("Enter Username: ");
    fgets(name, sizeof(name), stdin);
    name[strcspn(name, "\n")] = '\0';

    printf("Enter Password: ");
    fgets(password, sizeof(password), stdin);
    password[strcspn(password, "\n")] = '\0';

    rewind(file);
    while (fread(&u, sizeof(User), 1, file)) {
        if (strcmp(u.name, name) == 0 && strcmp(u.password, password) == 0) {
            fclose(file);
            return u.id;
        }
        if (u.id >= idCounter) idCounter = u.id + 1;
    }

    printf("User not found. Creating new account...\n");
    User newUser;
    newUser.id = idCounter;
    strcpy(newUser.name, name);
    strcpy(newUser.password, password);
    fwrite(&newUser, sizeof(User), 1, file);
    fclose(file);
    return newUser.id;
}

void addTransaction(int userId, const char *type) {
    Transaction t;
    t.userId = userId;
    strcpy(t.type, type);

    printf("Enter Amount (Rs): ");
    scanf("%f", &t.amount);
    clearBuffer();

    printf("Enter Category: ");
    fgets(t.category, sizeof(t.category), stdin);
    t.category[strcspn(t.category, "\n")] = '\0';

    printf("Enter Date (YYYY-MM-DD): ");
    fgets(t.date, sizeof(t.date), stdin);
    t.date[strcspn(t.date, "\n")] = '\0';

    FILE *file = fopen("transactions.dat", "ab");
    fwrite(&t, sizeof(Transaction), 1, file);
    fclose(file);

    printf("%s added successfully.\n", type);
}

void showSummary(int userId) {
    char inputMonth[3];
    printf("Enter month number (01-12): ");
    fgets(inputMonth, sizeof(inputMonth), stdin);
    inputMonth[strcspn(inputMonth, "\n")] = '\0';

    if (strlen(inputMonth) != 2) {
        printf("Invalid month format. Use MM like 07 for July.\n");
        return;
    }

    FILE *file = fopen("transactions.dat", "rb");
    if (!file) {
        printf("No transactions found.\n");
        return;
    }

    Transaction t;
    float totalIncome = 0, totalExpense = 0;

    while (fread(&t, sizeof(Transaction), 1, file)) {
        if (t.userId == userId) {
            char txnMonth[3];
            txnMonth[0] = t.date[5];
            txnMonth[1] = t.date[6];
            txnMonth[2] = '\0';

            if (strcmp(txnMonth, inputMonth) == 0) {
                if (strcmp(t.type, "income") == 0)
                    totalIncome += t.amount;
                else if (strcmp(t.type, "expense") == 0)
                    totalExpense += t.amount;
            }
        }
    }
    fclose(file);

    float savings = totalIncome - totalExpense;

    printf("\n--- Monthly Summary for Month %s ---\n", inputMonth);
    printf("Total Income: Rs%.2f\n", totalIncome);
    printf("Total Expenses: Rs%.2f\n", totalExpense);
    printf("Savings: Rs%.2f\n", savings);

    // Show savings goal
    FILE *goalFile = fopen("savings.dat", "rb");
    if (goalFile) {
        SavingGoal g;
        int foundGoal = 0;
        while (fread(&g, sizeof(SavingGoal), 1, goalFile)) {
            if (g.userId == userId) {
                char *months[] = {"January", "February", "March", "April", "May", "June",
                                  "July", "August", "September", "October", "November", "December"};
                char goalMonthNum[3] = "00";
                for (int i = 0; i < 12; i++) {
                    if (strcasecmp(g.month, months[i]) == 0) {
                        snprintf(goalMonthNum, sizeof(goalMonthNum), "%02d", i + 1);
                        break;
                    }
                }

                if (strcmp(goalMonthNum, inputMonth) == 0) {
                    foundGoal = 1;
                    printf("Savings Goal for %s: Rs%.2f\n", g.month, g.goalAmount);
                    if (savings >= g.goalAmount)
                        printf("🎯 Goal Achieved!\n");
                    else
                        printf("❌ Goal Not Met.\n");
                }
            }
        }
        if (!foundGoal) {
            printf("No savings goal set for this month.\n");
        }
        fclose(goalFile);
    }
}

void setSavingsGoal(int userId) {
    SavingGoal g;
    g.userId = userId;

    printf("Enter month name (e.g., July): ");
    fgets(g.month, sizeof(g.month), stdin);
    g.month[strcspn(g.month, "\n")] = '\0';

    printf("Enter savings goal amount (Rs): ");
    scanf("%f", &g.goalAmount);
    clearBuffer();

    FILE *file = fopen("savings.dat", "rb+");
    if (!file) file = fopen("savings.dat", "wb+");

    SavingGoal temp;
    int found = 0;
    long pos;
    while (fread(&temp, sizeof(SavingGoal), 1, file)) {
        if (temp.userId == g.userId && strcasecmp(temp.month, g.month) == 0) {
            found = 1;
            pos = ftell(file) - sizeof(SavingGoal);
            fseek(file, pos, SEEK_SET);
            fwrite(&g, sizeof(SavingGoal), 1, file);
            break;
        }
    }
    if (!found) {
        fseek(file, 0, SEEK_END);
        fwrite(&g, sizeof(SavingGoal), 1, file);
    }
    fclose(file);

    printf("Savings goal for %s set to Rs%.2f\n", g.month, g.goalAmount);
}

int scale(float amount) {
    int bars = (int)(amount / 10);
    if (amount > 0 && bars == 0)
        bars = 1;
    return bars;
}

void viewBarGraph(int userId) {
    FILE *file = fopen("transactions.dat", "rb");
    if (!file) {
        printf("No transaction data found.\n");
        return;
    }

    Transaction t;
    float totalIncome = 0, totalExpense = 0;

    while (fread(&t, sizeof(Transaction), 1, file)) {
        if (t.userId == userId) {
            if (strcmp(t.type, "income") == 0)
                totalIncome += t.amount;
            else if (strcmp(t.type, "expense") == 0)
                totalExpense += t.amount;
        }
    }
    fclose(file);

    float savings = totalIncome - totalExpense;

    int inBar = scale(totalIncome);
    int exBar = scale(totalExpense);
    int savBar = scale(savings);

    printf("\n--- Financial Bar Graph (Each #1 = ~Rs10) ---\n");

    printf("Income   : ");
    for (int i = 0; i < inBar; i++) printf("#");
    printf(" Rs%.2f\n", totalIncome);

    printf("Expense  : ");
    for (int i = 0; i < exBar; i++) printf("#");
    printf(" Rs%.2f\n", totalExpense);

    printf("Savings  : ");
    for (int i = 0; i < savBar; i++) printf("#");
    printf(" Rs%.2f\n", savings);
}

void clearBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}









