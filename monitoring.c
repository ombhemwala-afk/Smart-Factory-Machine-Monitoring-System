/*
 * monitoring.c
 * ---------------------------------------------------------------
 * Threshold logic, entering readings, status display, reports and
 * reading file storage.
 *
 * Status rule for ONE parameter (temperature, pressure or hours):
 *     value >= critical limit  -> CRITICAL
 *     value >= warning limit   -> WARNING
 *     otherwise                -> NORMAL
 * The machine status is the MOST SEVERE of the three results.
 *
 * Thresholds are EDUCATIONAL demonstration values only.
 * ---------------------------------------------------------------
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "monitoring.h"

/* =============================================================
 *  THRESHOLDS AND STATUS CALCULATION
 * ============================================================= */

/* Builds a Thresholds structure from the #define values in monitoring.h. */
Thresholds getDefaultThresholds(void)
{
    Thresholds limits;
    limits.tempWarning      = TEMP_WARNING_LIMIT;
    limits.tempCritical     = TEMP_CRITICAL_LIMIT;
    limits.pressureWarning  = PRESSURE_WARNING_LIMIT;
    limits.pressureCritical = PRESSURE_CRITICAL_LIMIT;
    limits.hoursWarning     = HOURS_WARNING_LIMIT;
    limits.hoursCritical    = HOURS_CRITICAL_LIMIT;
    return limits;
}

/* Each warning limit must be lower than its critical limit. */
int areThresholdsValid(const Thresholds *limits)
{
    return limits->tempWarning < limits->tempCritical &&
           limits->pressureWarning < limits->pressureCritical &&
           limits->hoursWarning < limits->hoursCritical;
}

void displayThresholds(const Thresholds *limits)
{
    printf("  Educational thresholds (demonstration values, NOT safety standards):\n");
    printf("  %-22s %-12s %-12s\n", "Parameter", "WARNING at", "CRITICAL at");
    printf("  %-22s %-12.2f %-12.2f\n", "Temperature (C)",
           limits->tempWarning, limits->tempCritical);
    printf("  %-22s %-12.2f %-12.2f\n", "Pressure (units)",
           limits->pressureWarning, limits->pressureCritical);
    printf("  %-22s %-12.2f %-12.2f\n", "Operating hours (h)",
           limits->hoursWarning, limits->hoursCritical);
}

/* Classifies ONE value. Check the most severe condition first. */
MachineStatus classifyValue(double value, double warningLimit, double criticalLimit)
{
    if (value >= criticalLimit) {
        return STATUS_CRITICAL;
    } else if (value >= warningLimit) {
        return STATUS_WARNING;
    } else {
        return STATUS_NORMAL;
    }
}

/* Because the enum is ordered by severity, the larger value is worse. */
MachineStatus mostSevereStatus(MachineStatus first, MachineStatus second)
{
    return (first > second) ? first : second;
}

/* Overall status of a reading = most severe of its three parameters. */
MachineStatus classifyReading(double temperature, double pressure,
                              double operatingHours, const Thresholds *limits)
{
    MachineStatus tempStatus = classifyValue(temperature,
                                             limits->tempWarning, limits->tempCritical);
    MachineStatus pressureStatus = classifyValue(pressure,
                                                 limits->pressureWarning, limits->pressureCritical);
    MachineStatus hoursStatus = classifyValue(operatingHours,
                                              limits->hoursWarning, limits->hoursCritical);

    return mostSevereStatus(tempStatus, mostSevereStatus(pressureStatus, hoursStatus));
}

/* Counts how many machines currently have the given status. */
int countMachinesByStatus(const Machine machines[], int count, MachineStatus status)
{
    int total = 0;
    for (int i = 0; i < count; i++) {
        if (machines[i].status == status) {
            total++;
        }
    }
    return total;
}

/* =============================================================
 *  ENTERING READINGS
 * ============================================================= */

/*
 * Rounds to 2 decimal places by printing and re-reading the number.
 * The file stores values with 2 decimals, so rounding here makes the
 * status after a restart identical to the status shown right now.
 */
static double roundToTwoDecimals(double value)
{
    char text[64];
    snprintf(text, sizeof text, "%.2f", value);
    return strtod(text, NULL);
}

/* Prints a short, friendly recommendation for a status. */
static void printStatusAdvice(MachineStatus status)
{
    switch (status) {
        case STATUS_NORMAL:
            printf("  Advice: All values are within the normal range. Keep monitoring.\n");
            break;
        case STATUS_WARNING:
            printf("  Advice: Inspect the machine soon and plan preventive maintenance.\n");
            break;
        case STATUS_CRITICAL:
            printf("  Advice: (Simulation) Stop the machine and schedule urgent maintenance.\n");
            break;
        default:
            printf("  Advice: No reading available.\n");
            break;
    }
}

/* Prints one row of the result table for a single parameter. */
static void printParameterRow(const char *name, double value,
                              double warningLimit, double criticalLimit)
{
    MachineStatus status = classifyValue(value, warningLimit, criticalLimit);
    printf("  %-20s %-10.2f %-12.2f %-12.2f %-8s\n",
           name, value, warningLimit, criticalLimit, statusToText(status));
}

/* Menu option 3: records a new simulated reading for one machine. */
void enterMachineReadings(Machine machines[], int machineCount,
                          Reading readings[], int *readingCount,
                          const Thresholds *limits)
{
    char id[ID_LEN];
    int index;
    Reading newReading;
    Machine *machine;

    printHeading("ENTER MACHINE READINGS (SIMULATED)");

    if (machineCount == 0) {
        printf("  [!] No machines registered. Please register a machine first (option 2).\n");
        return;
    }
    if (*readingCount >= MAX_READINGS) {
        printf("  [!] Reading storage is full (%d readings).\n", MAX_READINGS);
        return;
    }

    if (!readMachineId("  Enter Machine ID: ", id)) {
        return;
    }
    index = findMachineIndex(machines, machineCount, id);
    if (index == -1) {
        printf("  [!] No machine found with ID '%s'. Use option 8 to see all IDs.\n", id);
        return;
    }
    machine = &machines[index];    /* pointer to the machine we will update */
    printf("  Machine: %s (%s)\n\n", machine->name, machine->type);
    displayThresholds(limits);
    printf("\n");

    if (!readDouble("  Temperature in Celsius   (-50 to 300)   : ",
                    TEMP_MIN, TEMP_MAX, &newReading.temperature) ||
        !readDouble("  Pressure in units        (0 to 20)      : ",
                    PRESSURE_MIN, PRESSURE_MAX, &newReading.pressure) ||
        !readDouble("  Hours since maintenance  (0 to 100000)  : ",
                    HOURS_MIN, HOURS_MAX, &newReading.operatingHours)) {
        printf("\n  Reading cancelled (input ended).\n");
        return;
    }

    newReading.temperature = roundToTwoDecimals(newReading.temperature);
    newReading.pressure = roundToTwoDecimals(newReading.pressure);
    newReading.operatingHours = roundToTwoDecimals(newReading.operatingHours);
    strcpy(newReading.machineId, machine->id);
    newReading.status = classifyReading(newReading.temperature, newReading.pressure,
                                        newReading.operatingHours, limits);

    /* Store in the array and update the machine's latest values. */
    readings[*readingCount] = newReading;
    (*readingCount)++;
    machine->temperature = newReading.temperature;
    machine->pressure = newReading.pressure;
    machine->operatingHours = newReading.operatingHours;
    machine->hasReading = 1;
    machine->status = newReading.status;

    printf("\n  RESULT FOR %s\n", machine->id);
    printf("  %-20s %-10s %-12s %-12s %-8s\n",
           "Parameter", "Value", "Warning at", "Critical at", "Result");
    printLine();
    printParameterRow("Temperature (C)", newReading.temperature,
                      limits->tempWarning, limits->tempCritical);
    printParameterRow("Pressure (units)", newReading.pressure,
                      limits->pressureWarning, limits->pressureCritical);
    printParameterRow("Operating hours", newReading.operatingHours,
                      limits->hoursWarning, limits->hoursCritical);
    printLine();
    printf("  OVERALL STATUS (most severe): %s\n", statusToText(newReading.status));
    printStatusAdvice(newReading.status);

    if (appendReadingToFile(&newReading)) {
        printf("  [OK] Reading saved.\n");
    } else {
        printf("  [!] Reading kept for this session but could NOT be saved.\n");
    }
}

/* =============================================================
 *  DISPLAYING STATUS AND HISTORY
 * ============================================================= */

/* Menu option 4: status table with a per-parameter breakdown. */
void displayMachineStatus(const Machine machines[], int count, const Thresholds *limits)
{
    printHeading("MACHINE STATUS OVERVIEW");

    if (count == 0) {
        printf("  No machines registered yet. Use option 2 to register one.\n");
        return;
    }

    printf("  %-10s %-18s %-9s %-9s %-10s %-9s\n",
           "ID", "Name", "Temp(C)", "Pressure", "Hours", "Status");
    printLine();
    for (int i = 0; i < count; i++) {
        const Machine *m = &machines[i];
        if (m->hasReading) {
            printf("  %-10s %-18.18s %-9.2f %-9.2f %-10.2f %-9s\n", m->id, m->name,
                   m->temperature, m->pressure, m->operatingHours,
                   statusToText(m->status));
        } else {
            printf("  %-10s %-18.18s %-9s %-9s %-10s %-9s\n", m->id, m->name,
                   "-", "-", "-", statusToText(m->status));
        }
    }
    printLine();

    printf("  NORMAL: %d   WARNING: %d   CRITICAL: %d   NO DATA: %d\n\n",
           countMachinesByStatus(machines, count, STATUS_NORMAL),
           countMachinesByStatus(machines, count, STATUS_WARNING),
           countMachinesByStatus(machines, count, STATUS_CRITICAL),
           countMachinesByStatus(machines, count, STATUS_NO_DATA));
    displayThresholds(limits);
}

/* Prints every reading recorded for one machine (oldest first). */
void displayReadingHistory(const Reading readings[], int readingCount,
                           const char *machineId)
{
    int shown = 0;

    printf("  %-4s %-10s %-10s %-12s %-9s\n",
           "#", "Temp(C)", "Pressure", "Hours", "Status");
    for (int i = 0; i < readingCount; i++) {
        if (strcmp(readings[i].machineId, machineId) == 0) {
            shown++;
            printf("  %-4d %-10.2f %-10.2f %-12.2f %-9s\n", shown,
                   readings[i].temperature, readings[i].pressure,
                   readings[i].operatingHours, statusToText(readings[i].status));
        }
    }
    if (shown == 0) {
        printf("  (no readings recorded)\n");
    }
}

/* =============================================================
 *  REPORT
 * ============================================================= */

/* Menu option 7: complete console report. */
void generateReport(const Machine machines[], int machineCount,
                    const Reading readings[], int readingCount,
                    const MaintenanceRecord records[], int recordCount,
                    const Thresholds *limits)
{
    char timeText[32] = "unknown time";
    time_t now = time(NULL);
    struct tm *localNow = localtime(&now);

    if (localNow != NULL) {
        strftime(timeText, sizeof timeText, "%Y-%m-%d %H:%M:%S", localNow);
    }

    printHeading("SMART FACTORY - MACHINE MONITORING REPORT");
    printf("  Generated on: %s\n", timeText);

    printf("\n  1. SUMMARY\n");
    printLine();
    printf("  Total registered machines : %d\n", machineCount);
    printf("  Total readings recorded   : %d\n", readingCount);
    printf("  Total maintenance records : %d\n", recordCount);

    printf("\n  2. STATUS COUNTS\n");
    printLine();
    printf("  NORMAL   : %d\n", countMachinesByStatus(machines, machineCount, STATUS_NORMAL));
    printf("  WARNING  : %d\n", countMachinesByStatus(machines, machineCount, STATUS_WARNING));
    printf("  CRITICAL : %d\n", countMachinesByStatus(machines, machineCount, STATUS_CRITICAL));
    printf("  NO DATA  : %d\n", countMachinesByStatus(machines, machineCount, STATUS_NO_DATA));

    printf("\n  3. MACHINE-WISE READINGS\n");
    printLine();
    if (machineCount == 0) {
        printf("  No machines registered.\n");
    }
    for (int i = 0; i < machineCount; i++) {
        printf("  [%s] %s | %s | %s | Current status: %s\n",
               machines[i].id, machines[i].name, machines[i].type,
               machines[i].location, statusToText(machines[i].status));
        displayReadingHistory(readings, readingCount, machines[i].id);
        printf("\n");
    }

    printf("  4. MAINTENANCE RECORDS\n");
    printLine();
    displayAllMaintenance(records, recordCount);

    printf("\n  5. THRESHOLDS USED\n");
    printLine();
    displayThresholds(limits);
    printDoubleLine();
    printf("  End of report.\n");
}

/* =============================================================
 *  FILE HANDLING FOR READINGS
 * ============================================================= */

/*
 * Loads readings from data/readings.txt.
 * Format: MachineID|Temperature|Pressure|OperatingHours
 * The status is NOT stored; it is recalculated with the current
 * thresholds. The last valid reading of a machine becomes its
 * "latest" reading. Corrupted lines or unknown IDs are skipped.
 */
int loadReadings(Reading readings[], int maxCount, Machine machines[],
                 int machineCount, const Thresholds *limits)
{
    char line[FILE_LINE_LEN];
    int count = 0;
    int skipped = 0;
    FILE *file = fopen(READINGS_FILE, "r");

    if (file == NULL) {
        printf("  [i] %s not found. Starting with no readings.\n", READINGS_FILE);
        return 0;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        Reading temp;
        int used = 0;
        int index;

        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        if (count >= maxCount) {
            printf("  [!] Reading limit reached; extra lines ignored.\n");
            break;
        }

        if (sscanf(line, "%10[^|]|%lf|%lf|%lf%n", temp.machineId, &temp.temperature,
                   &temp.pressure, &temp.operatingHours, &used) != 4 ||
            line[used] != '\0' ||
            !(temp.temperature >= TEMP_MIN && temp.temperature <= TEMP_MAX) ||
            !(temp.pressure >= PRESSURE_MIN && temp.pressure <= PRESSURE_MAX) ||
            !(temp.operatingHours >= HOURS_MIN && temp.operatingHours <= HOURS_MAX)) {
            skipped++;
            continue;
        }
        index = findMachineIndex(machines, machineCount, temp.machineId);
        if (index == -1) {
            skipped++;                   /* reading for an unknown machine */
            continue;
        }

        temp.status = classifyReading(temp.temperature, temp.pressure,
                                      temp.operatingHours, limits);
        readings[count] = temp;
        count++;

        /* Later lines overwrite earlier ones, so the newest reading wins. */
        machines[index].temperature = temp.temperature;
        machines[index].pressure = temp.pressure;
        machines[index].operatingHours = temp.operatingHours;
        machines[index].hasReading = 1;
        machines[index].status = temp.status;
    }
    fclose(file);

    if (skipped > 0) {
        printf("  [!] Skipped %d corrupted or unknown-machine line(s) in %s.\n",
               skipped, READINGS_FILE);
    }
    return count;
}

/* Adds ONE reading to the end of the file ("a" = append mode). */
int appendReadingToFile(const Reading *reading)
{
    FILE *file = fopen(READINGS_FILE, "a");

    if (file == NULL) {
        printf("  [!] Error: cannot write %s. Make sure the 'data' folder exists.\n",
               READINGS_FILE);
        return 0;
    }
    fprintf(file, "%s|%.2f|%.2f|%.2f\n", reading->machineId, reading->temperature,
            reading->pressure, reading->operatingHours);
    if (fclose(file) != 0) {
        printf("  [!] Error: problem while closing %s.\n", READINGS_FILE);
        return 0;
    }
    return 1;
}
