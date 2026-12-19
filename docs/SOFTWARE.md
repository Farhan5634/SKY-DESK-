# Software involved

## Install on your PC (Windows)
| Software | Why | Where |
|---|---|---|
| **Visual Studio Code** | editor / build button | code.visualstudio.com |
| VS Code extension **C/C++** (`ms-vscode.cpptools`) | IntelliSense, debugger | Extensions panel |
| VS Code extension **CMake Tools** (`ms-vscode.cmake-tools`) | Configure / Build / Run buttons | Extensions panel |
| **MSYS2** | gives you the GCC compiler and all libraries | msys2.org (install to `C:\msys64`) |
| **MySQL Server 8.x** + **MySQL Workbench** | the database | dev.mysql.com |
| A **Gmail account + App Password** | sends the e-ticket emails | Google Account > Security |
| Easypaisa merchant account | real payments (optional, later) | Easypaisa |

## Libraries / tools installed inside MSYS2 (UCRT64)
| Package | Used for |
|---|---|
| `mingw-w64-ucrt-x86_64-toolchain` | g++ compiler, gdb debugger, make |
| `mingw-w64-ucrt-x86_64-cmake` | build system generator |
| `mingw-w64-ucrt-x86_64-ninja` | fast build tool used by CMake |
| `mingw-w64-ucrt-x86_64-sfml` | window, drawing and the start-up sound (must be SFML **3.x**; includes Audio) |
| `mingw-w64-ucrt-x86_64-curl` | SMTP e-mail + Easypaisa HTTPS calls |
| `mingw-w64-ucrt-x86_64-nlohmann-json` | reads `config.json` |
| `mingw-w64-ucrt-x86_64-libmariadbclient` | C++ talks to MySQL (`mysql.h`) |

Language: **C++17**. Build system: **CMake >= 3.20**.
