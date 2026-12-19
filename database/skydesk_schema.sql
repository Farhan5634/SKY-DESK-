-- !! BEFORE YOU RUN THIS FILE: replace CHANGE_ME_DB_PASSWORD (3 places below) with your own password,
-- !! and put the SAME password in config.json -> database -> password.

-- =============================================================================================
--  SkyDesk  -  complete database in ONE file  (tables + fictional crew + flights + app login)
-- =============================================================================================
--  HOW TO RUN (MySQL Workbench):
--    1. Connect to your local server as an administrator (root).
--    2. File > Open SQL Script... > choose this file.
--    3. Click the lightning icon (Execute all). It takes about a minute: it creates ~120,000 flights.
--    4. Put the SAME host / user / password in config.json (they are already filled in for you).
--
--  It is safe to run twice: existing data is kept, and the app login is re-created with the
--  password written below.
--
--  NEW CONNECTION DETAILS (the previous host / user / password are no longer used):
--      host      127.0.0.1        (this computer)
--      port      3306
--      database  skydesk_db
--      user      skydesk_app
--      password  CHANGE_ME_DB_PASSWORD
-- =============================================================================================

CREATE DATABASE IF NOT EXISTS skydesk_db CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
USE skydesk_db;

-- ---------------------------------------------------------------------------------------------
-- 1) Tables
-- ---------------------------------------------------------------------------------------------
CREATE TABLE IF NOT EXISTS users (
    id            INT AUTO_INCREMENT PRIMARY KEY,
    name          VARCHAR(100) NOT NULL,
    email         VARCHAR(120) NOT NULL UNIQUE,
    salt          CHAR(16)     NOT NULL,
    password_hash CHAR(64)     NOT NULL,
    is_admin      TINYINT(1)   NOT NULL DEFAULT 0,
    created_at    TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS flights (
    id           INT AUTO_INCREMENT PRIMARY KEY,
    flight_code  VARCHAR(10)   NOT NULL,
    origin       CHAR(3)       NOT NULL,
    destination  CHAR(3)       NOT NULL,
    departure    DATETIME      NOT NULL,
    arrival      DATETIME      NOT NULL,
    price        DECIMAL(10,2) NOT NULL,
    total_seats  INT           NOT NULL DEFAULT 60,
    active       TINYINT(1)    NOT NULL DEFAULT 1,
    INDEX idx_route (origin, destination, departure),
    UNIQUE KEY uq_code_departure (flight_code, departure)
);

CREATE TABLE IF NOT EXISTS bookings (
    id             INT AUTO_INCREMENT PRIMARY KEY,
    user_id        INT NOT NULL,
    flight_id      INT NOT NULL,
    seat_no        VARCHAR(4) NULL,          -- set to NULL when cancelled (frees the seat)
    passenger_name VARCHAR(100) NOT NULL,
    cnic           CHAR(13)     NOT NULL,
    phone          VARCHAR(15)  NOT NULL,
    amount         DECIMAL(10,2) NOT NULL,
    status         ENUM('PENDING','PAID','CANCELLED') NOT NULL DEFAULT 'PENDING',
    created_at     TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id)   REFERENCES users(id),
    FOREIGN KEY (flight_id) REFERENCES flights(id),
    UNIQUE KEY uq_flight_seat (flight_id, seat_no)   -- two people can never hold the same seat
);

CREATE TABLE IF NOT EXISTS payments (
    id              INT AUTO_INCREMENT PRIMARY KEY,
    booking_id      INT NOT NULL,
    method          VARCHAR(20) NOT NULL,
    transaction_ref VARCHAR(64) NOT NULL,
    amount          DECIMAL(10,2) NOT NULL,
    status          ENUM('SUCCESS','FAILED','REFUNDED') NOT NULL,
    created_at      TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (booking_id) REFERENCES bookings(id)
);

-- ---------------------------------------------------------------------------------------------
-- 2) Staff (fictional pilots, first officers, cabin crew) and the remaining tables
-- ---------------------------------------------------------------------------------------------
CREATE TABLE IF NOT EXISTS staff (
    id               INT AUTO_INCREMENT PRIMARY KEY,
    full_name        VARCHAR(80) NOT NULL,
    role             ENUM('PILOT','COPILOT','CREW') NOT NULL,
    rank_title       VARCHAR(40) NOT NULL,
    experience_years INT NOT NULL,
    license_no       VARCHAR(24) NOT NULL,
    nationality      VARCHAR(30) NOT NULL,
    UNIQUE KEY uq_staff_license (license_no)
);

CREATE TABLE IF NOT EXISTS flight_crew (
    flight_id INT NOT NULL,
    slot      TINYINT NOT NULL,          -- 1 captain, 2 first officer, 3 cabin lead, 4-6 cabin crew
    staff_id  INT NOT NULL,
    PRIMARY KEY (flight_id, slot),
    FOREIGN KEY (flight_id) REFERENCES flights(id) ON DELETE CASCADE,
    FOREIGN KEY (staff_id)  REFERENCES staff(id)
);

CREATE TABLE IF NOT EXISTS lounge_memberships (
    id          INT AUTO_INCREMENT PRIMARY KEY,
    user_id     INT NOT NULL,
    tier        ENUM('NORMAL','PREMIUM') NOT NULL,
    card_number VARCHAR(24) NOT NULL,
    price       DECIMAL(10,2) NOT NULL,
    valid_from  DATE NOT NULL,
    valid_until DATE NOT NULL,
    created_at  TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_card (card_number),
    FOREIGN KEY (user_id) REFERENCES users(id)
);

CREATE TABLE IF NOT EXISTS notifications (
    id         INT AUTO_INCREMENT PRIMARY KEY,
    user_id    INT NOT NULL,
    message    VARCHAR(300) NOT NULL,
    is_read    TINYINT(1) NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id)
);


-- fictional staff (pilots, first officers, cabin crew)
INSERT IGNORE INTO staff (full_name, role, rank_title, experience_years, license_no, nationality) VALUES
  ('Capt. Imran Qureshi','PILOT','Captain',22,'SD-ATPL-1001','Pakistani'),
  ('Capt. Faisal Mahmood','PILOT','Captain',19,'SD-ATPL-1002','Pakistani'),
  ('Capt. Nadia Rehman','PILOT','Captain',17,'SD-ATPL-1003','Pakistani'),
  ('Capt. Hassan Ali Shah','PILOT','Captain',24,'SD-ATPL-1004','Pakistani'),
  ('Capt. Omar Siddiqui','PILOT','Captain',21,'SD-ATPL-1005','Pakistani'),
  ('Capt. Sana Javed','PILOT','Captain',16,'SD-ATPL-1006','Pakistani'),
  ('Capt. Bilal Chaudhry','PILOT','Captain',20,'SD-ATPL-1007','Pakistani'),
  ('Capt. Ayesha Karim','PILOT','Captain',18,'SD-ATPL-1008','Pakistani'),
  ('Capt. Daniel Hughes','PILOT','Captain',23,'SD-ATPL-1009','British'),
  ('Capt. Marta Keller','PILOT','Captain',15,'SD-ATPL-1010','German'),
  ('Usman Tariq','COPILOT','First Officer',9,'SD-CPL-1011','Pakistani'),
  ('Hira Baig','COPILOT','First Officer',8,'SD-CPL-1012','Pakistani'),
  ('Zain Abbas','COPILOT','First Officer',11,'SD-CPL-1013','Pakistani'),
  ('Maryam Siddique','COPILOT','First Officer',7,'SD-CPL-1014','Pakistani'),
  ('Talha Mirza','COPILOT','First Officer',10,'SD-CPL-1015','Pakistani'),
  ('Rabia Noor','COPILOT','First Officer',6,'SD-CPL-1016','Pakistani'),
  ('Kamran Yousaf','COPILOT','First Officer',12,'SD-CPL-1017','Pakistani'),
  ('Sidra Anwar','COPILOT','First Officer',8,'SD-CPL-1018','Pakistani'),
  ('Adeel Rauf','COPILOT','First Officer',9,'SD-CPL-1019','Pakistani'),
  ('Laura Bennett','COPILOT','First Officer',7,'SD-CPL-1020','Australian'),
  ('Aiman Dar','CREW','Chief Purser',12,'SD-CC-1021','Pakistani'),
  ('Hamza Bhatti','CREW','Purser',3,'SD-CC-1022','Pakistani'),
  ('Mehwish Khawaja','CREW','Purser',2,'SD-CC-1023','Pakistani'),
  ('Danish Raza','CREW','Senior Cabin Crew',13,'SD-CC-1024','Pakistani'),
  ('Rida Soomro','CREW','Senior Cabin Crew',6,'SD-CC-1025','Pakistani'),
  ('Shahzaib Malik','CREW','Senior Cabin Crew',5,'SD-CC-1026','Pakistani'),
  ('Komal Cheema','CREW','Cabin Crew',5,'SD-CC-1027','Pakistani'),
  ('Arslan Awan','CREW','Cabin Crew',4,'SD-CC-1028','Pakistani'),
  ('Iqra Kiani','CREW','Cabin Crew',13,'SD-CC-1029','Pakistani'),
  ('Fahad Durrani','CREW','Cabin Crew',3,'SD-CC-1030','Pakistani'),
  ('Anum Butt','CREW','Cabin Crew',12,'SD-CC-1031','Pakistani'),
  ('Saad Ansari','CREW','Cabin Crew',13,'SD-CC-1032','Pakistani'),
  ('Zoya Hashmi','CREW','Cabin Crew',10,'SD-CC-1033','Pakistani'),
  ('Taimoor Paracha','CREW','Cabin Crew',3,'SD-CC-1034','Pakistani'),
  ('Mahnoor Mirza','CREW','Cabin Crew',11,'SD-CC-1035','Pakistani'),
  ('Haris Gul','CREW','Cabin Crew',8,'SD-CC-1036','Pakistani'),
  ('Laiba Lodhi','CREW','Cabin Crew',2,'SD-CC-1037','Pakistani'),
  ('Waqas Zaidi','CREW','Cabin Crew',2,'SD-CC-1038','Pakistani'),
  ('Sabeen Mughal','CREW','Cabin Crew',3,'SD-CC-1039','Pakistani'),
  ('Noman Farooqi','CREW','Cabin Crew',5,'SD-CC-1040','Pakistani'),
  ('Fariha Wattoo','CREW','Cabin Crew',5,'SD-CC-1041','Pakistani'),
  ('Salman Sheikh','CREW','Cabin Crew',10,'SD-CC-1042','Pakistani'),
  ('Areeba Rana','CREW','Cabin Crew',11,'SD-CC-1043','Pakistani'),
  ('Junaid Niazi','CREW','Cabin Crew',2,'SD-CC-1044','Pakistani'),
  ('Hoorain Syed','CREW','Cabin Crew',10,'SD-CC-1045','Pakistani'),
  ('Rayyan Jatoi','CREW','Cabin Crew',5,'SD-CC-1046','Pakistani');


-- ---------------------------------------------------------------------------------------------
-- 3) Flights: local (SL...) and international (SI...), every day.
--    Arrival = departure + flight time (time zones are ignored in this sample data).
-- ---------------------------------------------------------------------------------------------
DROP PROCEDURE IF EXISTS add_flights;
DELIMITER //
CREATE PROCEDURE add_flights(IN start_day DATE, IN days INT)
BEGIN
  DECLARE i INT DEFAULT 0;
  DECLARE v_day DATE;
  WHILE i < days DO
    SET v_day = DATE_ADD(start_day, INTERVAL i DAY);
    INSERT IGNORE INTO flights (flight_code, origin, destination, departure, arrival, price, total_seats, active)
    SELECT t.code, t.org, t.dst, TIMESTAMP(v_day, t.dep), TIMESTAMP(v_day, t.arr), t.price, 60, 1
    FROM (
      SELECT 'SL101' AS code,'KHI' AS org,'LHE' AS dst,'05:30:00' AS dep,'07:30:00' AS arr,32500 AS price UNION ALL
      SELECT 'SL102' AS code,'LHE' AS org,'KHI' AS dst,'17:20:00' AS dep,'19:20:00' AS arr,32500 AS price UNION ALL
      SELECT 'SL103' AS code,'KHI' AS org,'LHE' AS dst,'19:10:00' AS dep,'21:10:00' AS arr,32500 AS price UNION ALL
      SELECT 'SL104' AS code,'LHE' AS org,'KHI' AS dst,'12:30:00' AS dep,'14:30:00' AS arr,32500 AS price UNION ALL
      SELECT 'SL105' AS code,'KHI' AS org,'ISB' AS dst,'06:45:00' AS dep,'08:52:00' AS arr,35000 AS price UNION ALL
      SELECT 'SL106' AS code,'ISB' AS org,'KHI' AS dst,'19:10:00' AS dep,'21:17:00' AS arr,35000 AS price UNION ALL
      SELECT 'SL107' AS code,'KHI' AS org,'ISB' AS dst,'20:45:00' AS dep,'22:52:00' AS arr,35000 AS price UNION ALL
      SELECT 'SL108' AS code,'ISB' AS org,'KHI' AS dst,'05:30:00' AS dep,'07:37:00' AS arr,35000 AS price UNION ALL
      SELECT 'SL109' AS code,'LHE' AS org,'ISB' AS dst,'08:15:00' AS dep,'09:12:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL110' AS code,'ISB' AS org,'LHE' AS dst,'20:45:00' AS dep,'21:42:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL111' AS code,'LHE' AS org,'ISB' AS dst,'22:30:00' AS dep,'23:27:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL112' AS code,'ISB' AS org,'LHE' AS dst,'06:45:00' AS dep,'07:42:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL113' AS code,'KHI' AS org,'PEW' AS dst,'09:40:00' AS dep,'11:46:00' AS arr,34500 AS price UNION ALL
      SELECT 'SL114' AS code,'PEW' AS org,'KHI' AS dst,'22:30:00' AS dep,'24:36:00' AS arr,34500 AS price UNION ALL
      SELECT 'SL115' AS code,'KHI' AS org,'UET' AS dst,'11:10:00' AS dep,'12:34:00' AS arr,21500 AS price UNION ALL
      SELECT 'SL116' AS code,'UET' AS org,'KHI' AS dst,'14:05:00' AS dep,'15:29:00' AS arr,21500 AS price UNION ALL
      SELECT 'SL117' AS code,'KHI' AS org,'MUX' AS dst,'12:30:00' AS dep,'14:05:00' AS arr,25000 AS price UNION ALL
      SELECT 'SL118' AS code,'MUX' AS org,'KHI' AS dst,'15:50:00' AS dep,'17:25:00' AS arr,25000 AS price UNION ALL
      SELECT 'SL119' AS code,'KHI' AS org,'LYP' AS dst,'05:30:00' AS dep,'07:21:00' AS arr,30000 AS price UNION ALL
      SELECT 'SL120' AS code,'LYP' AS org,'KHI' AS dst,'17:20:00' AS dep,'19:11:00' AS arr,30000 AS price UNION ALL
      SELECT 'SL121' AS code,'KHI' AS org,'SKT' AS dst,'06:45:00' AS dep,'08:51:00' AS arr,34500 AS price UNION ALL
      SELECT 'SL122' AS code,'SKT' AS org,'KHI' AS dst,'19:10:00' AS dep,'21:16:00' AS arr,34500 AS price UNION ALL
      SELECT 'SL123' AS code,'KHI' AS org,'GWD' AS dst,'08:15:00' AS dep,'09:30:00' AS arr,18500 AS price UNION ALL
      SELECT 'SL124' AS code,'GWD' AS org,'KHI' AS dst,'20:45:00' AS dep,'22:00:00' AS arr,18500 AS price UNION ALL
      SELECT 'SL125' AS code,'KHI' AS org,'TUK' AS dst,'09:40:00' AS dep,'10:50:00' AS arr,17000 AS price UNION ALL
      SELECT 'SL126' AS code,'TUK' AS org,'KHI' AS dst,'22:30:00' AS dep,'23:40:00' AS arr,17000 AS price UNION ALL
      SELECT 'SL127' AS code,'KHI' AS org,'SKZ' AS dst,'11:10:00' AS dep,'12:14:00' AS arr,15000 AS price UNION ALL
      SELECT 'SL128' AS code,'SKZ' AS org,'KHI' AS dst,'14:05:00' AS dep,'15:09:00' AS arr,15000 AS price UNION ALL
      SELECT 'SL129' AS code,'KHI' AS org,'BHV' AS dst,'12:30:00' AS dep,'14:00:00' AS arr,23500 AS price UNION ALL
      SELECT 'SL130' AS code,'BHV' AS org,'KHI' AS dst,'15:50:00' AS dep,'17:20:00' AS arr,23500 AS price UNION ALL
      SELECT 'SL131' AS code,'KHI' AS org,'RYK' AS dst,'05:30:00' AS dep,'06:46:00' AS arr,19000 AS price UNION ALL
      SELECT 'SL132' AS code,'RYK' AS org,'KHI' AS dst,'17:20:00' AS dep,'18:36:00' AS arr,19000 AS price UNION ALL
      SELECT 'SL133' AS code,'KHI' AS org,'PSI' AS dst,'06:45:00' AS dep,'07:52:00' AS arr,16000 AS price UNION ALL
      SELECT 'SL134' AS code,'PSI' AS org,'KHI' AS dst,'19:10:00' AS dep,'20:17:00' AS arr,16000 AS price UNION ALL
      SELECT 'SL135' AS code,'KHI' AS org,'MJD' AS dst,'08:15:00' AS dep,'09:13:00' AS arr,13500 AS price UNION ALL
      SELECT 'SL136' AS code,'MJD' AS org,'KHI' AS dst,'20:45:00' AS dep,'21:43:00' AS arr,13500 AS price UNION ALL
      SELECT 'SL137' AS code,'KHI' AS org,'HDD' AS dst,'09:40:00' AS dep,'10:25:00' AS arr,9500 AS price UNION ALL
      SELECT 'SL138' AS code,'HDD' AS org,'KHI' AS dst,'22:30:00' AS dep,'23:15:00' AS arr,9500 AS price UNION ALL
      SELECT 'SL139' AS code,'KHI' AS org,'KDD' AS dst,'11:10:00' AS dep,'12:12:00' AS arr,14500 AS price UNION ALL
      SELECT 'SL140' AS code,'KDD' AS org,'KHI' AS dst,'14:05:00' AS dep,'15:07:00' AS arr,14500 AS price UNION ALL
      SELECT 'SL141' AS code,'KHI' AS org,'DBA' AS dst,'12:30:00' AS dep,'13:48:00' AS arr,19500 AS price UNION ALL
      SELECT 'SL142' AS code,'DBA' AS org,'KHI' AS dst,'15:50:00' AS dep,'17:08:00' AS arr,19500 AS price UNION ALL
      SELECT 'SL143' AS code,'KHI' AS org,'PJG' AS dst,'05:30:00' AS dep,'06:36:00' AS arr,16000 AS price UNION ALL
      SELECT 'SL144' AS code,'PJG' AS org,'KHI' AS dst,'17:20:00' AS dep,'18:26:00' AS arr,16000 AS price UNION ALL
      SELECT 'SL145' AS code,'KHI' AS org,'WNS' AS dst,'06:45:00' AS dep,'07:35:00' AS arr,11000 AS price UNION ALL
      SELECT 'SL146' AS code,'WNS' AS org,'KHI' AS dst,'19:10:00' AS dep,'20:00:00' AS arr,11000 AS price UNION ALL
      SELECT 'SL147' AS code,'KHI' AS org,'JAG' AS dst,'08:15:00' AS dep,'09:23:00' AS arr,16500 AS price UNION ALL
      SELECT 'SL148' AS code,'JAG' AS org,'KHI' AS dst,'20:45:00' AS dep,'21:53:00' AS arr,16500 AS price UNION ALL
      SELECT 'SL149' AS code,'LHE' AS org,'PEW' AS dst,'09:40:00' AS dep,'10:47:00' AS arr,16000 AS price UNION ALL
      SELECT 'SL150' AS code,'PEW' AS org,'LHE' AS dst,'22:30:00' AS dep,'23:37:00' AS arr,16000 AS price UNION ALL
      SELECT 'SL151' AS code,'LHE' AS org,'UET' AS dst,'11:10:00' AS dep,'12:45:00' AS arr,25000 AS price UNION ALL
      SELECT 'SL152' AS code,'UET' AS org,'LHE' AS dst,'14:05:00' AS dep,'15:40:00' AS arr,25000 AS price UNION ALL
      SELECT 'SL153' AS code,'LHE' AS org,'MUX' AS dst,'12:30:00' AS dep,'13:31:00' AS arr,14500 AS price UNION ALL
      SELECT 'SL154' AS code,'MUX' AS org,'LHE' AS dst,'15:50:00' AS dep,'16:51:00' AS arr,14500 AS price UNION ALL
      SELECT 'SL155' AS code,'LHE' AS org,'GIL' AS dst,'05:30:00' AS dep,'06:45:00' AS arr,18500 AS price UNION ALL
      SELECT 'SL156' AS code,'GIL' AS org,'LHE' AS dst,'17:20:00' AS dep,'18:35:00' AS arr,18500 AS price UNION ALL
      SELECT 'SL157' AS code,'LHE' AS org,'BHV' AS dst,'06:45:00' AS dep,'07:49:00' AS arr,15000 AS price UNION ALL
      SELECT 'SL158' AS code,'BHV' AS org,'LHE' AS dst,'19:10:00' AS dep,'20:14:00' AS arr,15000 AS price UNION ALL
      SELECT 'SL159' AS code,'LHE' AS org,'RYK' AS dst,'08:15:00' AS dep,'09:34:00' AS arr,19500 AS price UNION ALL
      SELECT 'SL160' AS code,'RYK' AS org,'LHE' AS dst,'20:45:00' AS dep,'22:04:00' AS arr,19500 AS price UNION ALL
      SELECT 'SL161' AS code,'LHE' AS org,'DEA' AS dst,'09:40:00' AS dep,'10:49:00' AS arr,16500 AS price UNION ALL
      SELECT 'SL162' AS code,'DEA' AS org,'LHE' AS dst,'22:30:00' AS dep,'23:39:00' AS arr,16500 AS price UNION ALL
      SELECT 'SL163' AS code,'LHE' AS org,'SKZ' AS dst,'11:10:00' AS dep,'12:42:00' AS arr,24000 AS price UNION ALL
      SELECT 'SL164' AS code,'SKZ' AS org,'LHE' AS dst,'14:05:00' AS dep,'15:37:00' AS arr,24000 AS price UNION ALL
      SELECT 'SL165' AS code,'LHE' AS org,'DSK' AS dst,'12:30:00' AS dep,'13:32:00' AS arr,14500 AS price UNION ALL
      SELECT 'SL166' AS code,'DSK' AS org,'LHE' AS dst,'15:50:00' AS dep,'16:52:00' AS arr,14500 AS price UNION ALL
      SELECT 'SL167' AS code,'LHE' AS org,'LYP' AS dst,'05:30:00' AS dep,'06:16:00' AS arr,9500 AS price UNION ALL
      SELECT 'SL168' AS code,'LYP' AS org,'LHE' AS dst,'17:20:00' AS dep,'18:06:00' AS arr,9500 AS price UNION ALL
      SELECT 'SL169' AS code,'ISB' AS org,'PEW' AS dst,'06:45:00' AS dep,'07:31:00' AS arr,9500 AS price UNION ALL
      SELECT 'SL170' AS code,'PEW' AS org,'ISB' AS dst,'19:10:00' AS dep,'19:56:00' AS arr,9500 AS price UNION ALL
      SELECT 'SL171' AS code,'ISB' AS org,'UET' AS dst,'08:15:00' AS dep,'09:45:00' AS arr,23500 AS price UNION ALL
      SELECT 'SL172' AS code,'UET' AS org,'ISB' AS dst,'20:45:00' AS dep,'22:15:00' AS arr,23500 AS price UNION ALL
      SELECT 'SL173' AS code,'ISB' AS org,'MUX' AS dst,'09:40:00' AS dep,'10:48:00' AS arr,16500 AS price UNION ALL
      SELECT 'SL174' AS code,'MUX' AS org,'ISB' AS dst,'22:30:00' AS dep,'23:38:00' AS arr,16500 AS price UNION ALL
      SELECT 'SL175' AS code,'ISB' AS org,'LYP' AS dst,'11:10:00' AS dep,'12:05:00' AS arr,12500 AS price UNION ALL
      SELECT 'SL176' AS code,'LYP' AS org,'ISB' AS dst,'14:05:00' AS dep,'15:00:00' AS arr,12500 AS price UNION ALL
      SELECT 'SL177' AS code,'ISB' AS org,'SKT' AS dst,'12:30:00' AS dep,'13:20:00' AS arr,10500 AS price UNION ALL
      SELECT 'SL178' AS code,'SKT' AS org,'ISB' AS dst,'15:50:00' AS dep,'16:40:00' AS arr,10500 AS price UNION ALL
      SELECT 'SL179' AS code,'ISB' AS org,'GIL' AS dst,'05:30:00' AS dep,'06:29:00' AS arr,13500 AS price UNION ALL
      SELECT 'SL180' AS code,'GIL' AS org,'ISB' AS dst,'17:20:00' AS dep,'18:19:00' AS arr,13500 AS price UNION ALL
      SELECT 'SL181' AS code,'ISB' AS org,'KDU' AS dst,'06:45:00' AS dep,'07:46:00' AS arr,14000 AS price UNION ALL
      SELECT 'SL182' AS code,'KDU' AS org,'ISB' AS dst,'19:10:00' AS dep,'20:11:00' AS arr,14000 AS price UNION ALL
      SELECT 'SL183' AS code,'ISB' AS org,'CJL' AS dst,'08:15:00' AS dep,'09:12:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL184' AS code,'CJL' AS org,'ISB' AS dst,'20:45:00' AS dep,'21:42:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL185' AS code,'ISB' AS org,'MFG' AS dst,'09:40:00' AS dep,'10:23:00' AS arr,8500 AS price UNION ALL
      SELECT 'SL186' AS code,'MFG' AS org,'ISB' AS dst,'22:30:00' AS dep,'23:13:00' AS arr,8500 AS price UNION ALL
      SELECT 'SL187' AS code,'ISB' AS org,'DSK' AS dst,'11:10:00' AS dep,'12:06:00' AS arr,12500 AS price UNION ALL
      SELECT 'SL188' AS code,'DSK' AS org,'ISB' AS dst,'14:05:00' AS dep,'15:01:00' AS arr,12500 AS price UNION ALL
      SELECT 'SL189' AS code,'ISB' AS org,'BNP' AS dst,'12:30:00' AS dep,'13:23:00' AS arr,12000 AS price UNION ALL
      SELECT 'SL190' AS code,'BNP' AS org,'ISB' AS dst,'15:50:00' AS dep,'16:43:00' AS arr,12000 AS price UNION ALL
      SELECT 'SL191' AS code,'ISB' AS org,'GWD' AS dst,'05:30:00' AS dep,'07:59:00' AS arr,42000 AS price UNION ALL
      SELECT 'SL192' AS code,'GWD' AS org,'ISB' AS dst,'17:20:00' AS dep,'19:49:00' AS arr,42000 AS price UNION ALL
      SELECT 'SL193' AS code,'ISB' AS org,'SKZ' AS dst,'06:45:00' AS dep,'08:23:00' AS arr,25500 AS price UNION ALL
      SELECT 'SL194' AS code,'SKZ' AS org,'ISB' AS dst,'19:10:00' AS dep,'20:48:00' AS arr,25500 AS price UNION ALL
      SELECT 'SL195' AS code,'UET' AS org,'PJG' AS dst,'08:15:00' AS dep,'09:28:00' AS arr,18000 AS price UNION ALL
      SELECT 'SL196' AS code,'PJG' AS org,'UET' AS dst,'20:45:00' AS dep,'21:58:00' AS arr,18000 AS price UNION ALL
      SELECT 'SL197' AS code,'UET' AS org,'KDD' AS dst,'09:40:00' AS dep,'10:37:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL198' AS code,'KDD' AS org,'UET' AS dst,'22:30:00' AS dep,'23:27:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL199' AS code,'UET' AS org,'PZH' AS dst,'11:10:00' AS dep,'12:07:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL200' AS code,'PZH' AS org,'UET' AS dst,'14:05:00' AS dep,'15:02:00' AS arr,13000 AS price UNION ALL
      SELECT 'SL201' AS code,'UET' AS org,'DBA' AS dst,'12:30:00' AS dep,'13:29:00' AS arr,13500 AS price UNION ALL
      SELECT 'SL202' AS code,'DBA' AS org,'UET' AS dst,'15:50:00' AS dep,'16:49:00' AS arr,13500 AS price UNION ALL
      SELECT 'SL203' AS code,'UET' AS org,'TUK' AS dst,'05:30:00' AS dep,'06:55:00' AS arr,22000 AS price UNION ALL
      SELECT 'SL204' AS code,'TUK' AS org,'UET' AS dst,'17:20:00' AS dep,'18:45:00' AS arr,22000 AS price UNION ALL
      SELECT 'SL205' AS code,'UET' AS org,'GWD' AS dst,'06:45:00' AS dep,'08:19:00' AS arr,24500 AS price UNION ALL
      SELECT 'SL206' AS code,'GWD' AS org,'UET' AS dst,'19:10:00' AS dep,'20:44:00' AS arr,24500 AS price UNION ALL
      SELECT 'SI101' AS code,'KHI' AS org,'DXB' AS dst,'05:30:00' AS dep,'07:44:00' AS arr,67000 AS price UNION ALL
      SELECT 'SI102' AS code,'DXB' AS org,'KHI' AS dst,'17:20:00' AS dep,'19:34:00' AS arr,67000 AS price UNION ALL
      SELECT 'SI103' AS code,'KHI' AS org,'DXB' AS dst,'19:10:00' AS dep,'21:24:00' AS arr,67000 AS price UNION ALL
      SELECT 'SI104' AS code,'DXB' AS org,'KHI' AS dst,'12:30:00' AS dep,'14:44:00' AS arr,67000 AS price UNION ALL
      SELECT 'SI105' AS code,'LHE' AS org,'DXB' AS dst,'06:45:00' AS dep,'09:58:00' AS arr,94000 AS price UNION ALL
      SELECT 'SI106' AS code,'DXB' AS org,'LHE' AS dst,'19:10:00' AS dep,'22:23:00' AS arr,94000 AS price UNION ALL
      SELECT 'SI107' AS code,'LHE' AS org,'DXB' AS dst,'20:45:00' AS dep,'23:58:00' AS arr,94000 AS price UNION ALL
      SELECT 'SI108' AS code,'DXB' AS org,'LHE' AS dst,'05:30:00' AS dep,'08:43:00' AS arr,94000 AS price UNION ALL
      SELECT 'SI109' AS code,'ISB' AS org,'DXB' AS dst,'08:15:00' AS dep,'11:24:00' AS arr,92000 AS price UNION ALL
      SELECT 'SI110' AS code,'DXB' AS org,'ISB' AS dst,'20:45:00' AS dep,'23:54:00' AS arr,92000 AS price UNION ALL
      SELECT 'SI111' AS code,'ISB' AS org,'DXB' AS dst,'22:30:00' AS dep,'25:39:00' AS arr,92000 AS price UNION ALL
      SELECT 'SI112' AS code,'DXB' AS org,'ISB' AS dst,'06:45:00' AS dep,'09:54:00' AS arr,92000 AS price UNION ALL
      SELECT 'SI113' AS code,'KHI' AS org,'DOH' AS dst,'09:40:00' AS dep,'12:22:00' AS arr,80000 AS price UNION ALL
      SELECT 'SI114' AS code,'DOH' AS org,'KHI' AS dst,'22:30:00' AS dep,'25:12:00' AS arr,80000 AS price UNION ALL
      SELECT 'SI115' AS code,'KHI' AS org,'DOH' AS dst,'14:05:00' AS dep,'16:47:00' AS arr,80000 AS price UNION ALL
      SELECT 'SI116' AS code,'DOH' AS org,'KHI' AS dst,'08:15:00' AS dep,'10:57:00' AS arr,80000 AS price UNION ALL
      SELECT 'SI117' AS code,'LHE' AS org,'DOH' AS dst,'11:10:00' AS dep,'14:49:00' AS arr,105000 AS price UNION ALL
      SELECT 'SI118' AS code,'DOH' AS org,'LHE' AS dst,'14:05:00' AS dep,'17:44:00' AS arr,105000 AS price UNION ALL
      SELECT 'SI119' AS code,'LHE' AS org,'DOH' AS dst,'15:50:00' AS dep,'19:29:00' AS arr,105000 AS price UNION ALL
      SELECT 'SI120' AS code,'DOH' AS org,'LHE' AS dst,'09:40:00' AS dep,'13:19:00' AS arr,105000 AS price UNION ALL
      SELECT 'SI121' AS code,'ISB' AS org,'DOH' AS dst,'12:30:00' AS dep,'16:03:00' AS arr,102000 AS price UNION ALL
      SELECT 'SI122' AS code,'DOH' AS org,'ISB' AS dst,'15:50:00' AS dep,'19:23:00' AS arr,102000 AS price UNION ALL
      SELECT 'SI123' AS code,'ISB' AS org,'DOH' AS dst,'17:20:00' AS dep,'20:53:00' AS arr,102000 AS price UNION ALL
      SELECT 'SI124' AS code,'DOH' AS org,'ISB' AS dst,'11:10:00' AS dep,'14:43:00' AS arr,102000 AS price UNION ALL
      SELECT 'SI125' AS code,'KHI' AS org,'JED' AS dst,'05:30:00' AS dep,'09:50:00' AS arr,123000 AS price UNION ALL
      SELECT 'SI126' AS code,'JED' AS org,'KHI' AS dst,'17:20:00' AS dep,'21:40:00' AS arr,123000 AS price UNION ALL
      SELECT 'SI127' AS code,'KHI' AS org,'JED' AS dst,'19:10:00' AS dep,'23:30:00' AS arr,123000 AS price UNION ALL
      SELECT 'SI128' AS code,'JED' AS org,'KHI' AS dst,'12:30:00' AS dep,'16:50:00' AS arr,123000 AS price UNION ALL
      SELECT 'SI129' AS code,'LHE' AS org,'JED' AS dst,'06:45:00' AS dep,'12:03:00' AS arr,149000 AS price UNION ALL
      SELECT 'SI130' AS code,'JED' AS org,'LHE' AS dst,'19:10:00' AS dep,'24:28:00' AS arr,149000 AS price UNION ALL
      SELECT 'SI131' AS code,'LHE' AS org,'JED' AS dst,'20:45:00' AS dep,'26:03:00' AS arr,149000 AS price UNION ALL
      SELECT 'SI132' AS code,'JED' AS org,'LHE' AS dst,'05:30:00' AS dep,'10:48:00' AS arr,149000 AS price UNION ALL
      SELECT 'SI133' AS code,'ISB' AS org,'JED' AS dst,'08:15:00' AS dep,'13:26:00' AS arr,145000 AS price UNION ALL
      SELECT 'SI134' AS code,'JED' AS org,'ISB' AS dst,'20:45:00' AS dep,'25:56:00' AS arr,145000 AS price UNION ALL
      SELECT 'SI135' AS code,'ISB' AS org,'JED' AS dst,'22:30:00' AS dep,'27:41:00' AS arr,145000 AS price UNION ALL
      SELECT 'SI136' AS code,'JED' AS org,'ISB' AS dst,'06:45:00' AS dep,'11:56:00' AS arr,145000 AS price UNION ALL
      SELECT 'SI137' AS code,'KHI' AS org,'RUH' AS dst,'09:40:00' AS dep,'12:59:00' AS arr,96000 AS price UNION ALL
      SELECT 'SI138' AS code,'RUH' AS org,'KHI' AS dst,'22:30:00' AS dep,'25:49:00' AS arr,96000 AS price UNION ALL
      SELECT 'SI139' AS code,'LHE' AS org,'RUH' AS dst,'11:10:00' AS dep,'15:25:00' AS arr,120000 AS price UNION ALL
      SELECT 'SI140' AS code,'RUH' AS org,'LHE' AS dst,'14:05:00' AS dep,'18:20:00' AS arr,120000 AS price UNION ALL
      SELECT 'SI141' AS code,'ISB' AS org,'RUH' AS dst,'12:30:00' AS dep,'16:37:00' AS arr,117000 AS price UNION ALL
      SELECT 'SI142' AS code,'RUH' AS org,'ISB' AS dst,'15:50:00' AS dep,'19:57:00' AS arr,117000 AS price UNION ALL
      SELECT 'SI143' AS code,'KHI' AS org,'AUH' AS dst,'05:30:00' AS dep,'07:49:00' AS arr,70000 AS price UNION ALL
      SELECT 'SI144' AS code,'AUH' AS org,'KHI' AS dst,'17:20:00' AS dep,'19:39:00' AS arr,70000 AS price UNION ALL
      SELECT 'SI145' AS code,'LHE' AS org,'AUH' AS dst,'06:45:00' AS dep,'10:06:00' AS arr,97000 AS price UNION ALL
      SELECT 'SI146' AS code,'AUH' AS org,'LHE' AS dst,'19:10:00' AS dep,'22:31:00' AS arr,97000 AS price UNION ALL
      SELECT 'SI147' AS code,'ISB' AS org,'AUH' AS dst,'08:15:00' AS dep,'11:32:00' AS arr,95000 AS price UNION ALL
      SELECT 'SI148' AS code,'AUH' AS org,'ISB' AS dst,'20:45:00' AS dep,'24:02:00' AS arr,95000 AS price UNION ALL
      SELECT 'SI149' AS code,'KHI' AS org,'SHJ' AS dst,'09:40:00' AS dep,'11:52:00' AS arr,67000 AS price UNION ALL
      SELECT 'SI150' AS code,'SHJ' AS org,'KHI' AS dst,'22:30:00' AS dep,'24:42:00' AS arr,67000 AS price UNION ALL
      SELECT 'SI151' AS code,'LHE' AS org,'SHJ' AS dst,'11:10:00' AS dep,'14:22:00' AS arr,93000 AS price UNION ALL
      SELECT 'SI152' AS code,'SHJ' AS org,'LHE' AS dst,'14:05:00' AS dep,'17:17:00' AS arr,93000 AS price UNION ALL
      SELECT 'SI153' AS code,'ISB' AS org,'SHJ' AS dst,'12:30:00' AS dep,'15:38:00' AS arr,91000 AS price UNION ALL
      SELECT 'SI154' AS code,'SHJ' AS org,'ISB' AS dst,'15:50:00' AS dep,'18:58:00' AS arr,91000 AS price UNION ALL
      SELECT 'SI155' AS code,'KHI' AS org,'MCT' AS dst,'05:30:00' AS dep,'07:23:00' AS arr,58000 AS price UNION ALL
      SELECT 'SI156' AS code,'MCT' AS org,'KHI' AS dst,'17:20:00' AS dep,'19:13:00' AS arr,58000 AS price UNION ALL
      SELECT 'SI157' AS code,'LHE' AS org,'MCT' AS dst,'06:45:00' AS dep,'09:46:00' AS arr,88000 AS price UNION ALL
      SELECT 'SI158' AS code,'MCT' AS org,'LHE' AS dst,'19:10:00' AS dep,'22:11:00' AS arr,88000 AS price UNION ALL
      SELECT 'SI159' AS code,'ISB' AS org,'MCT' AS dst,'08:15:00' AS dep,'11:14:00' AS arr,87000 AS price UNION ALL
      SELECT 'SI160' AS code,'MCT' AS org,'ISB' AS dst,'20:45:00' AS dep,'23:44:00' AS arr,87000 AS price UNION ALL
      SELECT 'SI161' AS code,'KHI' AS org,'DMM' AS dst,'09:40:00' AS dep,'12:36:00' AS arr,86000 AS price UNION ALL
      SELECT 'SI162' AS code,'DMM' AS org,'KHI' AS dst,'22:30:00' AS dep,'25:26:00' AS arr,86000 AS price UNION ALL
      SELECT 'SI163' AS code,'LHE' AS org,'DMM' AS dst,'11:10:00' AS dep,'14:58:00' AS arr,109000 AS price UNION ALL
      SELECT 'SI164' AS code,'DMM' AS org,'LHE' AS dst,'14:05:00' AS dep,'17:53:00' AS arr,109000 AS price UNION ALL
      SELECT 'SI165' AS code,'ISB' AS org,'DMM' AS dst,'12:30:00' AS dep,'16:11:00' AS arr,106000 AS price UNION ALL
      SELECT 'SI166' AS code,'DMM' AS org,'ISB' AS dst,'15:50:00' AS dep,'19:31:00' AS arr,106000 AS price UNION ALL
      SELECT 'SI167' AS code,'KHI' AS org,'MED' AS dst,'05:30:00' AS dep,'09:42:00' AS arr,119000 AS price UNION ALL
      SELECT 'SI168' AS code,'MED' AS org,'KHI' AS dst,'17:20:00' AS dep,'21:32:00' AS arr,119000 AS price UNION ALL
      SELECT 'SI169' AS code,'LHE' AS org,'MED' AS dst,'06:45:00' AS dep,'11:50:00' AS arr,143000 AS price UNION ALL
      SELECT 'SI170' AS code,'MED' AS org,'LHE' AS dst,'19:10:00' AS dep,'24:15:00' AS arr,143000 AS price UNION ALL
      SELECT 'SI171' AS code,'ISB' AS org,'MED' AS dst,'08:15:00' AS dep,'13:11:00' AS arr,139000 AS price UNION ALL
      SELECT 'SI172' AS code,'MED' AS org,'ISB' AS dst,'20:45:00' AS dep,'25:41:00' AS arr,139000 AS price UNION ALL
      SELECT 'SI173' AS code,'PEW' AS org,'DXB' AS dst,'09:40:00' AS dep,'12:42:00' AS arr,89000 AS price UNION ALL
      SELECT 'SI174' AS code,'DXB' AS org,'PEW' AS dst,'22:30:00' AS dep,'25:32:00' AS arr,89000 AS price UNION ALL
      SELECT 'SI175' AS code,'PEW' AS org,'SHJ' AS dst,'11:10:00' AS dep,'14:11:00' AS arr,88000 AS price UNION ALL
      SELECT 'SI176' AS code,'SHJ' AS org,'PEW' AS dst,'14:05:00' AS dep,'17:06:00' AS arr,88000 AS price UNION ALL
      SELECT 'SI177' AS code,'PEW' AS org,'DOH' AS dst,'12:30:00' AS dep,'15:56:00' AS arr,99000 AS price UNION ALL
      SELECT 'SI178' AS code,'DOH' AS org,'PEW' AS dst,'15:50:00' AS dep,'19:16:00' AS arr,99000 AS price UNION ALL
      SELECT 'SI179' AS code,'PEW' AS org,'JED' AS dst,'05:30:00' AS dep,'10:33:00' AS arr,142000 AS price UNION ALL
      SELECT 'SI180' AS code,'JED' AS org,'PEW' AS dst,'17:20:00' AS dep,'22:23:00' AS arr,142000 AS price UNION ALL
      SELECT 'SI181' AS code,'MUX' AS org,'DXB' AS dst,'06:45:00' AS dep,'09:35:00' AS arr,83000 AS price UNION ALL
      SELECT 'SI182' AS code,'DXB' AS org,'MUX' AS dst,'19:10:00' AS dep,'22:00:00' AS arr,83000 AS price UNION ALL
      SELECT 'SI183' AS code,'MUX' AS org,'SHJ' AS dst,'08:15:00' AS dep,'11:04:00' AS arr,83000 AS price UNION ALL
      SELECT 'SI184' AS code,'SHJ' AS org,'MUX' AS dst,'20:45:00' AS dep,'23:34:00' AS arr,83000 AS price UNION ALL
      SELECT 'SI185' AS code,'MUX' AS org,'JED' AS dst,'09:40:00' AS dep,'14:36:00' AS arr,139000 AS price UNION ALL
      SELECT 'SI186' AS code,'JED' AS org,'MUX' AS dst,'22:30:00' AS dep,'27:26:00' AS arr,139000 AS price UNION ALL
      SELECT 'SI187' AS code,'SKT' AS org,'DXB' AS dst,'11:10:00' AS dep,'14:26:00' AS arr,94000 AS price UNION ALL
      SELECT 'SI188' AS code,'DXB' AS org,'SKT' AS dst,'14:05:00' AS dep,'17:21:00' AS arr,94000 AS price UNION ALL
      SELECT 'SI189' AS code,'SKT' AS org,'DOH' AS dst,'12:30:00' AS dep,'16:11:00' AS arr,106000 AS price UNION ALL
      SELECT 'SI190' AS code,'DOH' AS org,'SKT' AS dst,'15:50:00' AS dep,'19:31:00' AS arr,106000 AS price UNION ALL
      SELECT 'SI191' AS code,'LYP' AS org,'DXB' AS dst,'05:30:00' AS dep,'08:33:00' AS arr,89000 AS price UNION ALL
      SELECT 'SI192' AS code,'DXB' AS org,'LYP' AS dst,'17:20:00' AS dep,'20:23:00' AS arr,89000 AS price UNION ALL
      SELECT 'SI193' AS code,'LYP' AS org,'JED' AS dst,'06:45:00' AS dep,'11:53:00' AS arr,144000 AS price UNION ALL
      SELECT 'SI194' AS code,'JED' AS org,'LYP' AS dst,'19:10:00' AS dep,'24:18:00' AS arr,144000 AS price UNION ALL
      SELECT 'SI195' AS code,'UET' AS org,'DXB' AS dst,'08:15:00' AS dep,'10:34:00' AS arr,70000 AS price UNION ALL
      SELECT 'SI196' AS code,'DXB' AS org,'UET' AS dst,'20:45:00' AS dep,'23:04:00' AS arr,70000 AS price UNION ALL
      SELECT 'SI197' AS code,'KHI' AS org,'IKA' AS dst,'09:40:00' AS dep,'12:49:00' AS arr,92000 AS price UNION ALL
      SELECT 'SI198' AS code,'IKA' AS org,'KHI' AS dst,'22:30:00' AS dep,'25:39:00' AS arr,92000 AS price UNION ALL
      SELECT 'SI199' AS code,'ISB' AS org,'IKA' AS dst,'11:10:00' AS dep,'14:24:00' AS arr,94000 AS price UNION ALL
      SELECT 'SI200' AS code,'IKA' AS org,'ISB' AS dst,'14:05:00' AS dep,'17:19:00' AS arr,94000 AS price UNION ALL
      SELECT 'SI201' AS code,'LHE' AS org,'MHD' AS dst,'12:30:00' AS dep,'15:04:00' AS arr,76000 AS price UNION ALL
      SELECT 'SI202' AS code,'MHD' AS org,'LHE' AS dst,'15:50:00' AS dep,'18:24:00' AS arr,76000 AS price UNION ALL
      SELECT 'SI203' AS code,'KHI' AS org,'MHD' AS dst,'05:30:00' AS dep,'08:03:00' AS arr,76000 AS price UNION ALL
      SELECT 'SI204' AS code,'MHD' AS org,'KHI' AS dst,'17:20:00' AS dep,'19:53:00' AS arr,76000 AS price UNION ALL
      SELECT 'SI205' AS code,'ISB' AS org,'PEK' AS dst,'06:45:00' AS dep,'12:24:00' AS arr,157000 AS price UNION ALL
      SELECT 'SI206' AS code,'PEK' AS org,'ISB' AS dst,'19:10:00' AS dep,'24:49:00' AS arr,157000 AS price UNION ALL
      SELECT 'SI207' AS code,'LHE' AS org,'CAN' AS dst,'08:15:00' AS dep,'13:54:00' AS arr,157000 AS price UNION ALL
      SELECT 'SI208' AS code,'CAN' AS org,'LHE' AS dst,'20:45:00' AS dep,'26:24:00' AS arr,157000 AS price UNION ALL
      SELECT 'SI209' AS code,'ISB' AS org,'URC' AS dst,'09:40:00' AS dep,'12:33:00' AS arr,84000 AS price UNION ALL
      SELECT 'SI210' AS code,'URC' AS org,'ISB' AS dst,'22:30:00' AS dep,'25:23:00' AS arr,84000 AS price UNION ALL
      SELECT 'SI211' AS code,'LHE' AS org,'URC' AS dst,'11:10:00' AS dep,'14:09:00' AS arr,87000 AS price UNION ALL
      SELECT 'SI212' AS code,'URC' AS org,'LHE' AS dst,'14:05:00' AS dep,'17:04:00' AS arr,87000 AS price UNION ALL
      SELECT 'SI213' AS code,'KHI' AS org,'CAN' AS dst,'12:30:00' AS dep,'19:04:00' AS arr,182000 AS price UNION ALL
      SELECT 'SI214' AS code,'CAN' AS org,'KHI' AS dst,'15:50:00' AS dep,'22:24:00' AS arr,182000 AS price UNION ALL
      SELECT 'SI215' AS code,'ISB' AS org,'PVG' AS dst,'05:30:00' AS dep,'11:57:00' AS arr,179000 AS price UNION ALL
      SELECT 'SI216' AS code,'PVG' AS org,'ISB' AS dst,'17:20:00' AS dep,'23:47:00' AS arr,179000 AS price UNION ALL
      SELECT 'SI217' AS code,'ISB' AS org,'JFK' AS dst,'06:45:00' AS dep,'21:21:00' AS arr,394000 AS price UNION ALL
      SELECT 'SI218' AS code,'JFK' AS org,'ISB' AS dst,'19:10:00' AS dep,'33:46:00' AS arr,394000 AS price UNION ALL
      SELECT 'SI219' AS code,'LHE' AS org,'JFK' AS dst,'08:15:00' AS dep,'23:11:00' AS arr,403000 AS price UNION ALL
      SELECT 'SI220' AS code,'JFK' AS org,'LHE' AS dst,'20:45:00' AS dep,'35:41:00' AS arr,403000 AS price UNION ALL
      SELECT 'SI221' AS code,'KHI' AS org,'JFK' AS dst,'09:40:00' AS dep,'25:01:00' AS arr,414000 AS price UNION ALL
      SELECT 'SI222' AS code,'JFK' AS org,'KHI' AS dst,'22:30:00' AS dep,'37:51:00' AS arr,414000 AS price UNION ALL
      SELECT 'SI223' AS code,'ISB' AS org,'ORD' AS dst,'11:10:00' AS dep,'26:09:00' AS arr,404000 AS price UNION ALL
      SELECT 'SI224' AS code,'ORD' AS org,'ISB' AS dst,'14:05:00' AS dep,'29:04:00' AS arr,404000 AS price UNION ALL
      SELECT 'SI225' AS code,'LHE' AS org,'LAX' AS dst,'12:30:00' AS dep,'29:00:00' AS arr,444000 AS price UNION ALL
      SELECT 'SI226' AS code,'LAX' AS org,'LHE' AS dst,'15:50:00' AS dep,'32:20:00' AS arr,444000 AS price UNION ALL
      SELECT 'SI227' AS code,'KHI' AS org,'LAX' AS dst,'05:30:00' AS dep,'23:03:00' AS arr,472000 AS price UNION ALL
      SELECT 'SI228' AS code,'LAX' AS org,'KHI' AS dst,'17:20:00' AS dep,'34:53:00' AS arr,472000 AS price UNION ALL
      SELECT 'SI229' AS code,'ISB' AS org,'LHR' AS dst,'06:45:00' AS dep,'15:03:00' AS arr,228000 AS price UNION ALL
      SELECT 'SI230' AS code,'LHR' AS org,'ISB' AS dst,'19:10:00' AS dep,'27:28:00' AS arr,228000 AS price UNION ALL
      SELECT 'SI231' AS code,'LHE' AS org,'LHR' AS dst,'08:15:00' AS dep,'16:53:00' AS arr,236000 AS price UNION ALL
      SELECT 'SI232' AS code,'LHR' AS org,'LHE' AS dst,'20:45:00' AS dep,'29:23:00' AS arr,236000 AS price UNION ALL
      SELECT 'SI233' AS code,'KHI' AS org,'LHR' AS dst,'09:40:00' AS dep,'18:20:00' AS arr,237000 AS price UNION ALL
      SELECT 'SI234' AS code,'LHR' AS org,'KHI' AS dst,'22:30:00' AS dep,'31:10:00' AS arr,237000 AS price UNION ALL
      SELECT 'SI235' AS code,'ISB' AS org,'MAN' AS dst,'11:10:00' AS dep,'19:35:00' AS arr,230000 AS price UNION ALL
      SELECT 'SI236' AS code,'MAN' AS org,'ISB' AS dst,'14:05:00' AS dep,'22:30:00' AS arr,230000 AS price UNION ALL
      SELECT 'SI237' AS code,'LHE' AS org,'MAN' AS dst,'12:30:00' AS dep,'21:14:00' AS arr,239000 AS price UNION ALL
      SELECT 'SI238' AS code,'MAN' AS org,'LHE' AS dst,'15:50:00' AS dep,'24:34:00' AS arr,239000 AS price UNION ALL
      SELECT 'SI239' AS code,'ISB' AS org,'BHX' AS dst,'05:30:00' AS dep,'13:53:00' AS arr,230000 AS price UNION ALL
      SELECT 'SI240' AS code,'BHX' AS org,'ISB' AS dst,'17:20:00' AS dep,'25:43:00' AS arr,230000 AS price UNION ALL
      SELECT 'SI241' AS code,'LHE' AS org,'BHX' AS dst,'06:45:00' AS dep,'15:28:00' AS arr,239000 AS price UNION ALL
      SELECT 'SI242' AS code,'BHX' AS org,'LHE' AS dst,'19:10:00' AS dep,'27:53:00' AS arr,239000 AS price UNION ALL
      SELECT 'SI243' AS code,'KHI' AS org,'MAN' AS dst,'08:15:00' AS dep,'17:04:00' AS arr,241000 AS price UNION ALL
      SELECT 'SI244' AS code,'MAN' AS org,'KHI' AS dst,'20:45:00' AS dep,'29:34:00' AS arr,241000 AS price UNION ALL
      SELECT 'SI245' AS code,'ISB' AS org,'FRA' AS dst,'09:40:00' AS dep,'17:13:00' AS arr,208000 AS price UNION ALL
      SELECT 'SI246' AS code,'FRA' AS org,'ISB' AS dst,'22:30:00' AS dep,'30:03:00' AS arr,208000 AS price UNION ALL
      SELECT 'SI247' AS code,'LHE' AS org,'FRA' AS dst,'11:10:00' AS dep,'19:03:00' AS arr,216000 AS price UNION ALL
      SELECT 'SI248' AS code,'FRA' AS org,'LHE' AS dst,'14:05:00' AS dep,'21:58:00' AS arr,216000 AS price UNION ALL
      SELECT 'SI249' AS code,'KHI' AS org,'FRA' AS dst,'12:30:00' AS dep,'20:22:00' AS arr,216000 AS price UNION ALL
      SELECT 'SI250' AS code,'FRA' AS org,'KHI' AS dst,'15:50:00' AS dep,'23:42:00' AS arr,216000 AS price UNION ALL
      SELECT 'SI251' AS code,'ISB' AS org,'MUC' AS dst,'05:30:00' AS dep,'12:47:00' AS arr,201000 AS price UNION ALL
      SELECT 'SI252' AS code,'MUC' AS org,'ISB' AS dst,'17:20:00' AS dep,'24:37:00' AS arr,201000 AS price UNION ALL
      SELECT 'SI253' AS code,'LHE' AS org,'BER' AS dst,'06:45:00' AS dep,'14:11:00' AS arr,205000 AS price UNION ALL
      SELECT 'SI254' AS code,'BER' AS org,'LHE' AS dst,'19:10:00' AS dep,'26:36:00' AS arr,205000 AS price UNION ALL
      SELECT 'SI255' AS code,'KHI' AS org,'MUC' AS dst,'08:15:00' AS dep,'15:47:00' AS arr,207000 AS price UNION ALL
      SELECT 'SI256' AS code,'MUC' AS org,'KHI' AS dst,'20:45:00' AS dep,'28:17:00' AS arr,207000 AS price UNION ALL
      SELECT 'SI257' AS code,'ISB' AS org,'SYD' AS dst,'09:40:00' AS dep,'24:16:00' AS arr,394000 AS price UNION ALL
      SELECT 'SI258' AS code,'SYD' AS org,'ISB' AS dst,'22:30:00' AS dep,'37:06:00' AS arr,394000 AS price UNION ALL
      SELECT 'SI259' AS code,'LHE' AS org,'SYD' AS dst,'11:10:00' AS dep,'25:27:00' AS arr,386000 AS price UNION ALL
      SELECT 'SI260' AS code,'SYD' AS org,'LHE' AS dst,'14:05:00' AS dep,'28:22:00' AS arr,386000 AS price UNION ALL
      SELECT 'SI261' AS code,'KHI' AS org,'MEL' AS dst,'12:30:00' AS dep,'26:35:00' AS arr,380000 AS price UNION ALL
      SELECT 'SI262' AS code,'MEL' AS org,'KHI' AS dst,'15:50:00' AS dep,'29:55:00' AS arr,380000 AS price UNION ALL
      SELECT 'SI263' AS code,'LHE' AS org,'MEL' AS dst,'05:30:00' AS dep,'19:30:00' AS arr,378000 AS price UNION ALL
      SELECT 'SI264' AS code,'MEL' AS org,'LHE' AS dst,'17:20:00' AS dep,'31:20:00' AS arr,378000 AS price UNION ALL
      SELECT 'SI265' AS code,'KHI' AS org,'SYD' AS dst,'06:45:00' AS dep,'21:15:00' AS arr,391000 AS price UNION ALL
      SELECT 'SI266' AS code,'SYD' AS org,'KHI' AS dst,'19:10:00' AS dep,'33:40:00' AS arr,391000 AS price UNION ALL
      SELECT 'SI267' AS code,'ISB' AS org,'YYZ' AS dst,'08:15:00' AS dep,'22:43:00' AS arr,390000 AS price UNION ALL
      SELECT 'SI268' AS code,'YYZ' AS org,'ISB' AS dst,'20:45:00' AS dep,'35:13:00' AS arr,390000 AS price UNION ALL
      SELECT 'SI269' AS code,'LHE' AS org,'YYZ' AS dst,'09:40:00' AS dep,'24:28:00' AS arr,399000 AS price UNION ALL
      SELECT 'SI270' AS code,'YYZ' AS org,'LHE' AS dst,'22:30:00' AS dep,'37:18:00' AS arr,399000 AS price UNION ALL
      SELECT 'SI271' AS code,'KHI' AS org,'YYZ' AS dst,'11:10:00' AS dep,'26:30:00' AS arr,413000 AS price UNION ALL
      SELECT 'SI272' AS code,'YYZ' AS org,'KHI' AS dst,'14:05:00' AS dep,'29:25:00' AS arr,413000 AS price UNION ALL
      SELECT 'SI273' AS code,'ISB' AS org,'YVR' AS dst,'12:30:00' AS dep,'26:35:00' AS arr,380000 AS price UNION ALL
      SELECT 'SI274' AS code,'YVR' AS org,'ISB' AS dst,'15:50:00' AS dep,'29:55:00' AS arr,380000 AS price UNION ALL
      SELECT 'SI275' AS code,'LHE' AS org,'YVR' AS dst,'05:30:00' AS dep,'19:50:00' AS arr,387000 AS price UNION ALL
      SELECT 'SI276' AS code,'YVR' AS org,'LHE' AS dst,'17:20:00' AS dep,'31:40:00' AS arr,387000 AS price UNION ALL
      SELECT 'SI277' AS code,'ISB' AS org,'FCO' AS dst,'06:45:00' AS dep,'14:07:00' AS arr,203000 AS price UNION ALL
      SELECT 'SI278' AS code,'FCO' AS org,'ISB' AS dst,'19:10:00' AS dep,'26:32:00' AS arr,203000 AS price UNION ALL
      SELECT 'SI279' AS code,'LHE' AS org,'FCO' AS dst,'08:15:00' AS dep,'15:55:00' AS arr,211000 AS price UNION ALL
      SELECT 'SI280' AS code,'FCO' AS org,'LHE' AS dst,'20:45:00' AS dep,'28:25:00' AS arr,211000 AS price UNION ALL
      SELECT 'SI281' AS code,'KHI' AS org,'MXP' AS dst,'09:40:00' AS dep,'17:28:00' AS arr,214000 AS price UNION ALL
      SELECT 'SI282' AS code,'MXP' AS org,'KHI' AS dst,'22:30:00' AS dep,'30:18:00' AS arr,214000 AS price UNION ALL
      SELECT 'SI283' AS code,'ISB' AS org,'MXP' AS dst,'11:10:00' AS dep,'18:47:00' AS arr,210000 AS price UNION ALL
      SELECT 'SI284' AS code,'MXP' AS org,'ISB' AS dst,'14:05:00' AS dep,'21:42:00' AS arr,210000 AS price UNION ALL
      SELECT 'SI285' AS code,'ISB' AS org,'NRT' AS dst,'12:30:00' AS dep,'20:49:00' AS arr,228000 AS price UNION ALL
      SELECT 'SI286' AS code,'NRT' AS org,'ISB' AS dst,'15:50:00' AS dep,'24:09:00' AS arr,228000 AS price UNION ALL
      SELECT 'SI287' AS code,'LHE' AS org,'NRT' AS dst,'05:30:00' AS dep,'13:45:00' AS arr,226000 AS price UNION ALL
      SELECT 'SI288' AS code,'NRT' AS org,'LHE' AS dst,'17:20:00' AS dep,'25:35:00' AS arr,226000 AS price UNION ALL
      SELECT 'SI289' AS code,'KHI' AS org,'NRT' AS dst,'06:45:00' AS dep,'16:12:00' AS arr,258000 AS price UNION ALL
      SELECT 'SI290' AS code,'NRT' AS org,'KHI' AS dst,'19:10:00' AS dep,'28:37:00' AS arr,258000 AS price UNION ALL
      SELECT 'SI291' AS code,'KHI' AS org,'KIX' AS dst,'08:15:00' AS dep,'17:10:00' AS arr,244000 AS price UNION ALL
      SELECT 'SI292' AS code,'KIX' AS org,'KHI' AS dst,'20:45:00' AS dep,'29:40:00' AS arr,244000 AS price UNION ALL
      SELECT 'SI293' AS code,'LHE' AS org,'KIX' AS dst,'09:40:00' AS dep,'17:24:00' AS arr,213000 AS price UNION ALL
      SELECT 'SI294' AS code,'KIX' AS org,'LHE' AS dst,'22:30:00' AS dep,'30:14:00' AS arr,213000 AS price
    ) AS t;
    SET i = i + 1;
  END WHILE;
END//
DELIMITER ;

-- one CALL per month (keeps every statement short). 23 Nov 2026 -> 31 Dec 2027.
CALL add_flights('2026-11-23', 8);
CALL add_flights('2026-12-01', 31);
CALL add_flights('2027-01-01', 31);
CALL add_flights('2027-02-01', 28);
CALL add_flights('2027-03-01', 31);
CALL add_flights('2027-04-01', 30);
CALL add_flights('2027-05-01', 31);
CALL add_flights('2027-06-01', 30);
CALL add_flights('2027-07-01', 31);
CALL add_flights('2027-08-01', 31);
CALL add_flights('2027-09-01', 30);
CALL add_flights('2027-10-01', 31);
CALL add_flights('2027-11-01', 30);
CALL add_flights('2027-12-01', 31);
DROP PROCEDURE add_flights;

-- ---------------------------------------------------------------------------------------------
-- 4) App login: the C++ program connects with this account (limited rights: no DROP, no ALTER).
--    Created for both 'localhost' and '127.0.0.1' so it works whichever way the host is written.
--    MySQL 8.4+/9 no longer ships the old "mysql_native_password" plugin, so the script tries it
--    first and quietly falls back to the server's default login method.
-- ---------------------------------------------------------------------------------------------
DROP PROCEDURE IF EXISTS skydesk_make_login;
DELIMITER //
CREATE PROCEDURE skydesk_make_login(IN u VARCHAR(32), IN h VARCHAR(60), IN pw VARCHAR(64))
BEGIN
    DECLARE native_failed INT DEFAULT 0;
    DECLARE CONTINUE HANDLER FOR SQLEXCEPTION SET native_failed = 1;

    SET @sd_sql = CONCAT('DROP USER IF EXISTS ''', u, '''@''', h, '''');
    PREPARE st FROM @sd_sql; EXECUTE st; DEALLOCATE PREPARE st;

    SET @sd_sql = CONCAT('CREATE USER ''', u, '''@''', h, ''' IDENTIFIED WITH mysql_native_password BY ''', pw, '''');
    PREPARE st FROM @sd_sql; EXECUTE st; DEALLOCATE PREPARE st;

    IF native_failed = 1 THEN
        SET @sd_sql = CONCAT('CREATE USER ''', u, '''@''', h, ''' IDENTIFIED BY ''', pw, '''');
        PREPARE st FROM @sd_sql; EXECUTE st; DEALLOCATE PREPARE st;
    END IF;

    SET @sd_sql = CONCAT('GRANT SELECT, INSERT, UPDATE, DELETE ON skydesk_db.* TO ''', u, '''@''', h, '''');
    PREPARE st FROM @sd_sql; EXECUTE st; DEALLOCATE PREPARE st;
END//
DELIMITER ;

CALL skydesk_make_login('skydesk_app', 'localhost', 'CHANGE_ME_DB_PASSWORD');
CALL skydesk_make_login('skydesk_app', '127.0.0.1', 'CHANGE_ME_DB_PASSWORD');
DROP PROCEDURE skydesk_make_login;
FLUSH PRIVILEGES;

-- ---------------------------------------------------------------------------------------------
-- OPTIONAL (remove the leading "-- " to use): give the MySQL "root" account a new password.
-- Replace NewRootPassword with your own strong password and keep it somewhere safe.
-- ---------------------------------------------------------------------------------------------
-- ALTER USER 'root'@'localhost' IDENTIFIED BY 'NewRootPassword';

-- Customers register inside the program. The administrator logs in from the start screen
-- (user and password are in config.json -> "admin").

-- ---------------------------------------------------------------------------------------------
-- 5) Demo customer account (for presentations):  demo@example.com  /  Demo@1234
--    Public demo password: remove this block (or change it) for anything but a demo.
-- ---------------------------------------------------------------------------------------------
INSERT IGNORE INTO users (name, email, salt, password_hash, is_admin)
VALUES ('Demo Passenger', 'demo@example.com', '5b1d0c7e9a2f4e68', '1ac819599930afb9500ab99ca997f5228fb737a61b611721ccc90330b554c696', 0);
