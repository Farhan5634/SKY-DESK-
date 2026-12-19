# Making e-mail work (Gmail)

SkyDesk sends three e-mails: the **verification code**, the **welcome message** and the **boarding-pass ticket**.
If you see **"Email failed: the mail server refused the login"** (Login denied), Gmail rejected the sender account:

1. Use a Gmail account as the *sender*. Turn on **2-Step Verification** (Google Account -> Security).
2. Google Account -> Security -> **App passwords** -> create one (name it SkyDesk). Google shows 16 letters like
   `abcd efgh ijkl mnop`. Spaces are removed automatically.
3. Edit `config.json` (the one in the project folder, then rebuild):
   ```json
   "email": {
     "enabled": true,
     "smtpUrl": "smtps://smtp.gmail.com:465",
     "username": "your.real.address@gmail.com",
     "password": "abcdefghijklmnop",
     "fromName": "SkyDesk",
     "caBundle": "C:/msys64/ucrt64/etc/ssl/certs/ca-bundle.crt"
   }
   ```
   `username` must be the full Gmail address. `password` must be the App Password, **not** your normal password.
4. Rebuild (`F7`) so the new `config.json` is copied next to `skydesk.exe`, run the program and open
   **Settings -> Send test email**. A green message means e-mail works.

| Message | Meaning / fix |
|---|---|
| refused the login | wrong address or not an App Password (steps 1-3) |
| cannot reach the mail server | no internet / firewall |
| secure connection problem | `caBundle` path does not exist |
| still has the sample email settings | `config.json` still contains `your.sender@gmail.com` |

Customers' mails go to the e-mail they registered with. If nothing arrives, check **Spam**.
To work without e-mail set `"enabled": false`: registration then skips the verification code.

## Keeping e-mails out of Spam
No program can promise inbox placement, but these help:
- Send from a **Gmail** account with an App Password: Google signs the mail, which is the biggest factor.
- SkyDesk sends proper headers (Message-ID, Reply-To), plain-text + HTML, base64-encoded parts and **no password in the
  welcome e-mail** (`email.sendPasswordOnRegister` is `false` by default - e-mails containing passwords look like phishing).
- The first time, open one of the messages in Spam and click **Not spam**, and add the sender to your contacts.
- Keep `fromName` a plain name such as `SkyDesk`; do not change the sender address in the code.
