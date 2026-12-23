# CAR-DESK — Car Showroom Management System

A C++ backend-driven car dealership management system for tracking vehicle inventory, customer sales, and cumulative profit. Built as a first-semester **Fundamentals of Computer Programming** project at the **National University of Sciences and Technology (NUST), SEECS**, CAR-DESK combines a modular C++ core engine with role-based access control, local **SQLite3** persistence, CSV report generation, and a **Qt Framework** desktop GUI.

---

## Features

- **Role-Based Login & Access Control:** Authenticates operators into **Admin** (full 8-option management access) or **User** (restricted 3-option view/search access) sessions with a 3-attempt login guard.
- **Add New Vehicles:** Registers vehicles with 12 structured attributes—including registration plate, company, model year, color, condition, mileage (auto-set to `0` for New), purchase cost, and selling price (`sellingPrice >= purchaseCost`).
- **View Stock Summary:** Computes and displays total recorded vehicles, active unsold inventory, and total sold units in real time.
- **Multi-Attribute Filter & Search:** Dynamically searches inventory by any combination of Car ID, Registration Number, Company, Car Name, Model Year, or Color.
- **Update Vehicle Details:** Modifies existing vehicle records with full validation while allowing a vehicle to retain its own registration plate.
- **Sell Car & Compute Profit:** Records buyer contact details and sale date, calculates net profit (`sellingPrice - purchaseCost`), and marks the vehicle as sold.
- **Track Cumulative Profit:** Maintains and displays total dealership earnings across all completed transactions.
- **Generate CSV Report:** Exports completed sales records to `report.csv` using C++ file streams (`<fstream>`) formatted to two decimal places with quoted text fields for safe spreadsheet auditing.

---

## Tech Stack

| Technology | Role |
| --- | --- |
| **C++** | Core backend engine (data structures, authentication, validation, search filtering, profit calculation, CLI menus) |
| **Qt Framework (C++ GUI)** | Desktop graphical interface connected to the backend via signals and slots |
| **SQLite3** | Embedded local database (`data/showroom.db`) storing `Cars`, `Sales`, and `Users` tables |
| **C++ File Streams** | Exports formatted sales ledgers to `report.csv` |
| **Git & GitHub** | Branch-per-feature version control and team collaboration |

---

## Architecture & Validation Highlights

- **In-Memory State:** Models records using `Car` and `Sale_Record` structs loaded from SQLite at startup into `cars[5000]` and `sale_record[5000]` with monotonic ID counters (`nextCarId`, `nextSaleID`)[cite: 5].
- **Availability Check:** Vehicle availability is derived directly from `isSold(const Car &car)` (`!car.dateSold.empty()`) rather than a separate boolean flag[cite: 5].
- **Defensive Input Pipeline:** Uses `getline()` across prompts with three layers—text sanitizers (`trimText`, `removeSpaces`, `toUpperText`), pure validators (`isValidDate` with leap-year checks, `isRegistrationUnique`, `sellingPrice >= purchaseCost`), and interactive read loops[cite: 5].

---

## Repository Structure

```text
CAR-DESK/
├── icon/                  # Application icon assets
├── app_icon.ico           # Windows executable icon
├── cardeskGUI.pro         # Qt project configuration file
├── main.cpp               # App entry point, DB lifecycle & login loop
├── mainwindow.cpp         # Qt GUI logic connected to the C++ backend
├── mainwindow.h           # MainWindow declarations
├── mainwindow.ui          # Qt Designer UI layout
├── .gitignore
└── README.md
```


## Download & Run (Windows)

The easiest way to run **CAR-DESK** is from the standalone release package:

1. Go to the [Releases](https://github.com/hassaan66/CAR-DESK/releases) page and download the latest `CAR-DESK-Release.zip`.
2. Extract the zip file to any folder.
3. Make sure `data/showroom.db` is inside the extracted folder.
4. Run `cardeskGUI.exe`.

## Build from Source (Developers)

1. Clone the repository:
   ```bash
   git clone [https://github.com/hassaan66/CAR-DESK.git](https://github.com/hassaan66/CAR-DESK.git)
   ```
2. Open cardeskGUI.pro in Qt Creator and select your MinGW 64-bit kit.
3. Switch the build mode to Release and run Build → Rebuild All.
4. Ensure data/showroom.db is placed in a data/ folder next to the compiled cardeskGUI.exe

Limitations & Future Improvements
Current Limitations: Fixed-capacity static arrays (MAX_CARS = 5000) and plaintext credential storage in the local Users table.

Planned Upgrades: Migrating to std::vector containers, adding salted SHA-256 password hashing with admin account management, and generating printable customer receipts and monthly sales charts in Q


Course & ContributorsProgram: BS Computer Science (BSCS) — 1st Semester
Course: Fundamentals of Computer Programming (FOCP)
Instructor: Associate Prof. Dr. Shah Khalid
Submission Date: 18th December 2026
Team Members
Adil Mudassar (@adil452x)   
Hassaan Shafqat (@hassaan66)   
Muhammad Taha





