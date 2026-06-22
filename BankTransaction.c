#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define DATA_FILE "accounts.txt"
#define TEMP_FILE "accounts.tmp"
#define MAX_ACCOUNTS 50
#define MAX_LOGIN_ATTEMPTS 3
#define MIN_OPENING_BALANCE 100.0

// ===== STRUCT DEFINITIONS =====

typedef struct
{
  char password[64]; // stored as hashed-like string
  int failedAttempts;
  int locked;
} Security;

typedef struct
{
  int accountNumber;
  char name[100];
  double balance;
  Security security;
} Account;

// ===== GLOBAL VARIABLES =====

Account accounts[MAX_ACCOUNTS];
int accountCount = 0;

// ===== UTILITY FUNCTIONS =====

void clearInputBuffer()
{
  int c;
  while ((c = getchar()) != '\n' && c != EOF)
    ;
}

void pause()
{
  printf("\nPress ENTER to continue...");
  getchar();
}

void trimNewline(char *s)
{
  s[strcspn(s, "\n")] = 0;
}

// Store password int text file as hashed. Adds 3 to each character's ASCII value
void hashPassword(const char *input, char *output)
{
  int i;

  for (i = 0; input[i]; i++)
  {
    output[i] = input[i] + 3;
  }

  output[i] = '\0';
}

int isStrongPassword(const char *p)
{
  int upper = 0, lower = 0, digit = 0;

  if (strlen(p) < 8)
  {
    return 0;
  }

  for (int i = 0; p[i]; i++)
  {
    if (isupper(p[i]))
    {
      upper = 1;
    }
    if (islower(p[i]))
    {
      lower = 1;
    }
    if (isdigit(p[i]))
    {
      digit = 1;
    }
  }

  return upper && lower && digit;
}

int generateAccountNumber()
{
  int num;
  int unique;

  do
  {
    unique = 1;
    num = rand() % 9000 + 1000;

    for (int i = 0; i < accountCount; i++)
    {
      if (accounts[i].accountNumber == num)
      {
        unique = 0;
      }
    }
  } while (!unique);

  return num;
}

// ===== FILE HANDLING =====

void loadAccounts()
{
  FILE *fptr = fopen(DATA_FILE, "r");

  if (!fptr)
  {
    return;
  }

  accountCount = 0;

  // Read all 6 fields for each account
  while (accountCount < MAX_ACCOUNTS &&
         fscanf(fptr,
                "Account Number: %d\nName: %[^\n]\nBalance: %lf\nPassword: %[^\n]\nFailed: %d\nLocked: %d\n\n",
                &accounts[accountCount].accountNumber,
                accounts[accountCount].name,
                &accounts[accountCount].balance,
                accounts[accountCount].security.password,
                &accounts[accountCount].security.failedAttempts,
                &accounts[accountCount].security.locked) 
         == 6)
  {
    accountCount++;
  }

  fclose(fptr);
}

// Save new changes to temporary file before renaming as text file
void saveAccounts()
{
  FILE *fptr = fopen(TEMP_FILE, "w");

  if (!fptr)
  {
    return;
  }

  // Write all accounts to a temporary file
  for (int i = 0; i < accountCount; i++)
  {
    fprintf(fptr,
            "Account Number: %d\n"
            "Name: %s\n"
            "Balance: %.2f\n"
            "Password: %s\n"
            "Failed: %d\n"
            "Locked: %d\n\n",
            accounts[i].accountNumber,
            accounts[i].name,
            accounts[i].balance,
            accounts[i].security.password,
            accounts[i].security.failedAttempts,
            accounts[i].security.locked);
  }

  fclose(fptr);
  remove(DATA_FILE);            // Delete old data file
  rename(TEMP_FILE, DATA_FILE); // Rename temporary file to deleted data file's name
}

// ===== ACCOUNT OPERATIONS =====

void createAccount()
{
  Account a;
  char rawPass[64];

  a.accountNumber = generateAccountNumber();

  printf("\nEnter your full name: ");
  fgets(a.name, sizeof(a.name), stdin);
  trimNewline(a.name);

  do
  {
    printf("Opening balance (minimum %.2f): ", MIN_OPENING_BALANCE);

    if (scanf("%lf", &a.balance) != 1 || a.balance < MIN_OPENING_BALANCE)
    {
      printf("Invalid opening balance!\n");
      clearInputBuffer();
    }
  } while (a.balance < MIN_OPENING_BALANCE);

  clearInputBuffer();

  do
  {
    printf("Create a strong password: ");
    fgets(rawPass, sizeof(rawPass), stdin);
    trimNewline(rawPass);

    if (!isStrongPassword(rawPass))
    {
      printf("Password must have uppercase, lowercase, digit, and minimum 8 characters!\n");
    }
  } while (!isStrongPassword(rawPass));

  hashPassword(rawPass, a.security.password);
  a.security.failedAttempts = 0;
  a.security.locked = 0;

  accounts[accountCount++] = a;
  saveAccounts();

  printf("\nAccount created successfully!");
  printf("\nYour Account Number is: %d\n", a.accountNumber);
  pause();
}

Account *login()
{
  int accNum;
  char rawPass[64], hashed[64];

  printf("\nEnter account number: ");

  if (scanf("%d", &accNum) != 1)
  {
    clearInputBuffer();
    return NULL;
  }

  clearInputBuffer();

  for (int i = 0; i < accountCount; i++)
  {
    if (accounts[i].accountNumber == accNum)
    {
      if (accounts[i].security.locked)
      {
        printf("Account locked!\n");
        pause();
        return NULL;
      }

      for (int attempt = 0; attempt < MAX_LOGIN_ATTEMPTS; attempt++)
      {
        printf("Password: ");
        fgets(rawPass, sizeof(rawPass), stdin);
        trimNewline(rawPass);
        hashPassword(rawPass, hashed);

        if (strcmp(hashed, accounts[i].security.password) == 0)
        {
          accounts[i].security.failedAttempts = 0;
          saveAccounts();
          return &accounts[i];
        }

        accounts[i].security.failedAttempts++;
        if (accounts[i].security.failedAttempts >= MAX_LOGIN_ATTEMPTS)
        {
          accounts[i].security.locked = 1;
          saveAccounts();
          printf("Account locked after 3 failed attempts.\n");
          pause();
          return NULL;
        }
        printf("Incorrect password!\n");
      }
    }
  }
  printf("Account not found!\n");
  pause();
  return NULL;
}

// ===== SESSION MENU =====

void checkBalance(Account *a)
{
  printf("\nCurrent balance: %.2f\n", a->balance);
}

void deposit(Account *a)
{
  double amt;
  int valid;

  do
  {
    valid = 1;

    printf("\nDeposit amount: ");

    if (scanf("%lf", &amt) != 1 || amt <= 0)
    {
      clearInputBuffer();
      printf("\nInvalid amount!\n");
      valid = 0;
    }
  } while (!valid);

  clearInputBuffer();
  a->balance += amt;
  saveAccounts();

  printf("New balance: %.2f\n", a->balance);
}

void withdraw(Account *a)
{
  double amt;
  int valid;

  do
  {
    valid = 1;

    printf("\nWithdraw amount: ");

    if (scanf("%lf", &amt) != 1 || amt <= 0)
    {
      clearInputBuffer();
      printf("\nInvalid input!\n");
      valid = 0;
    }

    if (amt > a->balance)
    {
      clearInputBuffer();
      printf("\nInsufficient funds!\n");
      valid = 0;
    }
  } while (!valid);

  clearInputBuffer();
  a->balance -= amt;
  saveAccounts();

  printf("New balance: %.2f\n", a->balance);
}

void accountSession(Account *a)
{
  void (*actions[])(Account *) = {checkBalance, deposit, withdraw};
  int choice;

  do
  {
    printf("\n1. Check Balance\n2. Deposit\n3. Withdraw\n4. Logout\nChoice: ");
    scanf("%d", &choice);
    clearInputBuffer();

    if (choice >= 1 && choice <= 3)
    {
      actions[choice - 1](a);
    }
    else if (choice != 4)
    {
      printf("\nInvalid choice!\n");
    }
  } while (choice != 4);
}

void displayAccounts()
{
  printf("\n--- ACCOUNT LIST ---\n");

  for (int i = 0; i < accountCount; i++)
  {
    printf("Account %d | Name: %s | Balance: %.2f\n",
           accounts[i].accountNumber,
           accounts[i].name,
           accounts[i].balance);
  }

  pause();
}

// ===== MAIN MENU =====

int main()
{
  srand(time(NULL));
  loadAccounts();

  int choice;
  Account *current;

  do
  {
    printf("\n==== BANKING SYSTEM ====");
    printf("\n1. Create New Account");
    printf("\n2. Deposit, Withdraw, Check Balance");
    printf("\n3. Display All Accounts");
    printf("\n4. Exit");
    printf("\nChoice: ");

    scanf("%d", &choice);
    clearInputBuffer();

    if (choice < 1 || choice > 4)
    {
      printf("\nInvalid choice!\n");
    }

    switch (choice)
    {
    case 1:
      createAccount();
      break;
    case 2:
      current = login();
      if (current)
      {
        accountSession(current);
      }
      break;
    case 3:
      displayAccounts();
      break;
    }
  } while (choice != 4);

  printf("\nThank you for using our service!\n\n");

  return 0;
}