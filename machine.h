/*
 * machine.h
 * ---------------------------------------------------------------
 * Smart Factory Machine Monitoring System
 * "Monitor Machines. Detect Warnings. Prevent Downtime."
 *
 * This header defines the Machine structure, the machine status
 * values, and the functions used to register, display, save and
 * load machines. It also declares small shared helper functions
 * for safe keyboard input and neat console headings.
 *
 * EDUCATIONAL SIMULATION ONLY - no real sensors are connected.
 * ---------------------------------------------------------------
 */
#ifndef MACHINE_H
#define MACHINE_H

#include <stddef.h>   /* for size_t */

/* ---------- Size limits (change these to allow more data) ---------- */
#define MAX_MACHINES   100   /* maximum machines the array can hold     */
#define ID_LEN         11    /* machine ID: up to 10 characters + '\0'  */
#define NAME_LEN       41    /* machine name: up to 40 characters       */
#define TYPE_LEN       31    /* machine type: up to 30 characters       */
#define LOCATION_LEN   41    /* location: up to 40 characters           */
#define INPUT_LEN      128   /* size of the buffer used for user input  */
#define FILE_LINE_LEN  256   /* size of the buffer used to read a line  */

#define MACHINES_FILE "data/machines.txt"

/* ---------- Return values of readLine() ---------- */
#define INPUT_OK        1    /* a line was read successfully            */
#define INPUT_EOF       0    /* no more input (end of file / Ctrl+D/Z)  */
#define INPUT_TOO_LONG -1    /* the user typed more than the buffer size */

/*
 * Machine status values.
 * The ORDER matters: a larger number means a more severe status.
 * This lets us find the "most severe" status by simply comparing.
 */
typedef enum {
    STATUS_NO_DATA  = 0,   /* machine has no readings yet */
    STATUS_NORMAL   = 1,
    STATUS_WARNING  = 2,
    STATUS_CRITICAL = 3
} MachineStatus;

/* One registered machine together with its LATEST reading. */
typedef struct {
    char id[ID_LEN];              /* unique ID, e.g. "CNC-101"            */
    char name[NAME_LEN];          /* e.g. "Lathe Alpha"                   */
    char type[TYPE_LEN];          /* e.g. "CNC Lathe"                     */
    char location[LOCATION_LEN];  /* e.g. "Hall A - Bay 2"                */
    double temperature;           /* latest temperature in Celsius        */
    double pressure;              /* latest pressure (illustrative units) */
    double operatingHours;        /* hours since last maintenance         */
    int hasReading;               /* 1 = a reading exists, 0 = none yet   */
    MachineStatus status;         /* status of the latest reading         */
} Machine;

/* ---------- Shared console and input helpers ---------- */
void printLine(void);
void printDoubleLine(void);
void printHeading(const char *title);
void pauseScreen(void);
void trimText(char *text);
void toUpperCase(char *text);
int  readLine(const char *prompt, char *buffer, size_t size);
int  readInt(const char *prompt, int min, int max, int *value);
int  readDouble(const char *prompt, double min, double max, double *value);
int  readText(const char *prompt, char *buffer, size_t size);
int  readMachineId(const char *prompt, char id[ID_LEN]);

/* ---------- Machine functions ---------- */
const char *statusToText(MachineStatus status);
int  isValidMachineId(const char *id);
int  findMachineIndex(const Machine machines[], int count, const char *id);
void registerMachine(Machine machines[], int *count);
void printMachineDetails(const Machine *machine);
void displayAllMachines(const Machine machines[], int count);
int  loadMachines(Machine machines[], int maxCount);
int  saveMachines(const Machine machines[], int count);

#endif /* MACHINE_H */
