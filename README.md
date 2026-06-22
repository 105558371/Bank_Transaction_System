# Bank Transaction System

# README.md

# Simple C Banking System

A basic, text-based banking application written in C. It lets users create accounts, deposit money, withdraw money, and check balances while saving all data to a text file.

This project was built for the *Programming for Engineers* course at International University – VNU HCM.

## Main Features

**Account creation:** Generates a random, unique 4-digit account number for new users. Requires a minimum starting deposit of **$100.00**.

**Banking actions:** Users can check their balance, add money (deposit), or take out money (withdraw).

**Account locking:** If a user enters the wrong password **3 times in a row**, the account is locked to prevent hacking.

**Strong passwords:** Forces users to create a safe password with at least 8 characters, including uppercase letters, lowercase letters, and numbers.

**Hidden passwords:** Passwords are scrambled (shifted by 3 ASCII characters) before being saved so they cannot be read easily in plain text.

**Safe saving:** Uses a smart file-saving trick. It writes data to a temporary file first, deletes the old file, and renames the new one so your data never gets corrupted.

## System Limits

**Maximum Accounts:** The system can hold up to **50 accounts** at a time.

**Data Storage:** All account details are saved in a text file named `accounts.txt`.