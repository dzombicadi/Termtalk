CREATE DATABASE IF NOT EXISTS baza_Adi;

USE baza_Adi;

-- Tables are created in dependency order: the ones with no foreign keys
-- first, then the tables that reference them, so this script runs
-- top-to-bottom without "referenced table doesn't exist" errors.

CREATE TABLE groups1 (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name_group VARCHAR(100) NOT NULL UNIQUE,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE users (
    id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(30) NOT NULL,
    pw VARCHAR(255) NOT NULL
);

CREATE TABLE messages (
    id_of_msg INTEGER PRIMARY KEY AUTO_INCREMENT,
    message VARCHAR(4096),
    timeofMessage TIMESTAMP DEFAULT (current_timestamp())
);

CREATE TABLE group_members (
    group_id INT NOT NULL,
    user_id INT NOT NULL,

    PRIMARY KEY (group_id, user_id),

    CONSTRAINT fk_group_members_group
        FOREIGN KEY (group_id)
        REFERENCES baza_Adi.groups1(id)
        ON DELETE CASCADE,

    CONSTRAINT fk_group_members_user
        FOREIGN KEY (user_id)
        REFERENCES baza_Adi.users(id)
        ON DELETE CASCADE
);

CREATE TABLE group_messages (
    group_id INT NOT NULL,
    message_id INT NOT NULL,
    sender_id INT NOT NULL,

    PRIMARY KEY (group_id, message_id),

    CONSTRAINT fk_group_messages_group
        FOREIGN KEY (group_id)
        REFERENCES baza_Adi.groups1(id)
        ON DELETE CASCADE,

    CONSTRAINT fk_group_messages_message
        FOREIGN KEY (message_id)
        REFERENCES baza_Adi.messages(id_of_msg)
        ON DELETE CASCADE,

    CONSTRAINT fk_group_messages_sender
        FOREIGN KEY (sender_id)
        REFERENCES baza_Adi.users(id)
        ON DELETE CASCADE
);

CREATE TABLE contacts (
    userId1 INT NOT NULL,
    userId2 INT NOT NULL,
    areTheyFriends BOOLEAN NOT NULL DEFAULT FALSE,

    PRIMARY KEY (userId1, userId2),
	CONSTRAINT fk_contacts_user1
        FOREIGN KEY (userId1)
        REFERENCES baza_Adi.users(id)
        ON DELETE CASCADE,

    CONSTRAINT fk_contacts_user2
        FOREIGN KEY (userId2)
        REFERENCES baza_Adi.users(id)
        ON DELETE CASCADE
);


CREATE TABLE groupChats (
	id_group INTEGER PRIMARY KEY AUTO_INCREMENT,
    id_user INTEGER,
    FOREIGN KEY (id_user) REFERENCES users(id) ON DELETE CASCADE ON UPDATE CASCADE
);

-- Duplicate of the group_messages table created above; this copy also
-- references a non-existent "groups" table (the real one is "groups1"),
-- so it is left commented out and kept only for reference.
-- CREATE TABLE group_messages (
--     group_id INT NOT NULL,
--     message_id INT NOT NULL,
--     sender_id INT NOT NULL,
--
--     PRIMARY KEY (group_id, message_id),
--
--     FOREIGN KEY (group_id) REFERENCES groups(id) ON DELETE CASCADE,
--     FOREIGN KEY (message_id) REFERENCES messages(id_of_msg) ON DELETE CASCADE,
--     FOREIGN KEY (sender_id) REFERENCES users(id) ON DELETE CASCADE
-- );


CREATE TABLE groupOfPeople (
	id_group INTEGER PRIMARY KEY AUTO_INCREMENT,
    num_of_users INTEGER NOT NULL,
    imeChata VARCHAR(50) NOT NULL,
    FOREIGN KEY (id_group) REFERENCES groupChats(id_group) ON DELETE CASCADE ON UPDATE CASCADE
);

CREATE TABLE privateMessages (
	id_From INTEGER NOT NULL,
    id_of_msg INTEGER PRIMARY KEY,
    id_To INTEGER NOT NULL,
    FOREIGN KEY (id_From) REFERENCES users(id) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (id_To) REFERENCES users(id) ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (id_of_msg) REFERENCES messages(id_of_msg) ON DELETE CASCADE ON UPDATE CASCADE
);


-- ============================================================================
-- Sample data (so the tables are not empty on a fresh setup)
-- ============================================================================

-- Users. NOTE: the app hashes passwords with Argon2id at registration, so these
-- placeholder values cannot be used to log in - register a fresh user to sign
-- in. These rows exist so contacts/messages/groups can reference real users.
INSERT INTO users (username, pw) VALUES
('Adi',   '$argon2id$v=19$m=65536,t=2,p=1$VFzhEn2DL/2u3pzKrvK5pQ$mia9o/OTkrjWflPjliOb6tx4zNWtl+lvhcUo8dxmzSM'),
('Sara',  '$argon2id$v=19$m=65536,t=2,p=1$0zHrp8EGLbxW5Jvl3lhx1Q$9YYGlfAS7rh1crATyUArFuldQP5KZBlzHrlUNypCcnU'),
('Marko', '$argon2id$v=19$m=65536,t=2,p=1$s2QJ+l+2W5y8TKngrqwDdw$abYRKGNVmtWHULY68UoNcfgX2RzOfJ/ArBPWLBLEXfo'),
('Lejla', '$argon2id$v=19$m=65536,t=2,p=1$ZyW44fdef0vPocPUHP50mQ$aYzTo68hReTUGScnFsRvJ1ekv7T7gJi43pWE5EeXaD0');

-- Contacts / friendships (areTheyFriends = TRUE means the request was accepted)
INSERT INTO contacts (userId1, userId2, areTheyFriends) VALUES
(1, 2, TRUE),    -- Adi & Sara are friends
(1, 3, TRUE),    -- Adi & Marko are friends
(2, 4, FALSE);   -- Sara sent Lejla a friend request (still pending)

-- Message bodies (ids auto-increment to 1, 2, 3 on a fresh database)
INSERT INTO messages (message) VALUES
('Hello Sara!'),
('Hey Adi, how are you?'),
('Study session at 5 PM?');

-- Private messages link a message to a sender/receiver (messages 1 and 2)
INSERT INTO privateMessages (id_From, id_of_msg, id_To) VALUES
(1, 1, 2),   -- Adi  -> Sara
(2, 2, 1);   -- Sara -> Adi

-- A group with three members
INSERT INTO groups1 (name_group) VALUES ('Study Group');   -- group id 1

INSERT INTO group_members (group_id, user_id) VALUES
(1, 1),   -- Adi
(1, 2),   -- Sara
(1, 3);   -- Marko

-- A group message (message 3, posted by Adi to Study Group)
INSERT INTO group_messages (group_id, message_id, sender_id) VALUES
(1, 3, 1);


SELECT * FROM users;
SELECT * FROM privateMessages;

SELECT * FROM contacts;


SELECT messages.id_of_msg, privateMessages.id_From, privateMessages.id_To, users1.username, users2.username, messages.message, messages.timeofMessage
FROM messages INNER JOIN privateMessages ON messages.id_of_msg = privateMessages.id_of_msg
INNER JOIN users users1 ON privateMessages.id_From = users1.id INNER JOIN users users2 ON privateMessages.id_To = users2.id
WHERE privateMessages.id_of_msg = 4;

SELECT messages.id_of_msg, privateMessages.id_From, privateMessages.id_To, users1.username, users2.username, messages.message, messages.timeofMessage
FROM messages INNER JOIN privateMessages ON messages.id_of_msg = privateMessages.id_of_msg
INNER JOIN users users1 ON privateMessages.id_From = users1.id INNER JOIN users users2 ON privateMessages.id_To = users2.id
WHERE (privateMessages.id_From = 1 AND privateMessages.id_To = 2) OR (privateMessages.id_From = 2 AND privateMessages.id_To = 1)
ORDER BY messages.timeofMessage ASC;

CREATE USER 'chatapp'@'localhost' IDENTIFIED BY 'adi123';
GRANT ALL PRIVILEGES ON baza_Adi.* TO 'chatapp'@'localhost';
FLUSH PRIVILEGES;

SELECT * FROM privateMessages;
SELECT * FROM messages;
SELECT * FROM users;
SELECT * FROM groups1;
SELECT * FROM group_members;
SELECT * FROM group_messages;
SELECT * FROM contacts;


UPDATE messages
SET message = CONVERT(BINARY CONVERT(message USING latin1) USING utf8mb4);

SHOW TABLES FROM baza_Adi;


