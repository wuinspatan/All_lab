# Lab10 All-in-One Project Structure

This project combines Lab 5, Lab 6, and Lab 9 into a single unified application. It is organized into a professional directory structure optimized for WSL and nix-shell.

## 📁 Directory Tree

```text
Lab10_All_/
├── Makefile            # Build script using gcc
├── shell.nix           # Nix-shell development environment
├── lab10_all           # Compiled binary (after make)
├── include/            # Header files (.h)
│   ├── lab5.h
│   ├── lab6.h
│   └── lab9.h
├── src/                # Source code files (.c)
│   ├── main.c          # Top-level menu launcher
│   ├── lab5.c          # CPU Scheduling Simulation
│   ├── lab6.c          # Banker's Algorithm
│   └── lab9.c          # Bank Management System
├── obj/                # Object files (created during build)
└── data/               # Persistent CSV data (created at runtime)
    ├── users.csv
    ├── accounts.csv
    └── transactions.csv
```

## 🚀 How to Run

1. **Enter Development Shell**:
   ```bash
   nix-shell
   ```
2. **Compile**:
   ```bash
   make
   ```
3. **Execute**:
   ```bash
   ./lab10_all
   ```

## 📝 Lab Details

- **Lab 5**: CPU Scheduling Simulation (SJF, Round Robin, Priority).
- **Lab 6**: Banker's Algorithm for Safe State and Deadlock Avoidance.
- **Lab 9**: Bank Management System using a file-based database (CSV).
