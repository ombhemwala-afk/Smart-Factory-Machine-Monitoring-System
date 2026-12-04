#!/usr/bin/env bash
# ------------------------------------------------------------------
# Automated tests for the Smart Factory Machine Monitoring System.
# Runs the real program with scripted keyboard input (stdin) in a
# temporary folder, so the project's own data files are not changed.
# Usage:  bash run_tests.sh
# ------------------------------------------------------------------
set -u
PROJECT="$(cd "$(dirname "$0")/SmartFactory" && pwd)"
WORK="$(mktemp -d)"
PASS=0
FAIL=0

check() {   # check "description" "fixed text expected" file
    if grep -qF -- "$2" "$3"; then
        PASS=$((PASS + 1)); echo "  PASS  $1"
    else
        FAIL=$((FAIL + 1)); echo "  FAIL  $1   (expected: $2)"
    fi
}
check_not() {   # check_not "description" "text that must NOT appear" file
    if grep -qF -- "$2" "$3"; then
        FAIL=$((FAIL + 1)); echo "  FAIL  $1   (unexpected: $2)"
    else
        PASS=$((PASS + 1)); echo "  PASS  $1"
    fi
}
check_count() {   # check_count "description" "text" expectedCount file
    local n; n=$(grep -cF -- "$2" "$4")
    if [ "$n" -eq "$3" ]; then
        PASS=$((PASS + 1)); echo "  PASS  $1"
    else
        FAIL=$((FAIL + 1)); echo "  FAIL  $1   (found $n, expected $3)"
    fi
}
run() {   # run <input-file> <output-file>  (inside $WORK)
    (cd "$WORK" && timeout 10 ./SmartFactory < "$1" > "$2" 2>&1; echo "exit=$?" >> "$2")
}

echo "== 1. Folder structure =="
for f in main.c machine.h machine.c monitoring.h monitoring.c maintenance.h \
         maintenance.c data/machines.txt data/readings.txt data/maintenance.txt \
         README.md Makefile; do
    if [ -f "$PROJECT/$f" ]; then PASS=$((PASS+1)); echo "  PASS  exists: $f"
    else FAIL=$((FAIL+1)); echo "  FAIL  missing: $f"; fi
done

echo "== 2. Compilation =="
(cd "$PROJECT" && gcc main.c machine.c monitoring.c maintenance.c -o "$WORK/plain" 2> "$WORK/plain.log")
check_count "direct gcc command compiles with no messages" "" 0 "$WORK/plain.log"
(cd "$PROJECT" && gcc -std=c11 -Wall -Wextra -pedantic -Wshadow -Wconversion \
    main.c machine.c monitoring.c maintenance.c -o "$WORK/strict" 2> "$WORK/strict.log")
check_count "strict C11 build (-Wall -Wextra -pedantic -Wshadow -Wconversion): 0 warnings" "warning" 0 "$WORK/strict.log"
# The test binary uses AddressSanitizer + UBSan to catch memory errors.
(cd "$PROJECT" && gcc -std=c11 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    main.c machine.c monitoring.c maintenance.c -o "$WORK/SmartFactory")
mkdir -p "$WORK/data"

echo "== 3. Fresh start with missing data files =="
printf '1\n\n9\n' > "$WORK/in3"; run in3 out3
check "missing machines.txt handled" "data/machines.txt not found" "$WORK/out3"
check "dashboard shows 0 machines" "Total Registered Machines : 0" "$WORK/out3"
check "clean exit message" "Goodbye!" "$WORK/out3"
check "exit code 0" "exit=0" "$WORK/out3"

echo "== 4. Register machines, duplicates and invalid input =="
cat > "$WORK/in4" <<'EOF'
2
cnc-101
Lathe Alpha
CNC Lathe
Hall A - Bay 2

2
CNC-101

2
cnc-101

2
bad id!

2
P-202

Press|One
Hydraulic Press One
AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA
Hydraulic Press
Hall B

2
BOIL-303
Boiler Unit
Steam Boiler
Utility Block

2
pump-404
Coolant Pump
Pump
Hall C

8

9
EOF
run in4 out4
check "machine registered (lower case ID converted)" "Machine 'CNC-101' registered and saved" "$WORK/out4"
check "duplicate ID rejected" "Machine ID 'CNC-101' already exists" "$WORK/out4"
check_count "duplicate ID rejected twice (CNC-101 and lower-case cnc-101)" "Machine ID 'CNC-101' already exists" 2 "$WORK/out4"
check "invalid ID format rejected" "Invalid machine ID" "$WORK/out4"
check "empty name rejected" "This field cannot be empty" "$WORK/out4"
check "'|' character rejected" "The '|' character is not allowed" "$WORK/out4"
check "too-long text rejected" "Text is too long. Maximum 30 characters" "$WORK/out4"
check "view all lists 4 machines" "Total machines: 4" "$WORK/out4"
check_count "machines.txt has 4 lines" "|" 4 "$WORK/data/machines.txt"

echo "== 5. Readings: NORMAL / WARNING / CRITICAL / boundaries / invalid =="
cat > "$WORK/in5" <<'EOF'
3
CNC-101
abc
999
nan
inf
65.5
-1
4.2
120

3
P-202
70
5
100

3
BOIL-303
50
8
100

3
NOPE-1

3
PUMP-404
40
3
100001
1000

4

1

9
EOF
run in5 out5
check "non-numeric/out-of-range/nan/inf temperature rejected" "Please enter a number from -50.00 to 300.00" "$WORK/out5"
check_count "4 invalid temperature attempts rejected" "Please enter a number from -50.00 to 300.00" 4 "$WORK/out5"
check "negative pressure rejected" "Please enter a number from 0.00 to 20.00" "$WORK/out5"
check "out-of-range hours rejected" "Please enter a number from 0.00 to 100000.00" "$WORK/out5"
check "NORMAL reading" "OVERALL STATUS (most severe): NORMAL" "$WORK/out5"
check "temp exactly 70 (boundary) -> WARNING" "OVERALL STATUS (most severe): WARNING" "$WORK/out5"
check "pressure exactly 8 -> CRITICAL" "OVERALL STATUS (most severe): CRITICAL" "$WORK/out5"
check_count "two CRITICAL results (pressure 8, hours 1000)" "OVERALL STATUS (most severe): CRITICAL" 2 "$WORK/out5"
check "reading for unknown machine rejected" "No machine found with ID 'NOPE-1'" "$WORK/out5"
check "status overview counts" "NORMAL: 1   WARNING: 1   CRITICAL: 2   NO DATA: 0" "$WORK/out5"
check "dashboard NORMAL count" "NORMAL Machines           : 1" "$WORK/out5"
check "dashboard WARNING count" "WARNING Machines          : 1" "$WORK/out5"
check "dashboard CRITICAL count" "CRITICAL Machines         : 2" "$WORK/out5"
check_count "readings.txt has 4 lines" "|" 4 "$WORK/data/readings.txt"

echo "== 6. Search existing and nonexistent machine =="
printf '5\nboil-303\n\n5\nXYZ-999\n\n5\n\n\n9\n' > "$WORK/in6"; run in6 out6
check "existing machine found" "[OK] Machine found." "$WORK/out6"
check "details: pressure shown" "Pressure          : 8.00 units" "$WORK/out6"
check "details: status shown" "Current Status    : CRITICAL" "$WORK/out6"
check "nonexistent machine reported" "No machine found with ID 'XYZ-999'" "$WORK/out6"
check "empty ID rejected" "Invalid machine ID" "$WORK/out6"

echo "== 7. Maintenance management =="
cat > "$WORK/in7" <<'EOF'
6
0
1
BOIL-303
2026-02-30
2026-13-01
03-12-2026
2026-12-03
Replaced pressure relief valve

1
GHOST

1
P-202
2028-02-29
Cooled down and cleaned heat exchanger

2

3
boil-303

3
GHOST

4
1

9
EOF
run in7 out7
check "invalid submenu choice rejected" "Please enter a whole number from 1 to 4" "$WORK/out7"
check_count "3 invalid dates rejected" "Invalid date" 3 "$WORK/out7"
check "maintenance added" "Maintenance record added and saved for BOIL-303" "$WORK/out7"
check "leap-day date accepted" "Maintenance record added and saved for P-202" "$WORK/out7"
check "unknown machine rejected" "No machine found with ID 'GHOST'" "$WORK/out7"
check "view all history total" "Total records: 2" "$WORK/out7"
check "view one machine history" "Replaced pressure relief valve" "$WORK/out7"
check "dashboard maintenance count" "Total Maintenance Records : 2" "$WORK/out7"

echo "== 8. Invalid main menu input =="
printf '0\n10\nabc\n\n-3\n1.5\n%0200d\n8\n\n9\n' 7 > "$WORK/in8"; run in8 out8
check_count "7 invalid choices rejected (0,10,abc,empty,-3,1.5,200-char line)" "Please enter a whole number from 1 to 9" 7 "$WORK/out8"
check "program still works after invalid input" "ALL REGISTERED MACHINES" "$WORK/out8"

echo "== 9. Report =="
printf '7\n\n9\n' > "$WORK/in9"; run in9 out9
check "report title" "SMART FACTORY - MACHINE MONITORING REPORT" "$WORK/out9"
check "report totals" "Total registered machines : 4" "$WORK/out9"
check "report status counts" "CRITICAL : 2" "$WORK/out9"
check "report machine-wise readings" "[PUMP-404] Coolant Pump" "$WORK/out9"
check "report maintenance section" "Total records: 2" "$WORK/out9"
check "report thresholds disclaimer" "NOT safety standards" "$WORK/out9"

echo "== 10. Persistence after restart =="
printf '1\n\n9\n' > "$WORK/in10"; run in10 out10
check "reloaded counts" "Loaded 4 machine(s), 4 reading(s), 2 maintenance record(s)." "$WORK/out10"
check "reloaded CRITICAL count" "CRITICAL Machines         : 2" "$WORK/out10"
check "attention list after restart" "BOIL-303" "$WORK/out10"

echo "== 11. Corrupted data files =="
cp -r "$WORK/data" "$WORK/data_backup"
printf 'garbage line without separators\nCNC-101|Duplicate|X|Y\nBAD ID|A|B|C\n' >> "$WORK/data/machines.txt"
printf 'CNC-101|hot|1|1\nUNKNOWN|20|1|1\nCNC-101|20|1|1|extra\nP-202|999|1|1\n' >> "$WORK/data/readings.txt"
printf 'CNC-101|2026-99-99|Bad date\nCNC-101|no-pipes\n' >> "$WORK/data/maintenance.txt"
printf '1\n\n9\n' > "$WORK/in11"; run in11 out11
check "corrupted machine lines skipped" "Skipped 3 corrupted or duplicate line(s) in data/machines.txt" "$WORK/out11"
check "corrupted reading lines skipped" "Skipped 4 corrupted or unknown-machine line(s) in data/readings.txt" "$WORK/out11"
check "corrupted maintenance lines skipped" "Skipped 2 corrupted or unknown-machine line(s) in data/maintenance.txt" "$WORK/out11"
check "valid data still loaded" "Loaded 4 machine(s), 4 reading(s), 2 maintenance record(s)." "$WORK/out11"
rm -rf "$WORK/data"; mv "$WORK/data_backup" "$WORK/data"

echo "== 12. Missing data folder (cannot save) =="
mv "$WORK/data" "$WORK/data_hidden"
printf '2\nNEW-1\nName\nType\nPlace\n\n9\n' > "$WORK/in12"; run in12 out12
check "save error reported, no crash" "cannot write data/machines.txt" "$WORK/out12"
check "exit still clean" "exit=0" "$WORK/out12"
mv "$WORK/data_hidden" "$WORK/data"

echo "== 13. Input ends unexpectedly (EOF) =="
printf '2\nEOF-1\nHalf' > "$WORK/in13"; run in13 out13
check "EOF during registration handled" "Registration cancelled" "$WORK/out13"
check "clean exit after EOF" "exit=0" "$WORK/out13"
check_not "half-entered machine not saved" "EOF-1" "$WORK/data/machines.txt"

echo "== 14. Memory safety (AddressSanitizer/UBSan) =="
cat "$WORK"/out* > "$WORK/all_outputs"
check_not "no AddressSanitizer errors" "AddressSanitizer" "$WORK/all_outputs"
check_not "no undefined-behaviour errors" "runtime error" "$WORK/all_outputs"

echo
echo "RESULT: $PASS passed, $FAIL failed"
rm -rf "$WORK"
[ "$FAIL" -eq 0 ]
