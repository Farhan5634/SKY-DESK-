-- Ready-made customer account for demos (so nobody has to register on stage).
--     e-mail    demo@example.com
--     password  Demo@1234
-- Safe to run more than once (INSERT IGNORE skips it if the account already exists).
USE skydesk_db;
INSERT IGNORE INTO users (name, email, salt, password_hash, is_admin)
VALUES ('Demo Passenger', 'demo@example.com', '5b1d0c7e9a2f4e68', '1ac819599930afb9500ab99ca997f5228fb737a61b611721ccc90330b554c696', 0);
