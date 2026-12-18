# Inventory Management System

## Description

- A CLI program app for managing a product inventory
- Users can add products, find specific products, edit the amount of certain products & check for low-stock products

## Languages and Technologies used

- C++
  
## Project requirements

- A C++17 compiler (e.g, MinGW-w64 `g++`)

## Project folder structure

```text
inventory-management/
├── src/
│   ├── inventory.cpp
│   ├── inventory.hpp
│   └── main.cpp
└── README.md
```

## Installation & setup guide

1. Open a terminal in this folder
2. Compile the project:

   ```powershell
   g++ -std=c++17 -Wall -Wextra src/main.cpp src/inventory.cpp -o inventory.exe
   ```

3. Run it:

   ```powershell
   .\inventory.exe
   ```
## Notes:

- The program will create `inventory.tsv` in the current folder when it saves the data