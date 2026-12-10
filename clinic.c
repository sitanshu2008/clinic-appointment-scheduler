#include "clinic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static const char *SLOT_TIMES[] = {
    "09:00", "10:00", "11:00", "12:00",
    "14:00", "15:00", "16:00", "17:00"
};
#define SLOT_COUNT ((int)(sizeof(SLOT_TIMES) / sizeof(SLOT_TIMES[0])))

static void trim_newline(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[--n] = '\0';
    }
}

static int read_line(const char *prompt, char *buffer, size_t size)
{
    int ch;
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    if (strchr(buffer, '\n') == NULL) {
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    trim_newline(buffer);
    return 1;
}

static int parse_positive_int(const char *s, int *value)
{
    char *end;
    long v;

    while (isspace((unsigned char)*s)) s++;
    if (*s == '\0') return 0;

    v = strtol(s, &end, 10);
    while (isspace((unsigned char)*end)) end++;

    if (*end != '\0' || v < 1 || v > 2147483647L) return 0;
    *value = (int)v;
    return 1;
}

static int read_int(const char *prompt, int *value)
{
    char line[128];
    if (!read_line(prompt, line, sizeof(line))) return 0;
    return parse_positive_int(line, value);
}

static int is_leap_year(int year)
{
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

static int valid_date(const char *date)
{
    int y, m, d, max_day;
    static const int days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };

    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-') return 0;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit((unsigned char)date[i])) return 0;
    }

    y = (date[0]-'0')*1000 + (date[1]-'0')*100 +
        (date[2]-'0')*10 + (date[3]-'0');
    m = (date[5]-'0')*10 + (date[6]-'0');
    d = (date[8]-'0')*10 + (date[9]-'0');

    if (y < 1900 || m < 1 || m > 12) return 0;
    max_day = days[m - 1];
    if (m == 2 && is_leap_year(y)) max_day = 29;
    return d >= 1 && d <= max_day;
}

static int valid_name(const char *name)
{
    if (name[0] == '\0') return 0;
    if (strchr(name, '|') != NULL) return 0;
    return 1;
}

static int load_records(Appointment records[], int *count)
{
    FILE *fp = fopen(DATA_FILE, "r");
    char line[256];
    *count = 0;

    if (fp == NULL) {
        /* A missing file is treated as an empty database. */
        return 1;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        Appointment a;
        int fields = sscanf(line, "%d|%49[^|]|%d|%10[^|]|%5[^\r\n]",
                            &a.patientID, a.name, &a.age, a.date, a.time);
        if (fields != 5) continue;
        if (*count >= MAX_APPOINTMENTS) {
            fclose(fp);
            printf("Warning: appointment limit reached while loading data.\n");
            return 0;
        }
        if (a.patientID <= 0 || a.age <= 0 ||
            !valid_name(a.name) || !valid_date(a.date)) continue;

        int slot_ok = 0;
        for (int i = 0; i < SLOT_COUNT; i++) {
            if (strcmp(a.time, SLOT_TIMES[i]) == 0) {
                slot_ok = 1;
                break;
            }
        }
        if (!slot_ok) continue;
        records[(*count)++] = a;
    }

    fclose(fp);
    return 1;
}

static int save_records(const Appointment records[], int count)
{
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        perror("Could not open appointments.txt for writing");
        return 0;
    }

    for (int i = 0; i < count; i++) {
        if (fprintf(fp, "%d|%s|%d|%s|%s\n",
                    records[i].patientID, records[i].name,
                    records[i].age, records[i].date,
                    records[i].time) < 0) {
            fclose(fp);
            printf("Error while saving appointment records.\n");
            return 0;
        }
    }

    if (fclose(fp) != 0) {
        printf("Error while closing appointment data file.\n");
        return 0;
    }
    return 1;
}

static int find_patient(const Appointment records[], int count, int id)
{
    for (int i = 0; i < count; i++) {
        if (records[i].patientID == id) return i;
    }
    return -1;
}

static int find_slot(const Appointment records[], int count,
                     const char *date, const char *time)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(records[i].date, date) == 0 &&
            strcmp(records[i].time, time) == 0) return i;
    }
    return -1;
}

static void print_appointment(const Appointment *a)
{
    printf("\nPatient ID : %d\n", a->patientID);
    printf("Name       : %s\n", a->name);
    printf("Age        : %d\n", a->age);
    printf("Date       : %s\n", a->date);
    printf("Time       : %s\n", a->time);
}

static void print_slots(const Appointment records[], int count,
                        const char *date)
{
    printf("\nAppointment slots for %s\n", date);
    printf("--------------------------------\n");
    for (int i = 0; i < SLOT_COUNT; i++) {
        int booked = find_slot(records, count, date, SLOT_TIMES[i]);
        printf("%d. %s  %s\n", i + 1, SLOT_TIMES[i],
               booked >= 0 ? "[BOOKED]" : "[AVAILABLE]");
    }
}

void add_appointment(void)
{
    Appointment records[MAX_APPOINTMENTS];
    Appointment a;
    int count, id, age, slot_number;

    if (!load_records(records, &count)) return;
    if (count >= MAX_APPOINTMENTS) {
        printf("Appointment database is full.\n");
        return;
    }

    printf("\n===== BOOK AN APPOINTMENT =====\n");
    if (!read_int("Patient ID: ", &id)) {
        printf("Invalid patient ID.\n");
        return;
    }
    if (find_patient(records, count, id) >= 0) {
        printf("That patient ID already exists. Use a unique ID.\n");
        return;
    }

    a.patientID = id;
    if (!read_line("Patient name: ", a.name, sizeof(a.name)) ||
        !valid_name(a.name)) {
        printf("Invalid name. Names cannot be empty or contain '|'.\n");
        return;
    }

    if (!read_int("Patient age: ", &age) || age > 120) {
        printf("Please enter a valid age (1-120).\n");
        return;
    }
    a.age = age;

    if (!read_line("Appointment date (YYYY-MM-DD): ",
                   a.date, sizeof(a.date)) || !valid_date(a.date)) {
        printf("Invalid date. Use a real date in YYYY-MM-DD format.\n");
        return;
    }

    print_slots(records, count, a.date);
    if (!read_int("Choose slot number (1-8): ", &slot_number) ||
        slot_number < 1 || slot_number > SLOT_COUNT) {
        printf("Invalid slot number.\n");
        return;
    }

    strcpy(a.time, SLOT_TIMES[slot_number - 1]);
    if (find_slot(records, count, a.date, a.time) >= 0) {
        printf("Sorry, that appointment slot is already booked.\n");
        return;
    }

    records[count++] = a;
    if (save_records(records, count)) {
        printf("\nAppointment booked successfully!\n");
        print_appointment(&a);
    }
}

void view_appointments(void)
{
    Appointment records[MAX_APPOINTMENTS];
    int count;

    if (!load_records(records, &count)) return;
    printf("\n===== ALL APPOINTMENTS =====\n");

    if (count == 0) {
        printf("No appointments found.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("\nAppointment %d", i + 1);
        print_appointment(&records[i]);
    }
    printf("\nTotal appointments: %d\n", count);
}

void search_appointment(void)
{
    Appointment records[MAX_APPOINTMENTS];
    int count, id, index;

    if (!load_records(records, &count)) return;
    if (!read_int("Enter patient ID to search: ", &id)) {
        printf("Invalid patient ID.\n");
        return;
    }

    index = find_patient(records, count, id);
    if (index < 0) {
        printf("No appointment found for patient ID %d.\n", id);
        return;
    }

    printf("\nAppointment found:");
    print_appointment(&records[index]);
}

void cancel_appointment(void)
{
    Appointment records[MAX_APPOINTMENTS];
    int count, id, index;

    if (!load_records(records, &count)) return;
    if (!read_int("Enter patient ID to cancel: ", &id)) {
        printf("Invalid patient ID.\n");
        return;
    }

    index = find_patient(records, count, id);
    if (index < 0) {
        printf("No appointment found for patient ID %d.\n", id);
        return;
    }

    printf("\nAppointment selected for cancellation:");
    print_appointment(&records[index]);

    char confirm[16];
    if (!read_line("Confirm cancellation? (y/n): ",
                   confirm, sizeof(confirm))) return;
    if (strcmp(confirm, "y") != 0 && strcmp(confirm, "Y") != 0) {
        printf("Cancellation aborted.\n");
        return;
    }

    for (int i = index; i < count - 1; i++) {
        records[i] = records[i + 1];
    }
    count--;

    if (save_records(records, count)) {
        printf("Appointment cancelled. The time slot is available again.\n");
    }
}

void show_available_slots(void)
{
    Appointment records[MAX_APPOINTMENTS];
    int count;
    char date[DATE_LEN];

    if (!load_records(records, &count)) return;
    if (!read_line("Enter date (YYYY-MM-DD): ", date, sizeof(date)) ||
        !valid_date(date)) {
        printf("Invalid date. Use a real date in YYYY-MM-DD format.\n");
        return;
    }

    print_slots(records, count, date);
}
