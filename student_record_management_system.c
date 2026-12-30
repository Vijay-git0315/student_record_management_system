/*
 * Student Record Management System
 * Language: C (C11)
 *
 * Features:
 * - Add student records; roll numbers start at 101 and increase automatically.
 * - Display all records.
 * - Modify name or percentage by roll number or name.
 * - Delete by roll number or name with confirmation.
 * - Sort a displayed copy by name or percentage (stored order is unchanged).
 * - Display records in reverse order (newest first).
 * - Save/load records using student.txt.
 *
 * Names are one word, as specified in the supplied Student Guide.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#define NAME_LEN 50
#define MAX_STUDENTS 500
#define DATA_FILE "student.txt"
#define RULE "----------------------------------------------------------------"

typedef struct {
    int rollNo;
    char name[NAME_LEN];
    float percentage;
} Student;

static Student students[MAX_STUDENTS];
static int studentCount = 0;
static int nextRollNo = 101;

/* Read a complete line and remove its trailing newline. */
static int readLine(const char *prompt, char *buffer, size_t size)
{
    int ch;
    size_t len;

    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL)
        return 0;

    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* Discard excess input. */
        }
    }
    return 1;
}

static char getChoice(const char *prompt, const char *allowed)
{
    char line[32];
    char key;

    for (;;) {
        if (!readLine(prompt, line, sizeof line))
            return 'E';

        if (line[0] == '\0' || line[1] != '\0') {
            puts("Please enter one valid menu letter.");
            continue;
        }

        key = (char)toupper((unsigned char)line[0]);
        if (strchr(allowed, key) != NULL)
            return key;

        puts("Invalid choice. Please try again.");
    }
}

static int getInteger(const char *prompt, int *value)
{
    char line[64], extra;
    long number;

    for (;;) {
        if (!readLine(prompt, line, sizeof line))
            return 0;

        errno = 0;
        if (sscanf(line, " %ld %c", &number, &extra) == 1 &&
            errno == 0 && number >= 0 && number <= 2147483647L) {
            *value = (int)number;
            return 1;
        }
        puts("Please enter a valid whole number.");
    }
}

static int getPercentage(const char *prompt, float *value)
{
    char line[64], extra;
    float number;

    for (;;) {
        if (!readLine(prompt, line, sizeof line))
            return 0;

        if (sscanf(line, " %f %c", &number, &extra) == 1 &&
            number >= 0.0f && number <= 100.0f) {
            *value = number;
            return 1;
        }
        puts("Percentage must be a number between 0 and 100.");
    }
}

static int getName(const char *prompt, char name[NAME_LEN])
{
    for (;;) {
        if (!readLine(prompt, name, NAME_LEN))
            return 0;

        if (name[0] == '\0') {
            puts("Name cannot be empty.");
            continue;
        }

        if (strpbrk(name, " \t") != NULL) {
            puts("Please enter a single name without spaces.");
            continue;
        }

        return 1;
    }
}

static int confirm(const char *prompt)
{
    return getChoice(prompt, "YN") == 'Y';
}

static void pauseScreen(void)
{
    char line[8];
    (void)readLine("\nPress Enter to continue...", line, sizeof line);
}

static int compareIgnoreCase(const char *a, const char *b)
{
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb)
            return ca - cb;
        ++a;
        ++b;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static int findByRoll(int rollNo)
{
    int i;
    for (i = 0; i < studentCount; ++i) {
        if (students[i].rollNo == rollNo)
            return i;
    }
    return -1;
}

static int findByName(const char *name)
{
    int i;
    for (i = 0; i < studentCount; ++i) {
        if (compareIgnoreCase(students[i].name, name) == 0)
            return i;
    }
    return -1;
}

static void displayHeader(void)
{
    puts(RULE);
    printf("| %-8s | %-30s | %-12s |\n",
           "Roll No", "Student Name", "Percentage");
    puts(RULE);
}

static void displayOne(const Student *student)
{
    printf("| %-8d | %-30s | %9.2f%% |\n",
           student->rollNo, student->name, student->percentage);
}

static void displayAll(void)
{
    int i;

    if (studentCount == 0) {
        puts("\nNo Records Available.");
        return;
    }

    puts("\nSTUDENT RECORDS");
    displayHeader();
    for (i = 0; i < studentCount; ++i)
        displayOne(&students[i]);
    puts(RULE);
    printf("Total Records: %d\n", studentCount);
}

static int saveRecords(void)
{
    FILE *file = fopen(DATA_FILE, "w");
    int i;

    if (file == NULL) {
        perror("Unable to save records");
        return 0;
    }

    for (i = 0; i < studentCount; ++i) {
        if (fprintf(file, "%d|%s|%.2f\n",
                    students[i].rollNo,
                    students[i].name,
                    students[i].percentage) < 0) {
            puts("Error while writing records.");
            fclose(file);
            return 0;
        }
    }

    if (fclose(file) != 0) {
        puts("Error while closing the data file.");
        return 0;
    }

    puts("Records saved successfully.");
    return 1;
}

static void loadRecords(void)
{
    FILE *file = fopen(DATA_FILE, "r");
    char line[160], name[NAME_LEN], extra;
    int rollNo;
    float percentage;
    int largestRoll = 100;

    if (file == NULL) {
        /* First run: no data file exists yet. */
        return;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        if (sscanf(line, "%d|%49[^|]|%f %c",
                   &rollNo, name, &percentage, &extra) == 3) {
            if (studentCount >= MAX_STUDENTS) {
                puts("Maximum record limit reached. Some records were not loaded.");
                break;
            }
            if (rollNo >= 101 && name[0] != '\0' &&
                percentage >= 0.0f && percentage <= 100.0f &&
                findByRoll(rollNo) == -1) {
                students[studentCount].rollNo = rollNo;
                strcpy(students[studentCount].name, name);
                students[studentCount].percentage = percentage;
                ++studentCount;
                if (rollNo > largestRoll)
                    largestRoll = rollNo;
            }
        } else {
            printf("Skipping an invalid row in %s.\n", DATA_FILE);
        }
    }

    fclose(file);
    nextRollNo = largestRoll + 1;
    if (nextRollNo < 101)
        nextRollNo = 101;
}

static void addStudent(void)
{
    char name[NAME_LEN];
    float percentage;
    char more;

    do {
        if (studentCount >= MAX_STUDENTS) {
            puts("Student record limit reached.");
            return;
        }

        printf("\nNew Roll Number: %d\n", nextRollNo);
        if (!getName("Enter Student Name: ", name) ||
            !getPercentage("Enter Percentage (0-100): ", &percentage))
            return;

        students[studentCount].rollNo = nextRollNo;
        strcpy(students[studentCount].name, name);
        students[studentCount].percentage = percentage;
        ++studentCount;
        ++nextRollNo;

        puts("Student record added successfully.");
        more = getChoice("Do you want to add more (Y/N)? ", "YN");
    } while (more == 'Y');
}

static void deleteAt(int index)
{
    int i;
    for (i = index; i < studentCount - 1; ++i)
        students[i] = students[i + 1];
    --studentCount;
}

static void searchMenu(int deleting)
{
    char name[NAME_LEN];
    int rollNo, index;
    char key;

    for (;;) {
        printf("\n%s STUDENT RECORD\n", deleting ? "DELETE" : "MODIFY");
        puts("[R] Search by Roll Number");
        puts("[N] Search by Student Name");
        puts("[B] Back to Main Menu");
        key = getChoice("Enter choice: ", "RNB");

        if (key == 'B')
            return;

        if (key == 'R') {
            if (!getInteger("Enter Roll Number: ", &rollNo))
                return;
            index = findByRoll(rollNo);
        } else {
            if (!getName("Enter Student Name: ", name))
                return;
            index = findByName(name);
        }

        if (index == -1) {
            puts("Record Not Found.");
            continue;
        }

        puts("\nRecord found:");
        displayHeader();
        displayOne(&students[index]);
        puts(RULE);

        if (deleting) {
            if (confirm("Delete this record? (Y/N): ")) {
                deleteAt(index);
                puts("Record deleted successfully.");
            } else {
                puts("Deletion cancelled.");
            }
        } else {
            char newName[NAME_LEN];
            float newPercentage;
            Student updated = students[index];

            puts("[N] Modify Student Name");
            puts("[P] Modify Percentage");
            puts("[B] Back");
            key = getChoice("Enter choice: ", "NPB");

            if (key == 'B')
                continue;

            if (key == 'N') {
                if (!getName("Enter New Student Name: ", newName))
                    return;
                strcpy(updated.name, newName);
            } else {
                if (!getPercentage("Enter New Percentage (0-100): ",
                                   &newPercentage))
                    return;
                updated.percentage = newPercentage;
            }

            if (confirm("Save Changes? (Y/N): ")) {
                students[index] = updated;
                puts("Record modified successfully.");
            } else {
                puts("Modification cancelled.");
            }
        }

        pauseScreen();
    }
}

static void displaySorted(char sortBy)
{
    Student view[MAX_STUDENTS];
    Student temp;
    int i, j;

    if (studentCount == 0) {
        puts("No Records Available.");
        return;
    }

    memcpy(view, students, (size_t)studentCount * sizeof(Student));

    for (i = 0; i < studentCount - 1; ++i) {
        for (j = 0; j < studentCount - i - 1; ++j) {
            int swap = 0;

            if (sortBy == 'N')
                swap = compareIgnoreCase(view[j].name, view[j + 1].name) > 0;
            else
                swap = view[j].percentage < view[j + 1].percentage;

            if (swap) {
                temp = view[j];
                view[j] = view[j + 1];
                view[j + 1] = temp;
            }
        }
    }

    puts(sortBy == 'N' ? "\nSTUDENTS SORTED BY NAME (A-Z)"
                       : "\nSTUDENTS SORTED BY PERCENTAGE (HIGHEST FIRST)");
    displayHeader();
    for (i = 0; i < studentCount; ++i)
        displayOne(&view[i]);
    puts(RULE);
    printf("Total Records: %d\n", studentCount);
}

static void sortMenu(void)
{
    char key;

    for (;;) {
        puts("\nSORT STUDENT RECORDS");
        puts("[N] Sort by Student Name");
        puts("[P] Sort by Percentage");
        puts("[B] Back to Main Menu");
        key = getChoice("Enter choice: ", "NPB");

        if (key == 'B')
            return;

        displaySorted(key);
        pauseScreen();
    }
}

static void displayReverse(void)
{
    int i;

    if (studentCount == 0) {
        puts("No Records Available.");
        return;
    }

    puts("\nSTUDENT RECORDS (REVERSE ORDER - NEWEST FIRST)");
    displayHeader();
    for (i = studentCount - 1; i >= 0; --i)
        displayOne(&students[i]);
    puts(RULE);
    printf("Total Records: %d\n", studentCount);
}

static int exitMenu(void)
{
    char key;

    puts("\nEXIT CONFIRMATION");
    puts("[S] Save Changes and Exit");
    puts("[E] Exit Without Saving");
    puts("[C] Cancel and Return to Main Menu");
    key = getChoice("Enter choice: ", "SEC");

    if (key == 'S') {
        if (saveRecords()) {
            puts("Thank you for using Student Record Management System.");
            return 1;
        }
        return 0;
    }

    if (key == 'E') {
        puts("Exiting without saving. Unsaved changes will be lost.");
        return 1;
    }

    puts("Exit cancelled.");
    return 0;
}

int main(void)
{
    char choice;

    loadRecords();

    for (;;) {
        puts("\n*******************************************************");
        puts("             STUDENT RECORD MANAGEMENT SYSTEM");
        puts("*******************************************************");
        puts("[A] Add New Student Record");
        puts("[D] Delete Student Record");
        puts("[M] Modify Student Record");
        puts("[S] Show All Student Records");
        puts("[T] Sort Student Records");
        puts("[R] Reverse Student Records");
        puts("[V] Save Records");
        puts("[E] Exit Program");
        puts("*******************************************************");

        choice = getChoice("Enter your choice: ", "ADMSTRVE");

        switch (choice) {
            case 'A':
                addStudent();
                pauseScreen();
                break;
            case 'D':
                searchMenu(1);
                break;
            case 'M':
                searchMenu(0);
                break;
            case 'S':
                displayAll();
                pauseScreen();
                break;
            case 'T':
                sortMenu();
                break;
            case 'R':
                displayReverse();
                pauseScreen();
                break;
            case 'V':
                saveRecords();
                pauseScreen();
                break;
            case 'E':
                if (exitMenu())
                    return EXIT_SUCCESS;
                break;
        }
    }
}
