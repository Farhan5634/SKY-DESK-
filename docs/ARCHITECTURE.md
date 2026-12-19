# How SkyDesk is organised

```
 config.json -> Config -> App (src/ui) <- mouse / keyboard
                           |
     +---------------------+-----------------------+
     v                     v                       v
 Database (MySQL)     PaymentGateway           Mailer (SMTP, background thread)
 src/db               src/payment              src/mail
```

## Screens
Start-up video -> **Home** (Admin / Ticket Booking / Lounge Membership)

- Ticket Booking: Login/Register/Verify -> SearchHome (Local | International) -> Search (route codes, popular routes) ->
  Flights (+ route map) -> Seats -> Passenger -> Payment -> Ticket (+ Crew) ; My bookings ; Cancel -> Confirm
- Lounge: LoungeHome (two plans) -> LoungeBuy -> LoungeCard
- Admin: AdminLogin -> AdminHome -> AdminTickets -> AdminFlight (crew, times) -> AdminStaff / AdminReschedule
- Settings (window mode, sound, test e-mail)

## Files
| File | Job |
|---|---|
| `CMakeLists.txt`, `CMakePresets.json`, `.vscode/` | build + one-click VS Code setup (GUI program: no console window) |
| `config.json` | database, payment mode, e-mail, admin login, pictures |
| `database/skydesk_schema.sql` | tables, fictional staff, flights 23 Nov 2026 - Dec 2027, app login |
| `assets/` | background + wing + clouds, intro frames, maps, sounds, fonts |
| `src/models/Cities.hpp` | 29 Pakistani + 32 international airports (codes, names, coordinates) |
| `src/models/Models.hpp`, `Lounge.hpp`, `TicketInfo.hpp` | data types, lounge plans, gate / times / barcode helpers |
| `src/db/Database.*` | every SQL query, password hashing, one-account-per-email, cancel rule, crew auto-assignment |
| `src/payment/Easypaisa.*` | mock gateway + Easypaisa template |
| `src/mail/Mailer.*` | verification, welcome, ticket, cancellation, lounge card, schedule change, test e-mails |
| `src/ui/App.cpp` | start-up, drawing (moving clouds + wing), events, display modes |
| `src/ui/AppScreens.cpp` | home, search, flights, seats, boarding pass, bookings, settings |
| `src/ui/AppActions.cpp` | what each button does, registration with e-mail code, e-mail plumbing |
| `src/ui/AppLounge.cpp` | lounge screens and the flight-crew screen |
| `src/ui/AppAdmin.cpp` | administrator screens |
| `src/ui/AppMap.cpp` | route map: zoom, dotted route, moving aeroplane |
| `src/ui/Widgets.hpp`, `Theme.hpp`, `Format.hpp`, `SoundFx.hpp`, `WindowUtil.*` | widgets (overflow-safe text), colours, text helpers, sounds, real maximize + message box |

## Display / scaling
The interface is laid out in a fixed 1000x650 space (`App::uiView`), scaled uniformly (never stretched); text is
rasterised at the real screen size so it stays sharp. The background photo is drawn in window pixels and only cropped.

## Booking rules
Seat: UNIQUE(flight_id, seat_no). Cancel: seat_no = NULL, only before departure. Crew: table `flight_crew`, filled
automatically the first time a flight is booked/viewed, editable by the admin. Flights have `active` (hidden = not searchable).

## Known limits
- Secrets in `config.json`; payment call blocks the window; e-mails are sent in the background.
- Refund on cancel = payment marked REFUNDED in the database only.
- Times ignore time zones. Gate numbers are generated, not stored.

- `src/ui/FlyingArt.hpp` - the animated aeroplane picture on the boarding pass (float, bank, wind streaks, clipped to its frame).
