/*
 * maintenance.c
 * ---------------------------------------------------------------
 * Maintenance management: add records, view history, save and load.
 * File format (data/maintenance.txt): MachineID|YYYY-MM-DD|Description
 * ---------------------------------------------------------------
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "maintenance.h"

/* Returns 1 if the year is a leap year (has 29 February). */
static int isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/*
 * Checks a date written as YYYY-MM-DD, including the correct number
 * of days in each month. Accepted years: 2000-2099.
 */
int isValidDate(const char *date)
{
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int year, month, day;

    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-') {
        return 0;
    }
    for (int i = 0; i < 10; i++) {
        if (i != 4 && i != 7 && !isdigit((unsigned char)date[i])) {
            return 0;
        }
    }
    if (sscanf(date, "%4d-%2d-%2d", &year, &month, &day) != 3) {
        return 0;
    }
    if (year < 2000 || year > 2099 || month < 1 || month > 12) {
        return 0;
    }
    if (isLeapYear(year)) {
        daysInMonth[1] = 29;
    }
    return day >= 1 && day <= daysInMonth[month - 1];
}

/* Counts how many maintenance records belong to one machine. */
int countRecordsForMachine(const MaintenanceRecord records[], int recordCount,
                           const char *machineId)
{
    int total = 0;
    for (int i = 0; i < recordCount; i++) {
        if (strcmp(records[i].machineId, machineId) == 0) {
            total++;
        }
    }
    return total;
}

/* Keeps asking for a date until it is valid. Returns 0 on EOF. */
static int readDate(const char *prompt, char date[DATE_LEN])
{
    char input[INPUT_LEN];

    while (1) {
        int result = readLine(prompt, input, sizeof input);
        if (result == INPUT_EOF) {
            return 0;
        }
        if (result == INPUT_OK && isValidDate(input)) {
            strcpy(date, input);   /* safe: valid dates are 10 characters */
            return 1;
        }
        printf("  [!] Invalid date. Use YYYY-MM-DD with a real calendar date "
               "(e.g. 2026-12-03).\n");
    }
}

/* Maintenance option 1: adds a record for an existing machine. */
void addMaintenanceRecord(const Machine machines[], int machineCount,
                          MaintenanceRecord records[], int *recordCount)
{
    MaintenanceRecord newRecord;
    int index;

    printHeading("ADD MAINTENANCE RECORD");

    if (machineCount == 0) {
        printf("  [!] No machines registered. Please register a machine first.\n");
        return;
    }
    if (*recordCount >= MAX_RECORDS) {
        printf("  [!] Maintenance storage is full (%d records).\n", MAX_RECORDS);
        return;
    }

    if (!readMachineId("  Enter Machine ID          : ", newRecord.machineId)) {
        return;
    }
    index = findMachineIndex(machines, machineCount, newRecord.machineId);
    if (index == -1) {
        printf("  [!] No machine found with ID '%s'.\n", newRecord.machineId);
        return;
    }
    printf("  Machine: %s | Current status: %s\n", machines[index].name,
           statusToText(machines[index].status));

    if (!readDate("  Date (YYYY-MM-DD)         : ", newRecord.date) ||
        !readText("  Description (max 100 chars): ", newRecord.description, DESC_LEN)) {
        printf("\n  Record cancelled (input ended).\n");
        return;
    }

    records[*recordCount] = newRecord;
    (*recordCount)++;

    if (appendMaintenanceToFile(&newRecord)) {
        printf("\n  [OK] Maintenance record added and saved for %s.\n", newRecord.machineId);
    } else {
        printf("\n  [!] Record kept for this session but could NOT be saved.\n");
    }
}

/* Prints the table header used by both history views. */
static void printRecordHeader(void)
{
    printf("  %-4s %-10s %-11s %s\n", "No.", "Machine ID", "Date", "Description");
    printLine();
}

/* Maintenance option 2 (and report section): every record. */
void displayAllMaintenance(const MaintenanceRecord records[], int recordCount)
{
    if (recordCount == 0) {
        printf("  No maintenance records found.\n");
        return;
    }
    printRecordHeader();
    for (int i = 0; i < recordCount; i++) {
        printf("  %-4d %-10s %-11s %s\n", i + 1, records[i].machineId,
               records[i].date, records[i].description);
    }
    printf("  Total records: %d\n", recordCount);
}

/* Maintenance option 3 (and search): records of one machine only. */
void displayMaintenanceForMachine(const MaintenanceRecord records[],
                                  int recordCount, const char *machineId)
{
    int shown = 0;

    if (countRecordsForMachine(records, recordCount, machineId) == 0) {
        printf("  No maintenance records for %s.\n", machineId);
        return;
    }
    printRecordHeader();
    for (int i = 0; i < recordCount; i++) {
        if (strcmp(records[i].machineId, machineId) == 0) {
            shown++;
            printf("  %-4d %-10s %-11s %s\n", shown, records[i].machineId,
                   records[i].date, records[i].description);
        }
    }
}

/* Menu option 6: small sub-menu for maintenance management. */
void maintenanceMenu(const Machine machines[], int machineCount,
                     MaintenanceRecord records[], int *recordCount)
{
    int choice = 0;
    char id[ID_LEN];

    while (choice != 4) {
        printHeading("MAINTENANCE MANAGEMENT");
        printf("  1. Add Maintenance Record\n");
        printf("  2. View All Maintenance History\n");
        printf("  3. View Maintenance History of One Machine\n");
        printf("  4. Back to Main Menu\n");
        printLine();

        if (!readInt("  Enter your choice (1-4): ", 1, 4, &choice)) {
            return;                         /* input ended */
        }

        switch (choice) {
            case 1:
                addMaintenanceRecord(machines, machineCount, records, recordCount);
                pauseScreen();
                break;
            case 2:
                printHeading("ALL MAINTENANCE HISTORY");
                displayAllMaintenance(records, *recordCount);
                pauseScreen();
                break;
            case 3:
                printHeading("MAINTENANCE HISTORY OF ONE MACHINE");
                if (readMachineId("  Enter Machine ID: ", id)) {
                    if (findMachineIndex(machines, machineCount, id) == -1) {
                        printf("  [!] No machine found with ID '%s'.\n", id);
                    } else {
                        displayMaintenanceForMachine(records, *recordCount, id);
                    }
                }
                pauseScreen();
                break;
            case 4:
                printf("  Returning to main menu...\n");
                break;
            default:
                break;   /* not reachable: readInt only allows 1-4 */
        }
    }
}

/*
 * Loads records from data/maintenance.txt. Missing file -> empty list.
 * Corrupted lines, invalid dates and unknown machine IDs are skipped.
 */
int loadMaintenance(MaintenanceRecord records[], int maxCount,
                    const Machine machines[], int machineCount)
{
    char line[FILE_LINE_LEN];
    int count = 0;
    int skipped = 0;
    FILE *file = fopen(MAINTENANCE_FILE, "r");

    if (file == NULL) {
        printf("  [i] %s not found. Starting with no maintenance records.\n",
               MAINTENANCE_FILE);
        return 0;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        MaintenanceRecord temp;
        int used = 0;

        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        if (count >= maxCount) {
            printf("  [!] Maintenance limit reached; extra lines ignored.\n");
            break;
        }

        if (sscanf(line, "%10[^|]|%10[^|]|%100[^|]%n", temp.machineId, temp.date,
                   temp.description, &used) != 3 ||
            line[used] != '\0' ||
            !isValidDate(temp.date) ||
            findMachineIndex(machines, machineCount, temp.machineId) == -1) {
            skipped++;
            continue;
        }
        records[count] = temp;
        count++;
    }
    fclose(file);

    if (skipped > 0) {
        printf("  [!] Skipped %d corrupted or unknown-machine line(s) in %s.\n",
               skipped, MAINTENANCE_FILE);
    }
    return count;
}

/* Adds ONE record to the end of the file (append mode). */
int appendMaintenanceToFile(const MaintenanceRecord *record)
{
    FILE *file = fopen(MAINTENANCE_FILE, "a");

    if (file == NULL) {
        printf("  [!] Error: cannot write %s. Make sure the 'data' folder exists.\n",
               MAINTENANCE_FILE);
        return 0;
    }
    fprintf(file, "%s|%s|%s\n", record->machineId, record->date, record->description);
    if (fclose(file) != 0) {
        printf("  [!] Error: problem while closing %s.\n", MAINTENANCE_FILE);
        return 0;
    }
    return 1;
}
