#include "clinic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_menu_choice(int *choice)
{
    char line[64];
    char *end;
    long value;

    printf("\nEnter your choice: ");
    if (fgets(line, sizeof(line), stdin) == NULL) return 0;

    value = strtol(line, &end, 10);
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') {
        end++;
    }

    if (end == line || *end != '\0' || value < 0 || value > 5) {
        return -1;
    }

    *choice = (int)value;
    return 1;
}

int main(void)
{
    int choice;
    int status;

    printf("========================================\n");
    printf("       CLINIC APPOINTMENT SCHEDULER\n");
    printf("========================================\n");

    do {
        printf("\n1. Book an appointment\n");
        printf("2. View all appointments\n");
        printf("3. Search appointment by patient ID\n");
        printf("4. Cancel appointment\n");
        printf("5. Check available slots\n");
        printf("0. Exit\n");

        status = read_menu_choice(&choice);
        if (status == 0) {
            printf("\nInput ended. Exiting.\n");
            break;
        }
        if (status < 0) {
            printf("Invalid choice. Enter a number from 0 to 5.\n");
            continue;
        }

        switch (choice) {
            case 1:
                add_appointment();
                break;
            case 2:
                view_appointments();
                break;
            case 3:
                search_appointment();
                break;
            case 4:
                cancel_appointment();
                break;
            case 5:
                show_available_slots();
                break;
            case 0:
                printf("\nThank you for using the Clinic Appointment Scheduler!\n");
                break;
            default:
                printf("Invalid choice.\n");
        }
    } while (choice != 0);

    return 0;
}
