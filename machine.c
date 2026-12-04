/*
 * machine.c
 * ---------------------------------------------------------------
 * 1. Shared helpers: headings, safe input reading and validation.
 * 2. Machine functions: register, search, display, save and load.
 * ---------------------------------------------------------------
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "machine.h"

/* =============================================================
 *  PART 1 - SHARED CONSOLE AND INPUT HELPERS
 * ============================================================= */

void printLine(void)
{
    printf("--------------------------------------------------------------------------\n");
}

void printDoubleLine(void)
{
    printf("==========================================================================\n");
}

/* Prints a title between two double lines, e.g. for each screen. */
void printHeading(const char *title)
{
    printf("\n");
    printDoubleLine();
    printf("  %s\n", title);
    printDoubleLine();
}

/* Waits for the user to press Enter before returning to the menu. */
void pauseScreen(void)
{
    char buffer[INPUT_LEN];
    readLine("\nPress Enter to return to the menu...", buffer, sizeof buffer);
}

/* Removes spaces/tabs at the start and end of the text (in place). */
void trimText(char *text)
{
    size_t length = strlen(text);
    size_t start = 0;

    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
    while (text[start] != '\0' && isspace((unsigned char)text[start])) {
        start++;
    }
    if (start > 0) {
        memmove(text, text + start, length - start + 1);  /* +1 copies '\0' */
    }
}

/* Converts every letter to upper case so "m101" and "M101" match. */
void toUpperCase(char *text)
{
    for (int i = 0; text[i] != '\0'; i++) {
        text[i] = (char)toupper((unsigned char)text[i]);
    }
}

/*
 * Safely reads one line of text using fgets (never gets/scanf("%s")).
 * Returns INPUT_OK, INPUT_EOF or INPUT_TOO_LONG.
 */
int readLine(const char *prompt, char *buffer, size_t size)
{
    size_t length;

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return INPUT_EOF;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';            /* remove the newline */
    } else if (length == size - 1) {
        /* Line was longer than the buffer: discard the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* keep reading until the end of the line */
        }
        buffer[0] = '\0';
        return INPUT_TOO_LONG;
    }

    trimText(buffer);
    return INPUT_OK;
}

/*
 * Asks for a whole number between min and max. Keeps asking until the
 * input is valid. Returns 1 on success, 0 if input ended (EOF).
 */
int readInt(const char *prompt, int min, int max, int *value)
{
    char buffer[INPUT_LEN];
    char *end;

    while (1) {
        int result = readLine(prompt, buffer, sizeof buffer);
        if (result == INPUT_EOF) {
            return 0;
        }
        if (result == INPUT_OK && buffer[0] != '\0') {
            long number = strtol(buffer, &end, 10);
            /* *end == '\0' means the WHOLE text was a number */
            if (*end == '\0' && number >= min && number <= max) {
                *value = (int)number;
                return 1;
            }
        }
        printf("  [!] Invalid input. Please enter a whole number from %d to %d.\n",
               min, max);
    }
}

/*
 * Asks for a decimal number between min and max. Keeps asking until the
 * input is valid. Returns 1 on success, 0 if input ended (EOF).
 */
int readDouble(const char *prompt, double min, double max, double *value)
{
    char buffer[INPUT_LEN];
    char *end;

    while (1) {
        int result = readLine(prompt, buffer, sizeof buffer);
        if (result == INPUT_EOF) {
            return 0;
        }
        if (result == INPUT_OK && buffer[0] != '\0') {
            double number = strtod(buffer, &end);
            /* Comparisons with "nan" are always false, so the range check
               also rejects "nan"; "inf" is rejected because it is > max. */
            if (*end == '\0' && number >= min && number <= max) {
                *value = number;
                return 1;
            }
        }
        printf("  [!] Invalid value. Please enter a number from %.2f to %.2f.\n",
               min, max);
    }
}

/*
 * Asks for non-empty text that fits in the buffer and does not contain
 * '|' (we use '|' to separate fields in the data files).
 * Returns 1 on success, 0 if input ended (EOF).
 */
int readText(const char *prompt, char *buffer, size_t size)
{
    char input[INPUT_LEN];

    while (1) {
        int result = readLine(prompt, input, sizeof input);
        if (result == INPUT_EOF) {
            return 0;
        }
        if (result == INPUT_TOO_LONG || strlen(input) >= size) {
            printf("  [!] Text is too long. Maximum %d characters allowed.\n",
                   (int)size - 1);
        } else if (input[0] == '\0') {
            printf("  [!] This field cannot be empty. Please try again.\n");
        } else if (strchr(input, '|') != NULL) {
            printf("  [!] The '|' character is not allowed. Please try again.\n");
        } else {
            strcpy(buffer, input);   /* safe: length was checked above */
            return 1;
        }
    }
}

/*
 * Reads a machine ID ONE time, converts it to upper case and checks
 * the format. Returns 1 if valid, 0 otherwise (error already printed).
 */
int readMachineId(const char *prompt, char id[ID_LEN])
{
    char input[INPUT_LEN];
    int result = readLine(prompt, input, sizeof input);

    if (result == INPUT_EOF) {
        return 0;
    }
    toUpperCase(input);
    if (result == INPUT_TOO_LONG || !isValidMachineId(input)) {
        printf("  [!] Invalid machine ID. Use 1-%d letters, digits or '-' (e.g. CNC-101).\n",
               ID_LEN - 1);
        return 0;
    }
    strcpy(id, input);   /* safe: isValidMachineId checked the length */
    return 1;
}

/* =============================================================
 *  PART 2 - MACHINE FUNCTIONS
 * ============================================================= */

/* Converts a status value into printable text. */
const char *statusToText(MachineStatus status)
{
    switch (status) {
        case STATUS_NORMAL:   return "NORMAL";
        case STATUS_WARNING:  return "WARNING";
        case STATUS_CRITICAL: return "CRITICAL";
        case STATUS_NO_DATA:
        default:              return "NO DATA";
    }
}

/* A valid ID has 1-10 characters: letters, digits or '-'. */
int isValidMachineId(const char *id)
{
    size_t length = strlen(id);

    if (length == 0 || length >= ID_LEN) {
        return 0;
    }
    for (size_t i = 0; i < length; i++) {
        if (!isalnum((unsigned char)id[i]) && id[i] != '-') {
            return 0;
        }
    }
    return 1;
}

/* Linear search: returns the array index of the machine, or -1. */
int findMachineIndex(const Machine machines[], int count, const char *id)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(machines[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

/* Menu option 2: adds a new machine after checking for duplicates. */
void registerMachine(Machine machines[], int *count)
{
    char id[ID_LEN];
    Machine *newMachine;

    printHeading("REGISTER NEW MACHINE");

    if (*count >= MAX_MACHINES) {
        printf("  [!] Machine list is full (%d machines). Cannot register more.\n",
               MAX_MACHINES);
        return;
    }

    printf("  Machine ID rules: 1-%d characters, letters/digits/'-' only.\n", ID_LEN - 1);
    printf("  IDs are stored in UPPER CASE (m101 becomes M101).\n\n");

    if (!readMachineId("  Enter Machine ID        : ", id)) {
        printf("  Registration cancelled.\n");
        return;
    }
    if (findMachineIndex(machines, *count, id) != -1) {
        printf("  [!] Machine ID '%s' already exists. Duplicate IDs are not allowed.\n", id);
        return;
    }

    /* Point to the next free slot in the array and fill it in. */
    newMachine = &machines[*count];
    strcpy(newMachine->id, id);

    if (!readText("  Enter Machine Name      : ", newMachine->name, NAME_LEN) ||
        !readText("  Enter Machine Type      : ", newMachine->type, TYPE_LEN) ||
        !readText("  Enter Operating Location: ", newMachine->location, LOCATION_LEN)) {
        printf("\n  Registration cancelled (input ended).\n");
        return;
    }

    newMachine->temperature = 0.0;
    newMachine->pressure = 0.0;
    newMachine->operatingHours = 0.0;
    newMachine->hasReading = 0;
    newMachine->status = STATUS_NO_DATA;
    (*count)++;   /* only now does the machine officially exist */

    if (saveMachines(machines, *count)) {
        printf("\n  [OK] Machine '%s' registered and saved successfully.\n", id);
    } else {
        printf("\n  [!] Machine registered for this session but could NOT be saved.\n");
    }
}

/* Prints every detail of one machine in a neat box. */
void printMachineDetails(const Machine *machine)
{
    printLine();
    printf("  Machine ID        : %s\n", machine->id);
    printf("  Name              : %s\n", machine->name);
    printf("  Type              : %s\n", machine->type);
    printf("  Location          : %s\n", machine->location);
    if (machine->hasReading) {
        printf("  Temperature       : %.2f C\n", machine->temperature);
        printf("  Pressure          : %.2f units\n", machine->pressure);
        printf("  Operating Hours   : %.2f h (since last maintenance)\n",
               machine->operatingHours);
    } else {
        printf("  Latest Reading    : No readings recorded yet\n");
    }
    printf("  Current Status    : %s\n", statusToText(machine->status));
    printLine();
}

/* Menu option 8: table of all registered machines. */
void displayAllMachines(const Machine machines[], int count)
{
    printHeading("ALL REGISTERED MACHINES");

    if (count == 0) {
        printf("  No machines registered yet. Use option 2 to register one.\n");
        return;
    }

    printf("  %-3s %-10s %-20s %-15s %-15s %-8s\n",
           "No.", "ID", "Name", "Type", "Location", "Status");
    printLine();
    for (int i = 0; i < count; i++) {
        /* %-20.20s = left-align in 20 columns and cut longer text */
        printf("  %-3d %-10s %-20.20s %-15.15s %-15.15s %-8s\n",
               i + 1, machines[i].id, machines[i].name, machines[i].type,
               machines[i].location, statusToText(machines[i].status));
    }
    printLine();
    printf("  Total machines: %d\n", count);
}

/* Removes the trailing newline / carriage return from a file line. */
static void removeLineEnding(char *line)
{
    line[strcspn(line, "\r\n")] = '\0';
}

/*
 * Loads machines from data/machines.txt.
 * File format (one machine per line):  ID|Name|Type|Location
 * Missing file  -> start empty.  Corrupted line -> skipped with a warning.
 * Returns the number of machines loaded.
 */
int loadMachines(Machine machines[], int maxCount)
{
    char line[FILE_LINE_LEN];
    int count = 0;
    int skipped = 0;
    FILE *file = fopen(MACHINES_FILE, "r");

    if (file == NULL) {
        printf("  [i] %s not found. Starting with no machines.\n", MACHINES_FILE);
        return 0;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        Machine temp;
        int used = 0;

        removeLineEnding(line);
        if (line[0] == '\0') {
            continue;                    /* ignore blank lines */
        }
        if (count >= maxCount) {
            printf("  [!] Machine limit reached; extra lines ignored.\n");
            break;
        }

        /* %n stores how many characters were read, so we can check that
           the WHOLE line matched the format (nothing extra left over). */
        if (sscanf(line, "%10[^|]|%40[^|]|%30[^|]|%40[^|]%n",
                   temp.id, temp.name, temp.type, temp.location, &used) != 4 ||
            line[used] != '\0' ||
            !isValidMachineId(temp.id) ||
            findMachineIndex(machines, count, temp.id) != -1) {
            skipped++;
            continue;
        }

        temp.temperature = 0.0;
        temp.pressure = 0.0;
        temp.operatingHours = 0.0;
        temp.hasReading = 0;
        temp.status = STATUS_NO_DATA;
        machines[count] = temp;          /* copy the whole structure */
        count++;
    }
    fclose(file);

    if (skipped > 0) {
        printf("  [!] Skipped %d corrupted or duplicate line(s) in %s.\n",
               skipped, MACHINES_FILE);
    }
    return count;
}

/*
 * Saves ALL machines, overwriting data/machines.txt ("w" mode).
 * Returns 1 on success, 0 on failure.
 */
int saveMachines(const Machine machines[], int count)
{
    FILE *file = fopen(MACHINES_FILE, "w");

    if (file == NULL) {
        printf("  [!] Error: cannot write %s. Make sure the 'data' folder exists\n"
               "      and run the program from inside the SmartFactory folder.\n",
               MACHINES_FILE);
        return 0;
    }
    for (int i = 0; i < count; i++) {
        fprintf(file, "%s|%s|%s|%s\n", machines[i].id, machines[i].name,
                machines[i].type, machines[i].location);
    }
    if (fclose(file) != 0) {
        printf("  [!] Error: problem while closing %s.\n", MACHINES_FILE);
        return 0;
    }
    return 1;
}
