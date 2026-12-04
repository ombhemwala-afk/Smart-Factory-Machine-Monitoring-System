/*
 * maintenance.h
 * ---------------------------------------------------------------
 * Maintenance records: add a record, view history, save and load.
 * ---------------------------------------------------------------
 */
#ifndef MAINTENANCE_H
#define MAINTENANCE_H

#include "machine.h"

#define MAX_RECORDS      500
#define DATE_LEN         11    /* "YYYY-MM-DD" + '\0'        */
#define DESC_LEN         101   /* description: 100 chars max */
#define MAINTENANCE_FILE "data/maintenance.txt"

/* One maintenance job carried out on one machine. */
typedef struct {
    char machineId[ID_LEN];
    char date[DATE_LEN];
    char description[DESC_LEN];
} MaintenanceRecord;

int  isValidDate(const char *date);
int  countRecordsForMachine(const MaintenanceRecord records[], int recordCount,
                            const char *machineId);
void addMaintenanceRecord(const Machine machines[], int machineCount,
                          MaintenanceRecord records[], int *recordCount);
void displayAllMaintenance(const MaintenanceRecord records[], int recordCount);
void displayMaintenanceForMachine(const MaintenanceRecord records[],
                                  int recordCount, const char *machineId);
void maintenanceMenu(const Machine machines[], int machineCount,
                     MaintenanceRecord records[], int *recordCount);
int  loadMaintenance(MaintenanceRecord records[], int maxCount,
                     const Machine machines[], int machineCount);
int  appendMaintenanceToFile(const MaintenanceRecord *record);

#endif /* MAINTENANCE_H */
