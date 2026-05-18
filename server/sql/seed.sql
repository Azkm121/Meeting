USE meeting_system;

INSERT INTO user (username, password_hash, nickname, email, role, status)
VALUES ('admin', 'admin123', 'Admin', 'admin@example.com', 'admin', 1)
ON DUPLICATE KEY UPDATE
    nickname = VALUES(nickname),
    email = VALUES(email),
    role = VALUES(role),
    status = VALUES(status);
