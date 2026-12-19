# Database setup (new MySQL database + new login)

The whole database is ONE file: `database/skydesk_schema.sql`. It replaces the old `schema.sql` / `upgrade.sql`.
The old host, user and password are not used any more.

## Connection details (put the same values in `config.json`)
| Setting | Value |
|---|---|
| host | `127.0.0.1` (this computer) |
| port | `3306` |
| database | `skydesk_db` |
| user | `skydesk_app` |
| password | `CHANGE_ME_DB_PASSWORD` |

## How to make the database (MySQL Workbench)
1. Start MySQL Server (Windows: *Services* > *MySQL80* > Start, or it already runs).
2. Open **MySQL Workbench** and open your local connection (user `root`, the root password you set when you installed MySQL).
3. **File > Open SQL Script...** and choose `SkyDesk/database/skydesk_schema.sql`.
4. Click the **lightning icon** (*Execute the selected portion of the script or everything*). Wait about a minute: about 120,000 flights are created.
5. In the *Schemas* panel press refresh: you should see `skydesk_db` with the tables
   `users, flights, bookings, payments, staff, flight_crew, lounge_memberships, notifications`.
6. Start the program. If the login screen shows a database error, see *Troubleshooting* below.

## Command-line way (instead of Workbench)
```
mysql -u root -p < database/skydesk_schema.sql
```

## Test the new login
```
mysql -h 127.0.0.1 -P 3306 -u skydesk_app -p skydesk_db
```
Enter the password from the table above, then `SELECT COUNT(*) FROM flights;`

## Change the app password later
1. Edit the password in **two** places: the two `CALL skydesk_make_login(...)` lines at the end of `skydesk_schema.sql`, and `config.json` > `database.password`.
2. Run the SQL file again (your data is kept; only the login is re-created).
Or, in a Workbench query tab: `ALTER USER 'skydesk_app'@'localhost' IDENTIFIED BY 'new-password'; ALTER USER 'skydesk_app'@'127.0.0.1' IDENTIFIED BY 'new-password';` and update `config.json`.

## Set a new ROOT password (optional)
The program never uses root. If you also want a new root password, in Workbench run:
```
ALTER USER 'root'@'localhost' IDENTIFIED BY 'YourNewStrongPassword';
```
(there is a ready line at the bottom of the SQL file). Forgot the current root password? Stop the MySQL service, start `mysqld` with `--skip-grant-tables`, run the `ALTER USER` (after `FLUSH PRIVILEGES;`), then restart the service normally.

## MySQL on another computer
Set `database.host` in `config.json` to that computer's address, create the login for that address
(for example `'skydesk_app'@'192.168.1.%'`), and allow port 3306 through its firewall.

## Troubleshooting
| Message | Fix |
|---|---|
| `Access denied for user 'skydesk_app'` | password in `config.json` differs from the SQL file; run the SQL file again |
| `Can't connect to MySQL server on '127.0.0.1'` | MySQL service is not running, or another port is used (change `port`) |
| `Unknown database 'skydesk_db'` | the SQL file was not run completely; run it again |
| `Authentication plugin ... cannot be loaded` | update the MariaDB connector (`pacman -Syu`), or run `ALTER USER 'skydesk_app'@'localhost' IDENTIFIED WITH mysql_native_password BY '<password>';` (not available on MySQL 8.4+) |
| Search shows "No flights found" | pick a date between 23 Nov 2026 and 31 Dec 2027 |
