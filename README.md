# 🎬 MediaRent — Qt Desktop Rental Management App

<p align="center">
  <strong>Desktop application for managing users, media items and rental workflows.</strong>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C++-Core-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" />
  <img src="https://img.shields.io/badge/Qt%206-Widgets-41CD52?style=for-the-badge&logo=qt&logoColor=white" />
  <img src="https://img.shields.io/badge/CMake-Build-064F8C?style=for-the-badge&logo=cmake&logoColor=white" />
  <img src="https://img.shields.io/badge/SQL%20Server-Database-CC2927?style=for-the-badge&logo=microsoftsqlserver&logoColor=white" />
  <img src="https://img.shields.io/badge/ODBC-Connection-2E3440?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Desktop-App-111827?style=for-the-badge&logo=windows&logoColor=white" />
</p>

<p align="center">
  <img src="screenshots/overview.png" alt="MediaRent application overview" width="900" />
</p>

---

## 📚 Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Screenshots](#screenshots)
- [Tech Stack](#tech-stack)
- [Database](#database)
- [Database Schema](#database-schema)
- [Requirements](#requirements)
- [Getting Started](#getting-started)
- [Project Structure](#project-structure)
- [What I Learned](#what-i-learned)
- [Future Improvements](#future-improvements)

---

<a id="overview"></a>
## 📌 Overview

**MediaRent** is a desktop application for managing a simple media rental process.

It allows users to manage customers, books, games, active rentals, returns and due dates in one clean desktop interface.

The project was created to practice building a database-driven desktop application with **C++**, **Qt Widgets**, **CMake** and **Microsoft SQL Server**. The main focus was on CRUD operations, relational data handling, input validation and a modern dark UI.

---
<a id="features"></a>
## ✨ Features

### 👤 User Management
- create, edit and delete users
- validate email format and prevent duplicate email addresses
- display information about users with active rentals

### 📚 Media Item Management
- manage books and games in one inventory
- track total and available quantity
- prevent invalid quantity values
- protect items with rental history from accidental deletion

### 🔄 Rental Workflow
- create new rentals by selecting a user and an available item
- automatically update item availability after rental and return
- extend due dates
- block rentals when no copies are available

### 🔍 Data Tools
- search users and items
- refresh database data
- export rental data to CSV
- show action feedback in the status bar
  
---

<a id="screenshots"></a>

## 📸 Screenshots

| Active Rentals | Management Panel |
|---|---|
| <img src="screenshots/active-rentals.png" alt="Active rentals view" width="420" /> | <img src="screenshots/management-panel.png" alt="Management panel" width="420" /> |

| Adding Item | Editing User |
|---|---|
| <img src="screenshots/add-item.png" alt="Adding new item" width="420" /> | <img src="screenshots/edit-user.png" alt="Editing user data" width="420" /> |

| Extending Rental | Search Filter |
|---|---|
| <img src="screenshots/extend-rental.png" alt="Extending rental date" width="420" /> | <img src="screenshots/search-filter.png" alt="Search filter" width="420" /> |

---

<a id="tech-stack"></a>
## 🛠️ Tech Stack

| Area | Technology |
|---|---|
| Language | C++ |
| GUI Framework | Qt 6 / Qt Widgets |
| UI Design | Qt Designer `.ui` file |
| Build System | CMake |
| Database | Microsoft SQL Server |
| Database Access | Qt SQL + QODBC |
| Export | CSV |
| Styling | Qt Style Sheets |
| Platform | Desktop / Windows |

---

<a id="database"></a>

## 🗄️ Database

The application uses a local SQL Server database named:  
  
```txt
MediaRentDb
```
  
Database connection is handled through QODBC and ODBC Driver 18 for SQL Server.  
  
Development connection string used in the application:
```
DRIVER={ODBC Driver 18 for SQL Server};
SERVER=.\SQLEXPRESS01;
DATABASE=MediaRentDb;
Trusted_Connection=yes;
Encrypt=yes;
TrustServerCertificate=yes;
Connection Timeout=5;
```
The connection string may need to be adjusted depending on the local SQL Server instance.  

---

<a id="database-schema"></a>

## 🧱 Database Schema

Create the database before running the application.  
  
Recommended file location:   
```
database/schema.sql  
```
Example schema:  
```SQL
CREATE DATABASE MediaRentDb;
GO

USE MediaRentDb;
GO

CREATE TABLE dbo.AppUsers (
    Id INT IDENTITY(1,1) PRIMARY KEY,
    FirstName NVARCHAR(100) NOT NULL,
    LastName NVARCHAR(100) NOT NULL,
    Email NVARCHAR(255) NULL
);
GO

CREATE TABLE dbo.Items (
    Id INT IDENTITY(1,1) PRIMARY KEY,
    Type NVARCHAR(50) NOT NULL,
    Title NVARCHAR(255) NOT NULL,
    Creator NVARCHAR(255) NULL,
    TotalCount INT NOT NULL,
    AvailableCount INT NOT NULL
);
GO

CREATE TABLE dbo.Rentals (
    Id INT IDENTITY(1,1) PRIMARY KEY,
    UserId INT NOT NULL,
    ItemId INT NOT NULL,
    RentDate DATETIME2 NOT NULL,
    DueDate DATETIME2 NOT NULL,
    ReturnDate DATETIME2 NULL,

    CONSTRAINT FK_Rentals_AppUsers
        FOREIGN KEY (UserId) REFERENCES dbo.AppUsers(Id),

    CONSTRAINT FK_Rentals_Items
        FOREIGN KEY (ItemId) REFERENCES dbo.Items(Id)
);
GO
```
  
Optional sample data:  
```SQL
USE MediaRentDb;
GO

INSERT INTO dbo.AppUsers (FirstName, LastName, Email)
VALUES
('Anna', 'Nowak', 'anna.nowak@example.com'),
('Jan', 'Kowalski', 'jan.kowalski@example.com'),
('Katarzyna', 'Stańczyk', 'katarzyna.stanczyk@example.com');

INSERT INTO dbo.Items (Type, Title, Creator, TotalCount, AvailableCount)
VALUES
(N'Książka', N'Hobbit', N'J.R.R. Tolkien', 3, 3),
(N'Książka', N'Wiedźmin: Ostatnie życzenie', N'Andrzej Sapkowski', 4, 4),
(N'Gra', N'Minecraft', N'Mojang', 5, 5),
(N'Gra', N'Cyberpunk 2077', N'CD Projekt RED', 3, 3);
```

---

<a id="requirements"></a>

## ⚙️ Requirements

To build and run the project locally, you need:

- Qt 6.5 or newer
- CMake 3.19 or newer
- C++ compiler compatible with Qt
- Microsoft SQL Server or SQL Server Express
- ODBC Driver 18 for SQL Server
- Qt SQL module

---

<a id="getting-started"></a>

## 🚀 Getting Started
1. Clone the repository  
```
git clone https://github.com/YOUR_USERNAME/MediaRent.git  
cd MediaRent
```  
2. Create the database  
  
Run the SQL script from:  
```
database/schema.sql  
```
Make sure the database name is:
```MediaRentDb```  
3. Configure database connection  
  
If needed, update the SQL Server instance name in mediarent.cpp:
```
QString connectionString =
    "DRIVER={ODBC Driver 18 for SQL Server};"
    "SERVER=.\\SQLEXPRESS01;"
    "DATABASE=MediaRentDb;"
    "Trusted_Connection=yes;"
    "Encrypt=yes;"
    "TrustServerCertificate=yes;"
    "Connection Timeout=5;";
```

4. Build the project   
``` 
cmake -S . -B build
cmake --build build
```

Or open the project in Qt Creator and build it from there.  

5. Run the application  

After building, run the generated MediaRent executable.  

---

<a id="project-structure"></a>

## 📁 Project Structure
```
MediaRent/
├── CMakeLists.txt
├── main.cpp
├── mediarent.cpp
├── mediarent.h
├── mediarent.ui
├── resources.qrc
├── icons/
├── database/
│   └── schema.sql
├── screenshots/
│   ├── overview.png
│   ├── active-rentals.png
│   ├── management-panel.png
│   ├── add-item.png
│   ├── edit-user.png
│   ├── extend-rental.png
│   └── search-filter.png
├── README.md
└── .gitignore
```

---

<a id="what-i-learned"></a>

## 🧠 What I Learned

This project helped me practice:

- building desktop applications with Qt Widgets
- connecting a C++ application to SQL Server
- working with Qt SQL and ODBC
- designing CRUD workflows
- validating user input
- handling relational data
- managing application state
- creating a modern dark desktop UI
- organizing a CMake-based Qt project

---

<a id="future-improvements"></a>

## 🚧 Future Improvements

- move database configuration to an external config file
- add login and role-based permissions
- add database migration scripts
- improve Windows packaging
- add dashboard statistics
- add rental history reports
- add backup/import functionality
- add automated tests for business logic

---

## 👩‍💻 Author

Created by Katarzyna Stańczyk.
