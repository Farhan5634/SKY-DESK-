# How to build on VS Code (Windows)

## Step 1 - Install the programs
Install VS Code, MSYS2 (in `C:\msys64`), MySQL Server + Workbench (see `SOFTWARE.md`).

## Step 2 - Install compiler and libraries
Open **"MSYS2 UCRT64"** from the Start menu (not the purple MSYS one) and run:

```
pacman -Syu
pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-sfml mingw-w64-ucrt-x86_64-curl mingw-w64-ucrt-x86_64-nlohmann-json mingw-w64-ucrt-x86_64-libmariadbclient
```
If a package name is not found, search with `pacman -Ss mariadb` (names occasionally change).
Check SFML is version 3: `pacman -Qi mingw-w64-ucrt-x86_64-sfml`.

## Step 3 - Make the database
Follow `DATABASE_SETUP.md` (about 3 minutes). In short: MySQL Workbench > connect as root > open `database/skydesk_schema.sql` > run all.

## Step 4 - Edit `config.json`
- `database` is already filled in with the new login from `skydesk_schema.sql` (host `127.0.0.1`, user `skydesk_app`). If you change the password in the SQL file, change it here too.
- `email.username` / `email.password` = your Gmail + 16-char App Password.
- Keep `payment.mode` = `"mock"`.
- `caBundle` paths must exist (`C:/msys64/ucrt64/etc/ssl/certs/ca-bundle.crt`).

## Step 5 - Assets
`assets/font.otf` (Inter) and `assets/background.jpg` are already included. Replace the picture with your own photo if you like (same file name).

## Step 6 - Build in VS Code
1. VS Code > **File > Open Folder** > the `SkyDesk` folder.
2. Accept "Install recommended extensions".
3. `Ctrl+Shift+P` > **CMake: Select Configure Preset** > `MSYS2 UCRT64 - Debug`.
4. `Ctrl+Shift+P` > **CMake: Configure**. (Errors here = a library is missing, see Troubleshooting.)
5. `Ctrl+Shift+P` > **CMake: Build** (or press `F7`).
6. **CMake: Run Without Debugging** (`Shift+F5`) or **CMake: Debug** (`Ctrl+F5`).
   The program starts from the `build` folder so `config.json` and `assets` are found.

After every build, `config.json` and `assets` are copied next to `skydesk.exe` automatically, so always edit the copy in the project folder.
If something strange happens, delete the `build` folder and configure again.

## Running skydesk.exe by double-click
Add `C:\msys64\ucrt64\bin` to your Windows PATH, otherwise you get "libsfml-*.dll not found".

## Troubleshooting
| Message | Fix |
|---|---|
| `Could not find SFML` | install the `sfml` package; confirm version 3 |
| `MARIADB_INCLUDE_DIR-NOTFOUND` | install `libmariadbclient` |
| `Cannot find source file ...` | you opened the wrong folder; open the folder that contains `CMakeLists.txt` |
| `No such file assets` | `assets` folder missing |
| `No font found` at run | put `font.otf` (or `font.ttf`) in `assets` |
| DB error on login screen | MySQL not running or wrong password in `config.json` |
| Email failed: SSL/peer certificate | wrong `caBundle` path |
| Email failed: login denied | use a Gmail **App Password**, not your normal password |

## Notes
- The program is a GUI application: **no command prompt opens** when it runs. If it cannot start (for example the database
  is off or `config.json` is broken) a message box explains why. For debugging with a console, remove the
  `-mwindows` block in `CMakeLists.txt`.
- The window starts fitted to your screen. Change it in Settings or press F11.
- Running `skydesk_schema.sql` inserts about 120,000 flights month by month; give Workbench a minute.
