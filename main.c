/*
 * main.c
 * ---------------------------------------------------------------
 * Smart Factory Machine Monitoring System
 * "Monitor Machines. Detect Warnings. Prevent Downtime."
 *
 * Entry point: loads saved data, shows the main menu in a loop and
 * calls the correct module for each option using switch-case.
 *
 * EDUCATIONAL SIMULATION: values are typed in by the user. The
 * program is not connected to real sensors and controls nothing.
 * ---------------------------------------------------------------
 */
#include <stdio.h>
#include "machine.h"
#include "monitoring.h"
#include "maintenance.h"

/* Main menu option numbers (makes the switch-case easy to read). */
enum MenuOption {
    MENU_DASHBOARD = 1,
    MENU_REGISTER,
    MENU_READINGS,
    MENU_STATUS,
    MENU_SEARCH,
    MENU_MAINTENANCE,
    MENU_REPORTS,
    MENU_VIEW_ALL,
    MENU_EXIT
};

static void showWelcomeBanner(void)
{
    printDoubleLine();
    printf("            SMART FACTORY MACHINE MONITORING SYSTEM\n");
    printf("      Monitor Machines. Detect Warnings. Prevent Downtime.\n");
    printDoubleLine();
    printf("  Educational simulation - no real sensors or equipment are used.\n\n");
}

static void showMainMenu(void)
{
    printHeading("MAIN MENU");
    printf("  1. Dashboard\n");
    printf("  2. Register New Machine\n");
    printf("  3. Enter Machine Readings\n");
    printf("  4. View Machine Status\n");
    printf("  5. Search Machine\n");
    printf("  6. Maintenance Management\n");
    printf("  7. Generate Reports\n");
    printf("  8. View All Machines\n");
    printf("  9. Exit\n");
    printLine();
}

/* Menu option 1: overview numbers plus a list of machines needing attention. */
static void showDashboard(const Machine machines[], int machineCount,
                          int readingCount, int recordCount)
{
    int attention = 0;

    printHeading("DASHBOARD");
    printf("  Total Registered Machines : %d\n", machineCount);
    printf("  NORMAL Machines           : %d\n",
           countMachinesByStatus(machines, machineCount, STATUS_NORMAL));
    printf("  WARNING Machines          : %d\n",
           countMachinesByStatus(machines, machineCount, STATUS_WARNING));
    printf("  CRITICAL Machines         : %d\n",
           countMachinesByStatus(machines, machineCount, STATUS_CRITICAL));
    printf("  Machines Without Readings : %d\n",
           countMachinesByStatus(machines, machineCount, STATUS_NO_DATA));
    printf("  Total Readings Recorded   : %d\n", readingCount);
    printf("  Total Maintenance Records : %d\n", recordCount);
    printLine();

    printf("  Machines needing attention:\n");
    for (int i = 0; i < machineCount; i++) {
        if (machines[i].status == STATUS_WARNING || machines[i].status == STATUS_CRITICAL) {
            printf("   - %-10s %-20.20s %s\n", machines[i].id, machines[i].name,
                   statusToText(machines[i].status));
            attention++;
        }
    }
    if (machineCount == 0) {
        printf("   No machines registered yet. Use option 2 to register one.\n");
    } else if (attention == 0) {
        printf("   None. No machine is in WARNING or CRITICAL state.\n");
    }
}

/* Menu option 5: full information for one machine ID. */
static void searchMachine(const Machine machines[], int machineCount,
                          const Reading readings[], int readingCount,
                          const MaintenanceRecord records[], int recordCount)
{
    char id[ID_LEN];
    int index;

    printHeading("SEARCH MACHINE");
    if (!readMachineId("  Enter Machine ID to search: ", id)) {
        return;
    }

    index = findMachineIndex(machines, machineCount, id);
    if (index == -1) {
        printf("  [!] No machine found with ID '%s'.\n", id);
        return;
    }

    printf("  [OK] Machine found.\n");
    printMachineDetails(&machines[index]);
    printf("\n  Reading history:\n");
    displayReadingHistory(readings, readingCount, id);
    printf("\n  Maintenance history:\n");
    displayMaintenanceForMachine(records, recordCount, id);
}

int main(void)
{
    /* All data lives in arrays inside main (no global variables). */
    Machine machines[MAX_MACHINES];
    Reading readings[MAX_READINGS];
    MaintenanceRecord records[MAX_RECORDS];
    int machineCount, readingCount, recordCount;
    int choice = 0;
    Thresholds limits = getDefaultThresholds();

    showWelcomeBanner();

    if (!areThresholdsValid(&limits)) {
        printf("  [!] Configuration error: every WARNING limit must be lower than its\n"
               "      CRITICAL limit. Please fix monitoring.h and recompile.\n");
        return 1;
    }

    /* Load order matters: readings and maintenance need the machine list. */
    printf("  Loading saved data...\n");
    machineCount = loadMachines(machines, MAX_MACHINES);
    readingCount = loadReadings(readings, MAX_READINGS, machines, machineCount, &limits);
    recordCount = loadMaintenance(records, MAX_RECORDS, machines, machineCount);
    printf("  Loaded %d machine(s), %d reading(s), %d maintenance record(s).\n",
           machineCount, readingCount, recordCount);

    while (choice != MENU_EXIT) {
        showMainMenu();
        if (!readInt("  Enter your choice (1-9): ", 1, 9, &choice)) {
            printf("\n  Input ended.\n");
            choice = MENU_EXIT;          /* end of input: exit cleanly */
            break;
        }

        switch (choice) {
            case MENU_DASHBOARD:
                showDashboard(machines, machineCount, readingCount, recordCount);
                break;
            case MENU_REGISTER:
                registerMachine(machines, &machineCount);
                break;
            case MENU_READINGS:
                enterMachineReadings(machines, machineCount, readings, &readingCount, &limits);
                break;
            case MENU_STATUS:
                displayMachineStatus(machines, machineCount, &limits);
                break;
            case MENU_SEARCH:
                searchMachine(machines, machineCount, readings, readingCount,
                              records, recordCount);
                break;
            case MENU_MAINTENANCE:
                maintenanceMenu(machines, machineCount, records, &recordCount);
                continue;                /* sub-menu already paused */
            case MENU_REPORTS:
                generateReport(machines, machineCount, readings, readingCount,
                               records, recordCount, &limits);
                break;
            case MENU_VIEW_ALL:
                displayAllMachines(machines, machineCount);
                break;
            case MENU_EXIT:
                continue;                /* loop condition ends the loop */
            default:
                printf("  [!] Unknown option.\n");
                break;
        }
        pauseScreen();
    }

    /* Every change is saved immediately, so nothing is lost on exit. */
    printf("\n");
    printDoubleLine();
    printf("  All data is saved in the 'data' folder.\n");
    printf("  Thank you for using the Smart Factory Machine Monitoring System.\n");
    printf("  Monitor Machines. Detect Warnings. Prevent Downtime.  Goodbye!\n");
    printDoubleLine();
    return 0;
}
