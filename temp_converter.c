/*
 * Temperature Converter  -  PBL Project (DCSE-0151, C Programming)
 * Student : Dev Mishra (0261CSE120)
 * Module 5: Dynamic Memory Allocation and File Handling
 *
 * Features
 *  - Six conversions among Celsius, Fahrenheit and Kelvin
 *  - Every conversion is stored in a history array that grows
 *    automatically with malloc()/realloc() and is released with free()
 *  - History can be saved to / loaded from a text file (fopen, fprintf,
 *    fscanf, fclose) so records survive after the program is closed
 *  - Robust input validation (fgets + strtod) and absolute-zero checks
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INIT_CAP   4              /* initial number of records          */
#define FILE_NAME  "history.txt"  /* persistent storage file            */

/* ---------- data types ---------- */
typedef struct {
    int    type;      /* 1..6 : which conversion was used */
    double input;     /* value entered by the user        */
    double result;    /* converted value                  */
} Record;

typedef struct {
    Record *data;     /* heap block holding the records   */
    int     size;     /* records currently stored         */
    int     cap;      /* records the block can hold       */
} History;

static const char *LABEL[7] = {
    "", "Celsius    -> Fahrenheit", "Fahrenheit -> Celsius",
    "Celsius    -> Kelvin",        "Kelvin     -> Celsius",
    "Fahrenheit -> Kelvin",        "Kelvin     -> Fahrenheit"
};
static const char *UNIT_IN[7]  = {"", "C", "F", "C", "K", "F", "K"};
static const char *UNIT_OUT[7] = {"", "F", "C", "K", "C", "K", "F"};

/* ---------- dynamic memory: create, grow, destroy ---------- */
int hist_init(History *h)
{
    h->data = (Record *)malloc(INIT_CAP * sizeof(Record));
    if (h->data == NULL) return 0;          /* allocation failed */
    h->size = 0;
    h->cap  = INIT_CAP;
    return 1;
}

int hist_add(History *h, int type, double in, double out)
{
    if (h->size == h->cap) {                /* block is full -> double it */
        int newcap = h->cap * 2;
        Record *tmp = (Record *)realloc(h->data, newcap * sizeof(Record));
        if (tmp == NULL) return 0;          /* keep old block on failure */
        h->data = tmp;
        h->cap  = newcap;
        printf("   [memory] history block grown to %d records\n", newcap);
    }
    h->data[h->size].type   = type;
    h->data[h->size].input  = in;
    h->data[h->size].result = out;
    h->size++;
    return 1;
}

void hist_free(History *h)
{
    free(h->data);
    h->data = NULL;
    h->size = h->cap = 0;
}

/* ---------- conversion logic ---------- */
double convert(int type, double v)
{
    switch (type) {
        case 1: return v * 9.0 / 5.0 + 32.0;
        case 2: return (v - 32.0) * 5.0 / 9.0;
        case 3: return v + 273.15;
        case 4: return v - 273.15;
        case 5: return (v - 32.0) * 5.0 / 9.0 + 273.15;
        case 6: return (v - 273.15) * 9.0 / 5.0 + 32.0;
    }
    return 0.0;
}

/* lowest legal input for each conversion (absolute zero) */
double min_input(int type)
{
    switch (type) {
        case 1: case 3: return -273.15;
        case 2: case 5: return -459.67;
        default:        return 0.0;           /* Kelvin */
    }
}

/* ---------- validated input ---------- */
int read_int(const char *prompt, int lo, int hi)
{
    char buf[64], *end;
    long n;
    for (;;) {
        printf("%s", prompt);
        if (fgets(buf, sizeof buf, stdin) == NULL) return 0;
        n = strtol(buf, &end, 10);
        if (end != buf && (*end == '\n' || *end == '\0') && n >= lo && n <= hi)
            return (int)n;
        printf("   Invalid choice. Enter a number from %d to %d.\n", lo, hi);
    }
}

double read_double(const char *prompt)
{
    char buf[64], *end;
    double v;
    for (;;) {
        printf("%s", prompt);
        if (fgets(buf, sizeof buf, stdin) == NULL) return 0.0;
        v = strtod(buf, &end);
        if (end != buf && (*end == '\n' || *end == '\0')) return v;
        printf("   Invalid number. Please enter digits only.\n");
    }
}

/* ---------- file handling ---------- */
int save_history(const History *h)
{
    FILE *fp = fopen(FILE_NAME, "w");
    if (fp == NULL) { printf("   Error: cannot open %s\n", FILE_NAME); return 0; }
    for (int i = 0; i < h->size; i++)
        fprintf(fp, "%d %.4f %.4f\n",
                h->data[i].type, h->data[i].input, h->data[i].result);
    fclose(fp);
    printf("   %d record(s) saved to %s\n", h->size, FILE_NAME);
    return 1;
}

int load_history(History *h)
{
    FILE *fp = fopen(FILE_NAME, "r");
    int t, count = 0;
    double a, b;
    if (fp == NULL) { printf("   No saved file found (%s).\n", FILE_NAME); return 0; }
    while (fscanf(fp, "%d %lf %lf", &t, &a, &b) == 3)
        if (t >= 1 && t <= 6 && hist_add(h, t, a, b)) count++;
    fclose(fp);
    printf("   %d record(s) loaded from %s\n", count, FILE_NAME);
    return count;
}

/* ---------- user interface ---------- */
void show_menu(void)
{
    printf("\n==========================================\n");
    printf("      TEMPERATURE CONVERTER  (v5.0)\n");
    printf("==========================================\n");
    for (int i = 1; i <= 6; i++) printf("  %d. %s\n", i, LABEL[i]);
    printf("  7. View history\n  8. Save history to file\n");
    printf("  9. Load history from file\n 10. Clear history\n  0. Exit\n");
    printf("------------------------------------------\n");
}

void show_history(const History *h)
{
    if (h->size == 0) { printf("   History is empty.\n"); return; }
    printf("\n  %-4s %-24s %12s %12s\n", "No.", "Conversion", "Input", "Result");
    printf("  ---------------------------------------------------------\n");
    for (int i = 0; i < h->size; i++)
        printf("  %-4d %-24s %9.2f %-2s %9.2f %-2s\n", i + 1,
               LABEL[h->data[i].type],
               h->data[i].input,  UNIT_IN[h->data[i].type],
               h->data[i].result, UNIT_OUT[h->data[i].type]);
    printf("  [memory] %d used / %d allocated (%zu bytes on heap)\n",
           h->size, h->cap, (size_t)h->cap * sizeof(Record));
}

int main(void)
{
    History hist;
    int choice;

    if (!hist_init(&hist)) { printf("Out of memory!\n"); return 1; }

    do {
        show_menu();
        choice = read_int("Enter your choice (0-10): ", 0, 10);

        if (choice >= 1 && choice <= 6) {
            double v = read_double("   Enter temperature: ");
            if (v < min_input(choice)) {
                printf("   Error: value is below absolute zero!\n");
            } else {
                double r = convert(choice, v);
                printf("   Result: %.2f %s = %.2f %s\n",
                       v, UNIT_IN[choice], r, UNIT_OUT[choice]);
                if (!hist_add(&hist, choice, v, r))
                    printf("   Error: memory allocation failed.\n");
            }
        } else if (choice == 7)  show_history(&hist);
        else if (choice == 8)    save_history(&hist);
        else if (choice == 9)    load_history(&hist);
        else if (choice == 10)   { hist.size = 0; printf("   History cleared.\n"); }
    } while (choice != 0);

    hist_free(&hist);                       /* release heap memory */
    printf("Memory released. Goodbye!\n");
    return 0;
}
