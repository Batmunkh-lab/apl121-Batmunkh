#include <stdio.h>
#include <errno.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include <stdlib.h>
#include <string.h>
#define MAX_EXPENSES 50
#define DATA_FILE "data/expenses.txt"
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

void calculateShares(Participant *people, int n, int total, int fee);
int runBill(Expense *expense);
void searchByPerson(const Expense bills[], int count);
void sortByAmount(Expense bills[], int count);
int debtTo(const Expense bills[], int count, const char *from, const char *to);
int loadExpenses(Expense bills[]);
int saveExpenses(const Expense bills[], int count);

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

/* 1 = valid line, 0 = end of input, -1 = invalid line. */
static int readLine(FILE *file, char *text, size_t capacity)
{
    size_t length = 0;
    int invalid = 0, ch;
    while ((ch = fgetc(file)) != EOF && ch != '\n') {
        if (length + 1 >= capacity || ch == 0) invalid = 1;
        else text[length++] = (char)ch;
    }
    if (ch == EOF && length == 0 && !invalid) return 0;
    while (length && isspace((unsigned char)text[length - 1])) length--;
    text[length] = '\0';
    size_t first = strspn(text, " \t");
    memmove(text, text + first, length - first + 1);
    return invalid || !text[0] ? -1 : 1;
}

static int number(const char *text, int min, int max, int *result)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno || end == text || *end || value < min || value > max) return 0;
    *result = (int)value;
    return 1;
}

static int readInt(const char *prompt, int min, int max)
{
    char line[64];
    int value;
    for (;;) {
        printf("%s", prompt);
        int status = readLine(stdin, line, sizeof line);
        if (status == 0) return -1;
        if (status == 1 && number(line, min, max, &value)) return value;
        printf("%d-%d hoorond buhel too oruulna uu.\n", min, max);
    }
}

static int readText(const char *prompt, char *text, size_t size)
{
    for (;;) {
        printf("%s", prompt);
        int status = readLine(stdin, text, size);
        if (status >= 0) return status;
        puts("Hooson esvel heterhii urt baina. Dahin oruulna uu.");
    }
}

static int personIndex(const Expense *bill, int count, const char *name)
{
    for (int i = 0; i < count; i++)
        if (strcmp(bill->participants[i].name, name) == 0) return i;
    return -1;
}

static void printBill(const Expense *bill)
{
    int used[MAX_PARTICIPANTS] = {0};
    const char *payer = bill->participants[bill->payerIndex].name;
    puts("Hun | Zahialga | Uilchilgee | Tuluh dun");
    for (int i = 0; i < bill->participantCount; i++) {
        const Participant *p = &bill->participants[i];
        printf("%s | %d | %d | %d\n", p->name, p->orderAmount, p->serviceShare, p->amountDue);
    }
    printf("NIIT | %d | %d | %d\n", bill->foodTotal, bill->serviceFee, bill->foodTotal + bill->serviceFee);
    for (int i = 0; i < bill->participantCount; i++) {
        const Participant *p = &bill->participants[i];
        if (i != bill->payerIndex && p->amountDue > 0)
            printf("%s -> %s: %d tugrug\n", p->name, payer, p->amountDue);
    }
    puts("Hamgiin ih tuluh 3 hun:");
    for (int rank = 1; rank <= 3; rank++) {
        int best = -1;
        for (int i = 0; i < bill->participantCount; i++)
            if (!used[i] && (best < 0 || bill->participants[i].amountDue > bill->participants[best].amountDue)) best = i;
        used[best] = 1;
        printf("%d. %s | %d tugrug\n", rank, bill->participants[best].name, bill->participants[best].amountDue);
    }
}

int runBill(Expense *bill)
{
    if (!readText("Zardliin tailbar: ", bill->description, sizeof bill->description)) return 0;
    bill->participantCount = readInt("Hunii too (5-20): ", 5, MAX_PARTICIPANTS);
    if (bill->participantCount < 0) return 0;
    bill->foodTotal = readInt("Hoolnii niit une: ", 1, 1000000);
    if (bill->foodTotal < 0) return 0;
    bill->serviceFee = readInt("Uilchilgeenii huraamj: ", 0, 100000);
    if (bill->serviceFee < 0) return 0;
    for (int i = 0; i < bill->participantCount; i++) {
        char *name = bill->participants[i].name;
        printf("Hun %d\n", i + 1);
        do {
            if (!readText("Ner: ", name, NAME_SIZE)) return 0;
            if (personIndex(bill, i, name) < 0) break;
            puts("Ner davhardsan. Yalgah ner oruulna uu.");
        } while (1);
    }
    int sum;
    do {
        sum = 0;
        for (int i = 0; i < bill->participantCount; i++) {
            Participant *p = &bill->participants[i];
            printf("%s - ", p->name);
            p->orderAmount = readInt("Zahialgiin une: ", 0, bill->foodTotal);
            if (p->orderAmount < 0) return 0;
            sum += p->orderAmount;
        }
        if (sum != bill->foodTotal) puts("Niilber zursun. Zahialguudiig dahin oruul.");
    } while (sum != bill->foodTotal);
    calculateShares(bill->participants, bill->participantCount, bill->foodTotal, bill->serviceFee);
    for (int i = 0; i < bill->participantCount; i++) printf("%d. %s\n", i + 1, bill->participants[i].name);
    int payer = readInt("Tulsun hunii dugaar: ", 1, bill->participantCount);
    if (payer < 0) return 0;
    bill->payerIndex = payer - 1;
    printBill(bill);
    return 1;
}

static int total(const Expense *b) { return b->foodTotal + b->serviceFee; }

static void printRow(const Expense *b, int index)
{
    printf("%d. %s | %s | %d tugrug\n", index + 1, b->description, b->participants[b->payerIndex].name, total(b));
}

static void listExpenses(const Expense bills[], int count)
{
    if (!count) puts("Tootsoo alga.");
    for (int i = 0; i < count; i++) printRow(&bills[i], i);
}

void searchByPerson(const Expense bills[], int count)
{
    char name[NAME_SIZE];
    if (!readText("Ner: ", name, sizeof name)) return;
    int found = 0;
    for (int i = 0; i < count; i++) {
        if (personIndex(&bills[i], bills[i].participantCount, name) >= 0) {
            printRow(&bills[i], i);
            found++;
        }
    }
    if (!found) puts("Tootsoo oldsongui.");
}

void sortByAmount(Expense bills[], int count)
{
    for (int i = 1; i < count; i++) {
        Expense current = bills[i];
        int j = i;
        while (j > 0 && total(&bills[j - 1]) < total(&current)) {
            bills[j] = bills[j - 1];
            j--;
        }
        bills[j] = current;
    }
}

int debtTo(const Expense bills[], int count, const char *from, const char *to)
{
    if (count == 0) return 0;
    const Expense *b = &bills[count - 1];
    int amount = 0;
    if (strcmp(b->participants[b->payerIndex].name, to) == 0) {
        int i = personIndex(b, b->participantCount, from);
        if (i >= 0 && i != b->payerIndex) amount = b->participants[i].amountDue;
    }
    return amount + debtTo(bills, count - 1, from, to);
}

static void showDebt(const Expense bills[], int count)
{
    char first[NAME_SIZE], second[NAME_SIZE];
    if (!readText("Ehnii ner: ", first, sizeof first) ||
        !readText("Hoyor dahi ner: ", second, sizeof second)) return;
    int net = debtTo(bills, count, first, second) - debtTo(bills, count, second, first);
    if (net > 0) printf("%s -> %s: %d tugrug\n", first, second, net);
    else if (net < 0) printf("%s -> %s: %d tugrug\n", second, first, -net);
    else puts("Uldegdel 0 tugrug.");
}

static int fileNumber(FILE *file, int min, int max, int *out)
{
    char line[64];
    return readLine(file, line, sizeof line) == 1 && number(line, min, max, out);
}

int loadExpenses(Expense bills[])
{
    FILE *file = fopen(DATA_FILE, "r");
    if (!file) return errno == ENOENT ? 0 : -1;
    char magic[16];
    int count = 0;
    int ok = fscanf(file, "%15s", magic) == 1 && strcmp(magic, "BD2-v1") == 0
          && fgetc(file) == '\n' && fileNumber(file, 0, MAX_EXPENSES, &count);
    for (int i = 0; ok && i < count; i++) {
        Expense *b = &bills[i];
        ok = readLine(file, b->description, sizeof b->description) == 1
          && fileNumber(file, 5, MAX_PARTICIPANTS, &b->participantCount)
          && fileNumber(file, 1, 1000000, &b->foodTotal)
          && fileNumber(file, 0, 100000, &b->serviceFee)
          && fileNumber(file, 0, b->participantCount - 1, &b->payerIndex);
        int sum = 0;
        for (int j = 0; ok && j < b->participantCount; j++) {
            Participant *p = &b->participants[j];
            ok = readLine(file, p->name, sizeof p->name) == 1
              && personIndex(b, j, p->name) < 0 && fileNumber(file, 0, b->foodTotal, &p->orderAmount);
            if (ok) sum += p->orderAmount;
        }
        ok = ok && sum == b->foodTotal;
        if (ok) calculateShares(b->participants, b->participantCount, b->foodTotal, b->serviceFee);
    }
    ok = ok && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    return ok ? count : -1;
}

int saveExpenses(const Expense bills[], int count)
{
    const char *temporary = DATA_FILE ".tmp";
    FILE *file = fopen(temporary, "w");
    if (!file) return 0;
    fprintf(file, "BD2-v1\n%d\n", count);
    for (int i = 0; i < count; i++) {
        const Expense *b = &bills[i];
        fprintf(file, "%s\n%d\n%d\n%d\n%d\n", b->description, b->participantCount,
                b->foodTotal, b->serviceFee, b->payerIndex);
        for (int j = 0; j < b->participantCount; j++)
            fprintf(file, "%s\n%d\n", b->participants[j].name, b->participants[j].orderAmount);
    }
    int ok = !ferror(file);
    if (fclose(file) != 0) ok = 0;
#ifdef _WIN32
    if (ok) ok = MoveFileExA(temporary, DATA_FILE, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    if (ok) ok = rename(temporary, DATA_FILE) == 0;
#endif
    if (!ok) remove(temporary);
    return ok;
}

int main(void)
{
    Expense expenses[MAX_EXPENSES] = {0};
    int count = loadExpenses(expenses);
    if (count < 0) {
        fputs("Ugugdliin failiig unshij chadsangui.\n", stderr);
        return 1;
    }
    for (;;) {
        puts("\n=== Hamtiin zardliin tootsoo ===");
        puts("1. Zardal nemeh\n2. Buh tootsoo harah\n3. Nereer haih");
        puts("4. Dungeer erembeleh\n5. Hoyor hunii uldegdel\n0. Hadgalaad garah");
        int choice = readInt("Songolt: ", 0, 5);
        switch (choice) {
            case 1:
                if (count == MAX_EXPENSES) puts("Burtgel duursen.");
                else if (runBill(&expenses[count])) count++;
                break;
            case 2: listExpenses(expenses, count); break;
            case 3: searchByPerson(expenses, count); break;
            case 4: sortByAmount(expenses, count); listExpenses(expenses, count); break;
            case 5: showDebt(expenses, count); break;
            default:
                if (saveExpenses(expenses, count)) { puts("Hadgalagdlaa. Bayartai!"); return 0; }
                fputs("Hadgalj chadsangui. data/ havtsaa shalgana uu.\n", stderr);
                if (choice < 0) return 1;
        }
    }
}
