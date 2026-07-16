CREATE DATABASE baza_Adi;

USE baza_Adi;

CREATE TABLE groups1 (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name_group VARCHAR(100) NOT NULL UNIQUE,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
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

CREATE TABLE users (
    id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(30) NOT NULL,
    pw VARCHAR(30) NOT NULL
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

CREATE TABLE messages (
	id_of_msg INTEGER PRIMARY KEY AUTO_INCREMENT,
    message VARCHAR(4096),
    timeofMessage TIMESTAMP DEFAULT (current_timestamp())
);

CREATE TABLE group_messages (
    group_id INT NOT NULL,
    message_id INT NOT NULL,
    sender_id INT NOT NULL,

    PRIMARY KEY (group_id, message_id),

    FOREIGN KEY (group_id) REFERENCES groups(id) ON DELETE CASCADE,
    FOREIGN KEY (message_id) REFERENCES messages(id_of_msg) ON DELETE CASCADE,
    FOREIGN KEY (sender_id) REFERENCES users(id) ON DELETE CASCADE
);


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


-- Insert sample users
INSERT INTO users (username, pw) VALUES
('Adi', 'pass123'),
('Sara', 'sara_pw'),
('Marko', 'marko_pw'),
('Lejla', 'lejla_pw');

-- Insert sample contacts (friendship relations)
INSERT INTO contacts (friendId1, friendId2) VALUES
(1, 2), -- Adi & Sara
(1, 3), -- Adi & Marko
(2, 4); -- Sara & Lejla

-- Insert sample messages
INSERT INTO messages (message) VALUES
('Hello Sara!'),
('Hey Adi, how are you?'),
('Group meeting at 5 PM'),
('Private chat test message');

INSERT INTO messages (message) VALUES('woooow');

-- Insert sample private messages (linking users to messages)
INSERT INTO privateMessages (id_From, id_of_msg, id_To) VALUES
(1, 1, 2), -- Adi → Sara
(2, 2, 1), -- Sara → Adi
(3, 4, 4); -- Marko → Lejla

-- Insert sample group chats
INSERT INTO groupChats (id_user) VALUES
(1), -- Adi created group
(2); -- Sara created group

-- Insert sample group of people (group metadata)
INSERT INTO groupOfPeople (num_of_users, imeChata) VALUES
(3, 'Study Group'),
(2, 'Work Chat');

-- Insert sample group messages
INSERT INTO groupMessages (id_group, id_From, id_To) VALUES
(1, 1, 2), -- Adi → Sara in Study Group
(1, 2, 3), -- Sara → Marko in Study Group
(2, 2, 4); -- Sara → Lejla in Work Chat

SELECT LAST_INSERT_ID();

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


