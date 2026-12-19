# Share SkyDesk with a computer that has nothing installed

Goal: the other person extracts the zip, double-clicks **Start_SkyDesk.bat**, and the program runs with its own
database. No MSYS2, no MySQL, no Workbench, no setup.

How it works: the zip carries (1) the compiled program with its DLL files, (2) a portable **MariaDB** server
(a folder, not an installer), and (3) `Start_SkyDesk.bat`, which starts the database, creates it from
`database/skydesk_schema.sql` on the first start, runs the program, and stops the database when the program is closed.
The portable copy uses port **3307**, so it never clashes with a MySQL that may already exist on that computer.

## A. On YOUR computer (once)

1. **Build the Release version.** VS Code: `Ctrl+Shift+P` > *CMake: Select Configure Preset* > **MSYS2 UCRT64 - Release**,
   then `Ctrl+Shift+P` > *CMake: Delete Cache and Reconfigure*, then `F7`.
2. **Collect everything.** Open **MSYS2 UCRT64**, go to the project folder and run the script:
   ```
   cd /c/Projects/SkyDesk
   bash portable/make_portable.sh
   ```
   (use your own folder path; `C:\Projects\SkyDesk` becomes `/c/Projects/SkyDesk`). It creates `dist\SkyDesk`.
3. **Download portable MariaDB.** On mariadb.org/download choose: *MariaDB Server 10.11 (LTS)*, *Windows*, *x86_64*,
   package type **ZIP file**. Extract it.
4. **Put it in the package.** Copy everything from inside the extracted MariaDB folder (the folders `bin`, `lib`, `share` ...)
   into `dist\SkyDesk\mariadb`. After this, `dist\SkyDesk\mariadb\bin\mariadbd.exe` must exist.
   To make the zip smaller you may delete `mariadb\data`, `mariadb\mysql-test` and `mariadb\include`.
5. **Test it like a stranger would.** Copy `dist\SkyDesk` to another folder, stop your own MySQL service if you like,
   and double-click `Start_SkyDesk.bat`. The first start takes 1 to 3 minutes; later starts take a few seconds.
6. **Zip it.** Right-click `dist\SkyDesk` > *Send to* > *Compressed (zipped) folder* (or use 7-Zip).
   Expect roughly 100 to 200 MB.

Folder layout inside the zip:
```
SkyDesk\
  Start_SkyDesk.bat      <- the only thing the other person double-clicks
  skydesk.exe + *.dll
  config.json            (database port 3307, certificate path inside the folder)
  assets\  certs\  database\skydesk_schema.sql  vcredist\  docs\
  mariadb\bin\mariadbd.exe ...      (portable server you added)
  dbdata\                             (created automatically on the first start)
```

## B. On the NEW computer (Windows 10 or 11, 64-bit)

1. Right-click the zip > **Extract All...** (do not run files from inside the zip), to a folder such as `C:\SkyDesk` or the Desktop.
2. Open the folder and double-click **Start_SkyDesk.bat**.
3. If Windows SmartScreen says "Windows protected your PC": click *More info* > *Run anyway* (the program is not code-signed).
4. Wait while it says "creating the database" (first start only). The program opens by itself.
5. Close the program normally; the database stops automatically. Next time, double-click the same file again.

## Things to know

- **Demo customer:** log in with **demo@example.com / Demo@1234** (no registration needed). It is created automatically on the first start; `database\demo_account.sql` adds it to older databases too.
- **Passwords are inside the folder.** `config.json` contains the database password, the admin password and your e-mail
  App Password. Before giving the zip to other people, change the admin password, and either clear the e-mail username/password
  (set `"enabled": false`) or use a separate sender account.
- **The root password** of the portable database is set at the top of `Start_SkyDesk.bat` (`ROOTPW`). Change it before the first start if you want.
  The program itself never uses root; it uses `skydesk_app`.
- **E-mail tickets** need an internet connection on the new computer.
- The data lives in `dbdata`. To reset everything to a fresh database, close the program and delete the `dbdata` folder.
- To move the bookings to another computer, copy the whole `SkyDesk` folder while the program is closed.

## If something fails

| Message / symptom | What to do |
|---|---|
| `skydesk.exe was not found` | The zip was not extracted; use *Extract All* |
| `The database program was not found` | `mariadb\bin\mariadbd.exe` is missing; redo step A4 |
| A popup about `vcruntime140...dll` | The folder `vcredist` is empty; copy `vcruntime140.dll`, `vcruntime140_1.dll`, `msvcp140.dll` from `C:\Windows\System32` of your computer into it |
| `libsfml...dll was not found` (popup) | Re-run `make_portable.sh` in the **UCRT64** window, not the plain MSYS window |
| The database did not start within 90 seconds | Open the minimised window "SkyDesk Database" and read the error. Another program may already use port 3307: change `PORT` in the .bat **and** `"port"` in `config.json` (same number) |
| Loading `skydesk_schema.sql` failed | Send me the message shown. Close the window and start again: the script is safe to repeat |
| The program shows a database error | Check that `"port"` in `config.json` is 3307 and the window "SkyDesk Database" is still open |
