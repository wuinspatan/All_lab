/*
 * main.c – Lab10: All Labs Combined Launcher
 * Mr. Natthapong Chuayjong    ID: 67543206095-1
 *
 * Combines:
 *   Lab5  - CPU Scheduling Simulation
 *   Lab6  - Banker's Algorithm
 *   Lab9  - Bank Management System (File System)
 */
#include <stdio.h>
#include <stdlib.h>
#include "lab5.h"
#include "lab6.h"
#include "lab9.h"

static void clear_screen(void) {
    fputs("\033[H\033[2J", stdout);
    fflush(stdout);
}

int main(void) {
    int choice;
    char buf[32];

    while (1) {
        clear_screen();

        printf("=====================================================\n");
        printf("      RMUTL68 Operating System - All Labs\n");
        printf("      Mr. Natthapong Chuayjong  67543206095-1\n");
        printf("=====================================================\n");
        printf("  1. Lab 5 - CPU Scheduling Simulation\n");
        printf("  2. Lab 6 - Banker's Algorithm\n");
        printf("  3. Lab 9 - File System\n");
        printf("  0. Exit Program\n");
        printf("=====================================================\n");
        printf("\n  Select lab to run: ");

        if (fgets(buf, sizeof(buf), stdin) == NULL) continue;
        if (sscanf(buf, "%d", &choice) != 1) {
            printf("  [!] Please enter a number.\n");
            printf("  Press Enter to continue...");
            while (getchar() != '\n');
            continue;
        }

        switch (choice) {
            case 1:
                clear_screen();
                printf("\n  >>> Launching Lab 5: CPU Scheduling <<<\n");
                run_lab5();
                break;
            case 2:
                clear_screen();
                printf("\n  >>> Launching Lab 6: Banker's Algorithm <<<\n");
                run_lab6();
                printf("\n  Press Enter to return to main menu...");
                if (fgets(buf, sizeof(buf), stdin)) { /* ignore content, just waiting for Enter */ }
                break;
            case 3:
                clear_screen();
                printf("\n  >>> Launching Lab 9: Bank Management System <<<\n");
                run_lab9();
                break;
            case 0:
                clear_screen();
                printf("\n  Thank you for using the program!\n");
                printf("  Mr. Natthapong Chuayjong  67543206095-1\n\n");
                return EXIT_SUCCESS;
            default:
                printf("  [!] Invalid choice. Please select 0-3.\n");
                printf("  Press Enter to continue...");
                while (getchar() != '\n');
        }
    }

    return EXIT_SUCCESS;
}
