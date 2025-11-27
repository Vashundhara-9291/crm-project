#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATA_FILE "customers.dat"

// ---------------------------
// Data model
// ---------------------------
typedef struct {
    int id;
    char name[50];
    char email[50];
    char phone[20];
} Customer;

// ---------------------------
// Function declarations
// ---------------------------
void addCustomer(void);
void viewCustomers(void);
void searchCustomer(void);
void updateCustomer(void);
void deleteCustomer(void);

int readInt(const char *prompt);
void readString(const char *prompt, char *buffer, size_t size);
int recordExists(int id);
void clearInput(void);

// ---------------------------
// Main menu loop
// ---------------------------
int main(void) {
    int choice;
    while (1) {
        printf("\n=== Customer Relationship Management (CRM) ===\n");
        printf("1. Add Customer\n");
        printf("2. View Customers\n");
        printf("3. Search Customer\n");
        printf("4. Update Customer\n");
        printf("5. Delete Customer\n");
        printf("6. Exit\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number.\n");
            clearInput();
            continue;
        }
        clearInput(); // remove trailing newline

        switch (choice) {
            case 1: addCustomer(); break;
            case 2: viewCustomers(); break;
            case 3: searchCustomer(); break;
            case 4: updateCustomer(); break;
            case 5: deleteCustomer(); break;
            case 6: printf("Goodbye!\n"); exit(0);
            default: printf("Invalid choice! Try again.\n");
        }
    }
    return 0;
}

// ---------------------------
// Utility input helpers
// ---------------------------
int readInt(const char *prompt) {
    int value;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &value) == 1) {
            clearInput();
            return value;
        } else {
            printf("Please enter a valid number.\n");
            clearInput();
        }
    }
}

void readString(const char *prompt, char *buffer, size_t size) {
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        // Fallback in case of input error
        buffer[0] = '\0';
        return;
    }
    // Strip trailing newline if present
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') buffer[len - 1] = '\0';
}

void clearInput(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

// ---------------------------
// File helpers
// ---------------------------
int recordExists(int id) {
    FILE *fp = fopen(DATA_FILE, "rb");
    if (!fp) return 0;

    Customer c;
    while (fread(&c, sizeof(Customer), 1, fp) == 1) {
        if (c.id == id) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

// ---------------------------
// CRUD implementations
// ---------------------------
void addCustomer(void) {
    FILE *fp = fopen(DATA_FILE, "ab");
    if (!fp) {
        printf("Error: could not open data file for writing.\n");
        return;
    }

    Customer c;
    c.id = readInt("Enter Customer ID: ");
    if (recordExists(c.id)) {
        printf("A customer with ID %d already exists. Choose a different ID.\n", c.id);
        fclose(fp);
        return;
    }

    readString("Enter Name: ", c.name, sizeof(c.name));
    readString("Enter Email: ", c.email, sizeof(c.email));
    readString("Enter Phone: ", c.phone, sizeof(c.phone));

    if (fwrite(&c, sizeof(Customer), 1, fp) != 1) {
        printf("Error: failed to write record.\n");
    } else {
        printf("Customer added successfully.\n");
    }

    fclose(fp);
}

void viewCustomers(void) {
    FILE *fp = fopen(DATA_FILE, "rb");
    if (!fp) {
        printf("No records found. Add a customer first.\n");
        return;
    }

    Customer c;
    int count = 0;
    printf("\n--- Customer List ---\n");
    while (fread(&c, sizeof(Customer), 1, fp) == 1) {
        printf("ID: %d | Name: %s | Email: %s | Phone: %s\n",
               c.id, c.name, c.email, c.phone);
        count++;
    }

    if (count == 0) {
        printf("No records found.\n");
    } else {
        printf("--- %d record(s) displayed ---\n", count);
    }

    fclose(fp);
}

void searchCustomer(void) {
    int id = readInt("Enter Customer ID to search: ");

    FILE *fp = fopen(DATA_FILE, "rb");
    if (!fp) {
        printf("No records found.\n");
        return;
    }

    Customer c;
    int found = 0;
    while (fread(&c, sizeof(Customer), 1, fp) == 1) {
        if (c.id == id) {
            printf("\nCustomer Found:\n");
            printf("ID: %d\nName: %s\nEmail: %s\nPhone: %s\n",
                   c.id, c.name, c.email, c.phone);
            found = 1;
            break;
        }
    }

    if (!found) {
        printf("Customer with ID %d not found.\n", id);
    }

    fclose(fp);
}

void updateCustomer(void) {
    int id = readInt("Enter Customer ID to update: ");

    FILE *fp = fopen(DATA_FILE, "rb+");
    if (!fp) {
        printf("No records found.\n");
        return;
    }

    Customer c;
    int found = 0;

    while (fread(&c, sizeof(Customer), 1, fp) == 1) {
        if (c.id == id) {
            printf("Existing details:\n");
            printf("Name: %s\nEmail: %s\nPhone: %s\n", c.name, c.email, c.phone);

            readString("Enter new Name: ", c.name, sizeof(c.name));
            readString("Enter new Email: ", c.email, sizeof(c.email));
            readString("Enter new Phone: ", c.phone, sizeof(c.phone));

            // Move file pointer back one record to overwrite
            if (fseek(fp, -(long)sizeof(Customer), SEEK_CUR) != 0) {
                printf("Error positioning in file.\n");
                fclose(fp);
                return;
            }

            if (fwrite(&c, sizeof(Customer), 1, fp) != 1) {
                printf("Error writing updated record.\n");
            } else {
                printf("Customer updated successfully.\n");
            }

            found = 1;
            break;
        }
    }

    if (!found) {
        printf("Customer with ID %d not found.\n", id);
    }

    fclose(fp);
}

void deleteCustomer(void) {
    int id = readInt("Enter Customer ID to delete: ");

    FILE *fp = fopen(DATA_FILE, "rb");
    if (!fp) {
        printf("No records found.\n");
        return;
    }

    FILE *temp = fopen("temp.dat", "wb");
    if (!temp) {
        printf("Error: could not create temporary file.\n");
        fclose(fp);
        return;
    }

    Customer c;
    int found = 0;

    while (fread(&c, sizeof(Customer), 1, fp) == 1) {
        if (c.id == id) {
            found = 1; // skip writing this record
            continue;
        }
        if (fwrite(&c, sizeof(Customer), 1, temp) != 1) {
            printf("Error writing to temporary file.\n");
            fclose(fp);
            fclose(temp);
            return;
        }
    }

    fclose(fp);
    fclose(temp);

    // Replace original file with filtered temp
    if (remove(DATA_FILE) != 0) {
        printf("Error removing original data file.\n");
        return;
    }
    if (rename("temp.dat", DATA_FILE) != 0) {
        printf("Error renaming temporary file.\n");
        return;
    }

    if (found) {
        printf("Customer with ID %d deleted successfully.\n", id);
    } else {
        printf("Customer with ID %d not found.\n", id);
    }
}
