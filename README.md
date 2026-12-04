# 🏭 Smart Factory Machine Monitoring System

### Monitor Machines. Detect Warnings. Prevent Downtime.

A menu-driven **C programming project** that simulates an industrial machine monitoring system. It allows users to register factory machines, enter operating readings, automatically identify machine conditions, manage maintenance records, and generate monitoring reports.

Built using **C Programming (C11)**, structures, arrays, functions, pointers, and file handling.

---

## 📌 Project Overview

In manufacturing industries, monitoring machine conditions is important for identifying potential problems and reducing unexpected downtime.

The Smart Factory Machine Monitoring System provides a simple software-based simulation where users can manually enter machine readings and monitor their operating conditions.

The application evaluates temperature, pressure, and operating hours against predefined demonstration thresholds and classifies each machine as:

- 🟢 NORMAL
- 🟡 WARNING
- 🔴 CRITICAL
- ⚪ NO DATA

**Important:** This is an educational simulation. It does not connect to physical sensors or control industrial equipment. Its thresholds are for learning purposes, not real-world industrial safety decisions.

---

## ✨ Key Features

| Feature | Description |
|---|---|
| Machine Registration | Register machines with unique IDs, names, types, and locations. |
| Machine Monitoring | Enter temperature, pressure, and operating-hour readings. |
| Automatic Status Detection | Classify machine conditions using predefined thresholds. |
| Dashboard | View machine statistics and machines requiring attention. |
| Machine Search | Search for machines and view their complete histories. |
| Maintenance Management | Add and view machine maintenance records. |
| Report Generation | Generate detailed machine monitoring reports. |
| Data Persistence | Automatically save information in text files. |
| Input Validation | Handle invalid inputs and duplicate machine IDs. |

---

## 🛠️ Technologies Used

- **Programming Language:** C
- **C Standard:** C11
- **Compiler:** GCC
- **Development Environment:** Visual Studio Code
- **Build Tool:** GNU Make (optional)
- **Data Storage:** Text files

### C Programming Concepts

This project demonstrates practical applications of:

- Structures and Enumerations
- Arrays and Pointers
- Functions and Header Files
- Conditional Statements
- Loops and Switch-Case
- String Handling
- File Handling
- Input Validation
- Modular Programming

---

## 📂 Project Structure

```text
SmartFactory/
│
├── main.c
│
├── machine.c
├── machine.h
│
├── monitoring.c
├── monitoring.h
│
├── maintenance.c
├── maintenance.h
│
├── data/
│   ├── machines.txt
│   ├── readings.txt
│   └── maintenance.txt
│
├── Makefile
└── README.md
```

### Module Explanation

| File | Responsibility |
|---|---|
| main.c | Main program, dashboard, and menu navigation |
| machine.c | Machine registration, searching, and file operations |
| machine.h | Machine structures and function declarations |
| monitoring.c | Reading management, status detection, and reports |
| monitoring.h | Monitoring thresholds and reading structures |
| maintenance.c | Maintenance record management |
| maintenance.h | Maintenance structures and declarations |

---

## ⚙️ Installation and Setup

### Step 1: Install GCC

Install GCC on your computer.

Check whether GCC is installed:

```bash
gcc --version
```

### Step 2: Clone the Repository

```bash
git clone YOUR_GITHUB_REPOSITORY_URL
```

Replace `YOUR_GITHUB_REPOSITORY_URL` with your actual GitHub repository URL.

### Step 3: Open the Project Folder

```bash
cd SmartFactory
```

### Step 4: Compile the Project

```bash
gcc -std=c11 -Wall -Wextra -pedantic main.c machine.c monitoring.c maintenance.c -o SmartFactory
```

### Step 5: Run the Application

**Windows PowerShell:**

```powershell
.\SmartFactory.exe
```

**Linux / macOS:**

```bash
./SmartFactory
```

### Optional: Using Makefile

```bash
make
make run
make clean
```

---

## 📊 Machine Monitoring Logic

The application uses predefined demonstration thresholds to evaluate machine readings.

| Parameter | Warning Threshold | Critical Threshold |
|---|---:|---:|
| Temperature | 70°C | 90°C |
| Pressure | 6 units | 8 units |
| Operating Hours | 500 hours | 1000 hours |

### How It Works

1. The user selects a registered machine.
2. The user enters temperature, pressure, and operating hours.
3. The system evaluates each parameter.
4. It determines the most severe condition.
5. The latest reading and machine status are saved.

### Example

Suppose a machine has these readings:

```text
Temperature    : 82°C
Pressure       : 8.6 units
Operating Hours: 610 hours
```

The resulting status is:

```text
Temperature    : WARNING
Pressure       : CRITICAL
Operating Hours: WARNING

Overall Status: CRITICAL
```

The most severe parameter determines the overall machine status.

---

## 🖥️ Application Modules

The application provides nine main menu options:

1. Dashboard
2. Register New Machine
3. Enter Machine Readings
4. View Machine Status
5. Search Machine
6. Maintenance Management
7. Generate Reports
8. View All Machines
9. Exit

---

## 💾 Data Storage

The project uses text files to store information.

| File | Stored Information |
|---|---|
| machines.txt | Machine details |
| readings.txt | Machine monitoring readings |
| maintenance.txt | Maintenance history |

Data is saved automatically when records are added, allowing information to remain available after restarting the application.

---

## 🧪 Testing

The project includes an automated test script named `run_tests.sh` in the supplied project archive.

The existing project documentation reports:

- 76 automated checks passed.
- 0 failed checks.
- GCC compilation testing.
- Input validation testing.
- File persistence testing.
- AddressSanitizer and UndefinedBehaviorSanitizer testing.

Testing was reported on Linux using GCC 13.3. Windows has not been directly tested.

---

## 🎯 Project Objectives

- Understand real-world applications of C programming.
- Develop logical thinking and problem-solving skills.
- Learn modular programming.
- Understand file handling and data persistence.
- Implement basic monitoring and classification logic.
- Build a practical foundation for future Data Science projects.

---

## 🚀 Future Improvements

Some potential improvements for future versions include:

- Real-time sensor integration.
- Graphical monitoring dashboard.
- Machine-specific monitoring thresholds.
- Historical data visualization.
- Predictive maintenance analysis.
- CSV report export.
- Python-based data analytics.
- Database integration.
- Machine performance trend analysis.

---

## ⚠️ Limitations

- Machine readings are entered manually.
- No physical sensors are connected.
- Thresholds are demonstration values.
- Data is stored in text files rather than a database.
- The application uses fixed-size arrays.
- The application does not provide real industrial safety monitoring.

---

## 👨‍💻 Developer

**Project:** Smart Factory Machine Monitoring System

**Category:** C Programming | Machine Monitoring | Industrial Simulation

**Technology:** C Programming (C11)

**Development Level:** Beginner to Intermediate

**Purpose:** Educational and academic project.

---

## ⭐ Acknowledgements

Developed as a practical learning project to explore C programming concepts through an industrial machine monitoring simulation.

If you find this project useful, consider giving the repository a ⭐ on GitHub.

---

**Smart Factory Machine Monitoring System**

*Monitor Machines. Detect Warnings. Prevent Downtime.*
