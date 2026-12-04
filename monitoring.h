/*
 * monitoring.h
 * ---------------------------------------------------------------
 * Readings, thresholds, status classification and reports.
 *
 * IMPORTANT: The threshold values below are DEMONSTRATION values
 * chosen for learning. They are NOT industrial safety standards
 * and must never be used to protect real equipment.
 *
 * To "configure" the thresholds, change the numbers below and
 * recompile. Every WARNING limit must be smaller than its
 * CRITICAL limit (the program checks this at start-up).
 * ---------------------------------------------------------------
 */
#ifndef MONITORING_H
#define MONITORING_H

#include "machine.h"
#include "maintenance.h"

#define MAX_READINGS  1000
#define READINGS_FILE "data/readings.txt"

/* ---------- Educational thresholds (editable) ---------- */
#define TEMP_WARNING_LIMIT       70.0    /* Celsius                       */
#define TEMP_CRITICAL_LIMIT      90.0
#define PRESSURE_WARNING_LIMIT    6.0    /* illustrative pressure units   */
#define PRESSURE_CRITICAL_LIMIT   8.0
#define HOURS_WARNING_LIMIT     500.0    /* hours since last maintenance  */
#define HOURS_CRITICAL_LIMIT   1000.0

/* ---------- Accepted input ranges (anything outside is rejected) ---------- */
#define TEMP_MIN      -50.0
#define TEMP_MAX      300.0
#define PRESSURE_MIN    0.0
#define PRESSURE_MAX   20.0
#define HOURS_MIN       0.0
#define HOURS_MAX  100000.0

/* All six limits kept together so they can be passed to functions. */
typedef struct {
    double tempWarning;
    double tempCritical;
    double pressureWarning;
    double pressureCritical;
    double hoursWarning;
    double hoursCritical;
} Thresholds;

/* One simulated sensor reading for one machine. */
typedef struct {
    char machineId[ID_LEN];
    double temperature;
    double pressure;
    double operatingHours;
    MachineStatus status;   /* calculated, not stored in the file */
} Reading;

/* ---------- Threshold and status logic ---------- */
Thresholds    getDefaultThresholds(void);
int           areThresholdsValid(const Thresholds *limits);
void          displayThresholds(const Thresholds *limits);
MachineStatus classifyValue(double value, double warningLimit, double criticalLimit);
MachineStatus mostSevereStatus(MachineStatus first, MachineStatus second);
MachineStatus classifyReading(double temperature, double pressure,
                              double operatingHours, const Thresholds *limits);
int           countMachinesByStatus(const Machine machines[], int count,
                                    MachineStatus status);

/* ---------- Menu actions ---------- */
void enterMachineReadings(Machine machines[], int machineCount,
                          Reading readings[], int *readingCount,
                          const Thresholds *limits);
void displayMachineStatus(const Machine machines[], int count,
                          const Thresholds *limits);
void displayReadingHistory(const Reading readings[], int readingCount,
                           const char *machineId);
void generateReport(const Machine machines[], int machineCount,
                    const Reading readings[], int readingCount,
                    const MaintenanceRecord records[], int recordCount,
                    const Thresholds *limits);

/* ---------- File handling ---------- */
int loadReadings(Reading readings[], int maxCount, Machine machines[],
                 int machineCount, const Thresholds *limits);
int appendReadingToFile(const Reading *reading);

#endif /* MONITORING_H */
