#ifndef CLINIC_H
#define CLINIC_H

#define MAX_APPOINTMENTS 500
#define NAME_LEN 50
#define DATE_LEN 11
#define TIME_LEN 6
#define DATA_FILE "appointments.txt"

typedef struct {
    int patientID;
    char name[NAME_LEN];
    int age;
    char date[DATE_LEN];   /* YYYY-MM-DD */
    char time[TIME_LEN];   /* HH:MM, 24-hour format */
} Appointment;

void add_appointment(void);
void view_appointments(void);
void search_appointment(void);
void cancel_appointment(void);
void show_available_slots(void);

#endif
