// Bank-account program reads a random-access file sequentially,
// updates data already written to the file, creates new data to
// be placed in the file, and deletes data previously in the file.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// clientData structure definition
struct clientData
{
    unsigned int acctNum; // account number
    char lastName[15];    // account last name
    char firstName[10];   // account first name
    double balance;       // account balance
}; // end structure clientData

// prototypes
unsigned int enterChoice(void);
void textFile(FILE *readPtr);
void updateRecord(FILE *fPtr);
void newRecord(FILE *fPtr);
void deleteRecord(FILE *fPtr);
void createCreditFile(void); // FIX: added to initialize credit.dat if not present

int main(void) // FIX: removed unused argc/argv parameters
{
    FILE *cfPtr;         // credit.dat file pointer
    unsigned int choice; // user's choice

    // FIX: Create the binary file with 100 blank records if it doesn't exist yet.
    // The original code opened with "rb+" which FAILS if the file doesn't exist.
    // We first try to open it; if that fails, we create and initialize it.
    cfPtr = fopen("credit.dat", "rb+");
    if (cfPtr == NULL)
    {
        printf("credit.dat not found. Creating new file with 100 empty records...\n");
        createCreditFile(); // create and populate with blank records
        cfPtr = fopen("credit.dat", "rb+");
        if (cfPtr == NULL)
        {
            printf("Error: File could not be created.\n");
            return -1; // FIX: use return instead of exit in main
        }
    }

    // enable user to specify action
    while ((choice = enterChoice()) != 5)
    {
        switch (choice)
        {
        // create text file from record file
        case 1:
            textFile(cfPtr);
            break;
        // update record
        case 2:
            updateRecord(cfPtr);
            break;
        // create record
        case 3:
            newRecord(cfPtr);
            break;
        // delete existing record
        case 4:
            deleteRecord(cfPtr);
            break;
        // display if user does not select valid choice
        default:
            puts("Incorrect choice");
            break;
        } // end switch
    }     // end while

    fclose(cfPtr); // fclose closes the file
    return 0;      // FIX: added missing return 0 in main
} // end main

// FIX: Create credit.dat and write 100 blank clientData records into it.
// Without this, opening with "rb+" fails on a fresh run since the file
// must already exist. "wb" creates (or truncates) the file for writing.
void createCreditFile(void)
{
    FILE *fPtr;
    struct clientData blankClient = {0, "", "", 0.0};

    if ((fPtr = fopen("credit.dat", "wb")) == NULL)
    {
        printf("Error: Could not create credit.dat\n");
        exit(-1);
    }

    // write 100 blank records (slots 1-100)
    for (int i = 0; i < 100; i++)
    {
        fwrite(&blankClient, sizeof(struct clientData), 1, fPtr);
    }

    fclose(fPtr);
    printf("credit.dat created successfully.\n");
} // end function createCreditFile

// create formatted text file for printing
void textFile(FILE *readPtr)
{
    FILE *writePtr; // accounts.txt file pointer
    int result;     // used to test whether fread read any bytes
    // create clientData with default information
    struct clientData client = {0, "", "", 0.0};

    // fopen opens the file; exits if file cannot be opened
    if ((writePtr = fopen("accounts.txt", "w")) == NULL)
    {
        puts("File could not be opened.");
        return; // FIX: return instead of falling into else — avoids dangling else confusion
    }

    rewind(readPtr); // sets pointer to beginning of file
    fprintf(writePtr, "%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");

    // FIX: Replaced while(!feof()) loop — the classic feof() bug reads one
    // extra iteration after the last record. Using fread's return value is correct.
    while ((result = fread(&client, sizeof(struct clientData), 1, readPtr)) != 0)
    {
        // write single record to text file
        if (client.acctNum != 0)
        {
            fprintf(writePtr, "%-6d%-16s%-11s%10.2f\n",
                    client.acctNum, client.lastName,
                    client.firstName, client.balance);
        }
    } // end while

    fclose(writePtr); // fclose closes the file
    printf("accounts.txt has been written successfully.\n");
} // end function textFile

// update balance in record
void updateRecord(FILE *fPtr)
{
    unsigned int account; // account number
    double transaction;   // transaction amount
    // create clientData with no information
    struct clientData client = {0, "", "", 0.0};

    // obtain number of account to update
    printf("%s", "Enter account to update ( 1 - 100 ): ");
    scanf("%u", &account); // FIX: use %u to match unsigned int

    // FIX: Validate range before seeking to avoid undefined behaviour
    if (account < 1 || account > 100)
    {
        printf("Invalid account number. Please enter a value between 1 and 100.\n");
        return;
    }

    // move file pointer to correct record in file
    fseek(fPtr, (long)(account - 1) * sizeof(struct clientData), SEEK_SET); // FIX: cast to long
    // read record from file
    fread(&client, sizeof(struct clientData), 1, fPtr);
    // display error if account does not exist
    if (client.acctNum == 0)
    {
        printf("Account #%d has no information.\n", account);
    }
    else
    { // update record
        printf("%-6d%-16s%-11s%10.2f\n\n",
               client.acctNum, client.lastName,
               client.firstName, client.balance);

        // request transaction amount from user
        printf("%s", "Enter charge ( + ) or payment ( - ): ");
        scanf("%lf", &transaction);
        client.balance += transaction; // update record balance

        printf("%-6d%-16s%-11s%10.2f\n",
               client.acctNum, client.lastName,
               client.firstName, client.balance);

        // FIX: Cast offset to long to avoid truncation on 64-bit systems
        fseek(fPtr, -(long)sizeof(struct clientData), SEEK_CUR);
        // write updated record over old record in file
        fwrite(&client, sizeof(struct clientData), 1, fPtr);
    } // end else
} // end function updateRecord

// delete an existing record
void deleteRecord(FILE *fPtr)
{
    struct clientData client;                        // stores record read from file
    struct clientData blankClient = {0, "", "", 0.0}; // FIX: initialise balance to 0.0 not 0
    unsigned int accountNum;                         // account number

    // obtain number of account to delete
    printf("%s", "Enter account number to delete ( 1 - 100 ): ");
    scanf("%u", &accountNum); // FIX: use %u to match unsigned int

    // FIX: Validate range
    if (accountNum < 1 || accountNum > 100)
    {
        printf("Invalid account number. Please enter a value between 1 and 100.\n");
        return;
    }

    // move file pointer to correct record in file
    fseek(fPtr, (long)(accountNum - 1) * sizeof(struct clientData), SEEK_SET); // FIX: cast to long
    // read record from file
    fread(&client, sizeof(struct clientData), 1, fPtr);
    // display error if record does not exist
    if (client.acctNum == 0)
    {
        printf("Account %d does not exist.\n", accountNum);
    }
    else
    { // delete record
        fseek(fPtr, (long)(accountNum - 1) * sizeof(struct clientData), SEEK_SET); // FIX: cast to long
        // replace existing record with blank record
        fwrite(&blankClient, sizeof(struct clientData), 1, fPtr);
        printf("Account %d has been deleted.\n", accountNum);
    } // end else
} // end function deleteRecord

// create and insert record
void newRecord(FILE *fPtr)
{
    // create clientData with default information
    struct clientData client = {0, "", "", 0.0};
    unsigned int accountNum; // account number

    // obtain number of account to create
    printf("%s", "Enter new account number ( 1 - 100 ): ");
    scanf("%u", &accountNum); // FIX: use %u to match unsigned int

    // FIX: Validate range
    if (accountNum < 1 || accountNum > 100)
    {
        printf("Invalid account number. Please enter a value between 1 and 100.\n");
        return;
    }

    // move file pointer to correct record in file
    fseek(fPtr, (long)(accountNum - 1) * sizeof(struct clientData), SEEK_SET); // FIX: cast to long
    // read record from file
    fread(&client, sizeof(struct clientData), 1, fPtr);
    // display error if account already exists
    if (client.acctNum != 0)
    {
        printf("Account #%d already contains information.\n", client.acctNum);
    }
    else
    { // create record
        // user enters last name, first name and balance
        printf("%s", "Enter lastname, firstname, balance\n? ");
        // FIX: Use width-limited format specifiers matching struct field sizes
        scanf("%14s%9s%lf", client.lastName, client.firstName, &client.balance);

        client.acctNum = accountNum;
        // move file pointer to correct record in file
        fseek(fPtr, (long)(client.acctNum - 1) * sizeof(struct clientData), SEEK_SET); // FIX: cast to long
        // insert record in file
        fwrite(&client, sizeof(struct clientData), 1, fPtr);
        printf("Account #%d has been created.\n", accountNum);
    } // end else
} // end function newRecord

// enable user to input menu choice
unsigned int enterChoice(void)
{
    unsigned int menuChoice; // variable to store user's choice
    // display available options
    printf("%s", "\nEnter your choice\n"
                 "1 - store a formatted text file of accounts called\n"
                 "    \"accounts.txt\" for printing\n"
                 "2 - update an account\n"
                 "3 - add a new account\n"
                 "4 - delete an account\n"
                 "5 - end program\n? ");

    scanf("%u", &menuChoice); // FIX: use %u to match unsigned int
    return menuChoice;
} // end function enterChoice3