# SkyDesk – Airline Booking System

A desktop airline booking application written in **C++17** with **SFML 3**, backed by a **MySQL / MariaDB** database.
It starts with an HD intro video and lets customers search local and international flights, pick a seat, pay,
receive a boarding pass by e-mail, buy lounge memberships, and lets an administrator manage tickets, crew and flight times.

<!--
Add screenshots: put PNG files in docs/screenshots/ and uncomment the lines below.
![Home screen](docs/screenshots/home.png)
![Boarding pass](docs/screenshots/ticket.png)
-->

## Features

| Section | What it does |
|---|---|
| **Ticket Booking** | Local flights (29 cities of Pakistan) and international flights (Saudi Arabia, UAE, Qatar, UK, USA, Germany, Japan and more). Animated route map, seat selection, passenger details, payment, boarding pass, flight crew view, cancellation with seat release. |
| **Lounge Membership** | Normal (Silver) and Premium (Gold) lounge plans; the membership card is shown on screen and sent by e-mail. |
| **Admin** | Booked tickets, staff list, change the automatically assigned crew, change departure and landing times (passengers are notified in the app and by e-mail). |

Also included: e-mail verification code at registration, one account per e-mail address, e-ticket by e-mail,
animated aeroplane on the boarding pass and booking page, moving clouds, transition sounds (can be switched off),
fit-to-screen / fullscreen modes (F11), step indicator while booking.

## Tech stack

| | |
|---|---|
| Language / build | C++17, CMake, Ninja |
| Graphics, audio | SFML 3 |
| Database | MySQL or MariaDB (MariaDB Connector/C) |
| E-mail, payment API | libcurl (SMTP over TLS; Easypaisa template) |
| Config | nlohmann/json |
| Tools | VS Code + CMake Tools, MSYS2 UCRT64 (Windows) |

## Getting started (Windows)

### 1. Install the tools
1. [VS Code](https://code.visualstudio.com/) with the *C/C++* and *CMake Tools* extensions.
2. [MSYS2](https://www.msys2.org/) installed to `C:\msys64`. In the **MSYS2 UCRT64** window run:
   ```
   pacman -Syu
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-sfml mingw-w64-ucrt-x86_64-curl mingw-w64-ucrt-x86_64-nlohmann-json mingw-w64-ucrt-x86_64-libmariadbclient
   ```
3. Add `C:\msys64\ucrt64\bin` to your Windows `PATH`.
4. MySQL Server (with MySQL Workbench) or MariaDB.

### 2. Create the database
1. Open `database/skydesk_schema.sql` and replace `CHANGE_ME_DB_PASSWORD` (3 places) with a password of your choice.
2. In MySQL Workbench connect as `root`, open the file and run it (lightning icon). It creates the database
   `skydesk_db`, all tables, fictional crew, about 120,000 flights (23 Nov 2026 – 31 Dec 2027) and the login `skydesk_app`.

Step-by-step with screenshots-free instructions: [`docs/DATABASE_SETUP.md`](docs/DATABASE_SETUP.md).

### 3. Configure
```
copy config.example.json config.json
```
(The first CMake configure also creates `config.json` for you.) Then edit `config.json`:
- `database.password` – the same password you put in the SQL file
- `admin.username` / `admin.password` – your administrator login
- `email` – set `"enabled": true` and add a Gmail **App Password** (see [`docs/EMAIL_SETUP.md`](docs/EMAIL_SETUP.md))

`config.json` holds secrets and is listed in `.gitignore`: **never commit it**.

### 4. Build and run
In VS Code: open the folder → `Ctrl+Shift+P` → *CMake: Select Configure Preset* → *MSYS2 UCRT64 - Release* →
*CMake: Delete Cache and Reconfigure* → `F7` (build) → `Shift+F5` (run).
Details: [`docs/BUILD_VSCODE.md`](docs/BUILD_VSCODE.md).

## Demo accounts
- **Customer:** `demo@example.com` / `Demo@1234` – created by the SQL script so you can skip registration.
  This is a public demo password: remove or change it for anything other than a demo.
- **Administrator:** the username and password you set in `config.json` → `admin`.

## Share it with a PC that has nothing installed
`portable/make_portable.sh` collects the program, its DLLs and a portable MariaDB into one folder; the launcher
`Start_SkyDesk.bat` creates the database on first start and runs everything automatically.
See [`docs/PORTABLE_PACKAGE.md`](docs/PORTABLE_PACKAGE.md). Share the finished zip through **GitHub Releases**, not in the repository.

## Project structure
```
SkyDesk/
├─ CMakeLists.txt  CMakePresets.json  config.example.json
├─ database/   skydesk_schema.sql (tables, crew, flights, app login)  demo_account.sql
├─ assets/     background, wing, clouds, intro/ (HD video frames), maps, sounds, Inter font, ticket picture
├─ portable/   Start_SkyDesk.bat  make_portable.sh
├─ docs/       build, database, e-mail, portable package, user guide, architecture
└─ src/        main.cpp  Config.hpp
               models/  db/  payment/  mail/  ui/ (screens, widgets, theme, sound)
```

## Notes and limitations
- Flights are generated sample data; arrival = departure + flight time (time zones ignored).
- Maps are schematic; airport positions are approximate.
- Crew, lounge prices and gate numbers are fictional.
- Payment runs in `"mock"` mode. `src/payment/Easypaisa.cpp` is only a template and must be completed before real payments.
- The program has no console window; start-up errors appear in a message box.

## Documentation
[`docs/USER_GUIDE.md`](docs/USER_GUIDE.md) · [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) ·
[`docs/SOFTWARE.md`](docs/SOFTWARE.md) · [`docs/EMAIL_SETUP.md`](docs/EMAIL_SETUP.md)

## Contributing
1. Fork or create a branch: `git checkout -b feature/my-change`
2. Commit small, clear changes and push the branch.
3. Open a Pull Request. Never commit `config.json` or any password.

## License
No license has been chosen yet. Add a `LICENSE` file (for example MIT) before others reuse the code.
The Inter font in `assets/` is licensed under the SIL Open Font License (`assets/INTER_LICENSE.txt`).

## Authors
Your name(s) here.
