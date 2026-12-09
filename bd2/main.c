#include <stdio.h>
#include <stdlib.h>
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

int main(void)
{
    int n, total, fee;
    Participant participants[MAX_PARTICIPANTS] = {0};
    int used[MAX_PARTICIPANTS] = {0};
    int sum, cumulative = 0, previous = 0;
    int allocated, best;

    n = readInt("Hunii too (5-20): ", 5, 20);
    total = readInt("Hoolnii niit une (1-1000000): ", 1, 1000000);
    fee = readInt("Uilchilgeenii huraamj (0-100000): ", 0, 100000);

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

    for (int i = 0; i < n; i++) {
        cumulative += participants[i].orderAmount;

        /* long long нь үржвэр бүхэл тооны хязгаар давахаас сэргийлнэ. */
        allocated = (int)((long long)cumulative * fee / total);
        participants[i].serviceShare = allocated - previous;
        participants[i].amountDue = participants[i].orderAmount + participants[i].serviceShare;
        previous = allocated;
    }

    printf("\nHun | Zahialga | Uilchilgee | Tuluh dun\n");
    for (int i = 0; i < n; i++) {
        printf("%3d | %8d | %10d | %9d\n",
               i + 1, participants[i].orderAmount, participants[i].serviceShare, participants[i].amountDue);
    }
    printf("NIIT| %8d | %10d | %9d\n",
           total, fee, total + fee);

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

    return 0;
}