#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_PARTICIPANTS 20
#define NAME_SIZE 64

typedef struct {
    char name[NAME_SIZE];
    int orderAmount;
    int serviceShare;
    int amountDue;
} Participant;
#define DESCRIPTION_SIZE 128

typedef struct {
    char description[DESCRIPTION_SIZE];
    int foodTotal;
    int serviceFee;
    int participantCount;
    int payerIndex;
    Participant participants[MAX_PARTICIPANTS];
} Expense;
void calculateShares(Participant *participants, int count, int foodTotal, int serviceFee);

int readInt(const char *prompt, int min, int max)
{
    int value, valid, ch;

    do {
        printf("%s", prompt);
        valid = scanf("%d", &value);

        if (valid == EOF) {
            exit(0);
        }

        /* Оролтын мөрийн үлдэгдлийг цэвэрлэнэ. */
        while ((ch = getchar()) != '\n' && ch != EOF) {
            if (ch != ' ' && ch != '\t' && ch != '\r') {
                valid = 0;
            }
        }

        if (valid != 1) {
            printf("Buhel too oruulna uu.\n");
        } else if (value < min || value > max) {
            printf("%d-%d hoorond utga oruulna uu.\n", min, max);
        }
    } while (valid != 1 || value < min || value > max);

    return value;
}
void calculateShares(Participant *participants, int count, int foodTotal, int serviceFee)
{
    int cumulative = 0;
    int previous = 0;

    for (int i = 0; i < count; i++) {
        cumulative += participants[i].orderAmount;
        int allocated = (int)((long long)cumulative * serviceFee / foodTotal);

        participants[i].serviceShare = allocated - previous;
        participants[i].amountDue = participants[i].orderAmount + participants[i].serviceShare;
        previous = allocated;
    }
}
void readName(char *name, int size)
{
    for (;;) {
        printf("Ner: ");

        if (fgets(name, size, stdin) == NULL) {
            exit(0);
        }

        size_t end = strcspn(name, "\r\n");

        if (name[end] == '\0') {
            int ch = getchar();
            if (ch != '\n' && ch != EOF) {
                while ((ch = getchar()) != '\n' && ch != EOF) {
                    /* Discard the rest of the overlong name. */
                }
                printf("Ner heterhii urt baina.\n");
                continue;
            }
        }

        name[end] = '\0';
        if (name[strspn(name, " \t")] != '\0') {
            return;
        }

        printf("Neree oruulna uu.\n");
    }
}
void runBill(Expense *expense)
{
    int n, total, fee;
    Participant *participants = expense->participants;
    int used[MAX_PARTICIPANTS] = {0};
    int sum, best;

    n = readInt("Hunii too (5-20): ", 5, 20);
    total = readInt("Hoolnii niit une (1-1000000): ", 1, 1000000);
    fee = readInt("Uilchilgeenii huraamj (0-100000): ", 0, 100000);
    for (int i = 0; i < n; i++) {
    printf("Hun %d - ", i + 1);
    readName(participants[i].name, NAME_SIZE);
}

    do {
        sum = 0;

        for (int i = 0; i < n; i++) {
            printf("Hun %d\n", i + 1);
            participants[i].orderAmount = readInt("Zahialgiin une: ", 0, total);
            sum += participants[i].orderAmount;
        }

        if (sum < total) {
            printf("Niilber niit unees baga. Bugdiig dahin oruul.\n");
        } else if (sum > total) {
            printf("Niilber niit unees ih. Bugdiig dahin oruul.\n");
        } else {
            printf("Zahialgiin niilber taarlaa.\n");
        }
    } while (sum != total);

    calculateShares(participants, n, total, fee);
    printf("\nHen tulburiig tulsun be?\n");
    for (int i = 0; i < n; i++) {
        printf("%d. %s\n", i + 1, participants[i].name);
    }
    int payerIndex = readInt("Tulsun hunii dugaar: ", 1, n) - 1;
    expense->participantCount = n;
    expense->foodTotal = total;
    expense->serviceFee = fee;
    expense->payerIndex = payerIndex;

    printf("\nHun | Zahialga | Uilchilgee | Tuluh dun\n");
    for (int i = 0; i < n; i++) {
        printf("%s | %8d | %10d | %9d\n",
               participants[i].name, participants[i].orderAmount, participants[i].serviceShare, participants[i].amountDue);
    }
    printf("NIIT| %8d | %10d | %9d\n",
           total, fee, total + fee);
printf("\nUr tulbur:\n");
for (int i = 0; i < n; i++) {
    if (i != payerIndex && participants[i].amountDue > 0) {
        printf("%s -> %s: %d tugrug\n",
               participants[i].name, participants[payerIndex].name,
               participants[i].amountDue);
    }
}
    printf("\nHamgiin ih tuluh 3 hun:\n");
    for (int rank = 1; rank <= 3; rank++) {
        best = -1;

        for (int i = 0; i < n; i++) {
            if (used[i] == 0) {
                if (best == -1) {
                    best = i;
                } else if (participants[i].amountDue > participants[best].amountDue) {
                    best = i;
                }
            }
        }

        used[best] = 1;
        printf("%d-r bair | Hun %d | %d tugrug\n",
               rank, best + 1, participants[best].amountDue);
    }

}
int main(void)
{
    int choice;
    enum { MAX_EXPENSES = 50 };
    Expense expenses[MAX_EXPENSES] = {0};
    int expenseCount = 0;

    do {
        printf("\n=== Hamtiin zardliin tootsoo ===\n");
        printf("1. Hoolnii tootsoo hiih\n");
        printf("2. Buh tootsoog harah\n");
        printf("0. Garah\n");
        choice = readInt("Songolt: ", 0, 2);

        switch (choice) {
            case 1:
    if (expenseCount == MAX_EXPENSES) {
        printf("Burtgel duursen.\n");
    } else {
        runBill(&expenses[expenseCount]);
        expenseCount++;
    }
    break;

case 2:
    if (expenseCount == 0) {
        printf("Tootsoo alga.\n");
    }
    for (int i = 0; i < expenseCount; i++) {
        printf("%d. %s | %d tugrug\n",
               i + 1,
               expenses[i].participants[expenses[i].payerIndex].name,
               expenses[i].foodTotal + expenses[i].serviceFee);
    }
    break;
            case 0:
                printf("Bayartai!\n");
                break;
        }
    } while (choice != 0);

    return 0;
}