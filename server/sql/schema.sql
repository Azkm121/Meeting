CREATE DATABASE IF NOT EXISTS meeting_system
  DEFAULT CHARACTER SET utf8mb4
  DEFAULT COLLATE utf8mb4_unicode_ci;

USE meeting_system;

CREATE TABLE IF NOT EXISTS user (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(64) NOT NULL UNIQUE,
    password_hash VARCHAR(255) NOT NULL,
    nickname VARCHAR(64) NOT NULL,
    avatar_url VARCHAR(255) DEFAULT '',
    email VARCHAR(128) DEFAULT '',
    phone VARCHAR(32) DEFAULT '',
    role VARCHAR(32) NOT NULL DEFAULT 'member',
    status TINYINT NOT NULL DEFAULT 1,
    last_login_at DATETIME NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    INDEX idx_user_status (status),
    INDEX idx_user_role (role)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS user_session (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    user_id BIGINT NOT NULL,
    access_token VARCHAR(255) NOT NULL UNIQUE,
    refresh_token VARCHAR(255) NOT NULL UNIQUE,
    device_id VARCHAR(128) DEFAULT '',
    client_version VARCHAR(64) DEFAULT '',
    ip VARCHAR(64) DEFAULT '',
    expired_at DATETIME NOT NULL,
    revoked TINYINT NOT NULL DEFAULT 0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_session_user (user_id),
    INDEX idx_session_expired (expired_at),
    CONSTRAINT fk_session_user FOREIGN KEY (user_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS meeting (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    meeting_no VARCHAR(32) NOT NULL UNIQUE,
    title VARCHAR(128) NOT NULL,
    creator_id BIGINT NOT NULL,
    host_id BIGINT NOT NULL,
    password_hash VARCHAR(255) DEFAULT '',
    status TINYINT NOT NULL DEFAULT 1,
    is_locked TINYINT NOT NULL DEFAULT 0,
    waiting_room_enabled TINYINT NOT NULL DEFAULT 0,
    scheduled_start_time DATETIME NULL,
    actual_start_time DATETIME NULL,
    end_time DATETIME NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    INDEX idx_meeting_no (meeting_no),
    INDEX idx_meeting_status (status),
    INDEX idx_meeting_creator (creator_id),
    INDEX idx_meeting_host (host_id),
    CONSTRAINT fk_meeting_creator FOREIGN KEY (creator_id) REFERENCES user(id),
    CONSTRAINT fk_meeting_host FOREIGN KEY (host_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS meeting_member (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    meeting_id BIGINT NOT NULL,
    user_id BIGINT NOT NULL,
    role VARCHAR(32) NOT NULL DEFAULT 'member',
    status VARCHAR(32) NOT NULL DEFAULT 'online',
    audio_muted TINYINT NOT NULL DEFAULT 0,
    video_muted TINYINT NOT NULL DEFAULT 0,
    sharing_screen TINYINT NOT NULL DEFAULT 0,
    join_time DATETIME NULL,
    leave_time DATETIME NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    UNIQUE KEY uk_meeting_user (meeting_id, user_id),
    INDEX idx_member_meeting (meeting_id),
    INDEX idx_member_user (user_id),
    INDEX idx_member_status (status),
    CONSTRAINT fk_member_meeting FOREIGN KEY (meeting_id) REFERENCES meeting(id),
    CONSTRAINT fk_member_user FOREIGN KEY (user_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS waiting_room_member (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    meeting_id BIGINT NOT NULL,
    user_id BIGINT NOT NULL,
    status VARCHAR(32) NOT NULL DEFAULT 'waiting',
    reason VARCHAR(255) DEFAULT '',
    requested_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    approved_at DATETIME NULL,
    approved_by BIGINT NULL,
    UNIQUE KEY uk_waiting_meeting_user (meeting_id, user_id),
    INDEX idx_waiting_meeting (meeting_id),
    CONSTRAINT fk_waiting_meeting FOREIGN KEY (meeting_id) REFERENCES meeting(id),
    CONSTRAINT fk_waiting_user FOREIGN KEY (user_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS chat_message (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    meeting_id BIGINT NOT NULL,
    sender_id BIGINT NOT NULL,
    msg_type VARCHAR(32) NOT NULL DEFAULT 'text',
    content TEXT,
    pinned TINYINT NOT NULL DEFAULT 0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_chat_meeting_time (meeting_id, created_at),
    INDEX idx_chat_sender (sender_id),
    CONSTRAINT fk_chat_meeting FOREIGN KEY (meeting_id) REFERENCES meeting(id),
    CONSTRAINT fk_chat_sender FOREIGN KEY (sender_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS meeting_file (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    meeting_id BIGINT NOT NULL,
    uploader_id BIGINT NOT NULL,
    file_name VARCHAR(255) NOT NULL,
    storage_path VARCHAR(512) NOT NULL,
    file_size BIGINT NOT NULL DEFAULT 0,
    file_type VARCHAR(128) DEFAULT '',
    md5 VARCHAR(64) DEFAULT '',
    status TINYINT NOT NULL DEFAULT 1,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_file_meeting (meeting_id),
    INDEX idx_file_uploader (uploader_id),
    CONSTRAINT fk_file_meeting FOREIGN KEY (meeting_id) REFERENCES meeting(id),
    CONSTRAINT fk_file_uploader FOREIGN KEY (uploader_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS vote (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    meeting_id BIGINT NOT NULL,
    creator_id BIGINT NOT NULL,
    title VARCHAR(255) NOT NULL,
    multiple TINYINT NOT NULL DEFAULT 0,
    anonymous TINYINT NOT NULL DEFAULT 0,
    status VARCHAR(32) NOT NULL DEFAULT 'open',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    closed_at DATETIME NULL,
    INDEX idx_vote_meeting (meeting_id),
    INDEX idx_vote_creator (creator_id),
    CONSTRAINT fk_vote_meeting FOREIGN KEY (meeting_id) REFERENCES meeting(id),
    CONSTRAINT fk_vote_creator FOREIGN KEY (creator_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS vote_option (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    vote_id BIGINT NOT NULL,
    option_text VARCHAR(255) NOT NULL,
    sort_no INT NOT NULL DEFAULT 0,
    INDEX idx_vote_option_vote (vote_id),
    CONSTRAINT fk_vote_option_vote FOREIGN KEY (vote_id) REFERENCES vote(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS vote_record (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    vote_id BIGINT NOT NULL,
    option_id BIGINT NOT NULL,
    user_id BIGINT NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uk_vote_user_option (vote_id, user_id, option_id),
    INDEX idx_vote_record_vote (vote_id),
    INDEX idx_vote_record_user (user_id),
    CONSTRAINT fk_vote_record_vote FOREIGN KEY (vote_id) REFERENCES vote(id),
    CONSTRAINT fk_vote_record_option FOREIGN KEY (option_id) REFERENCES vote_option(id),
    CONSTRAINT fk_vote_record_user FOREIGN KEY (user_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS meeting_minutes (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    meeting_id BIGINT NOT NULL UNIQUE,
    editor_id BIGINT NOT NULL,
    summary TEXT,
    conclusion TEXT,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT fk_minutes_meeting FOREIGN KEY (meeting_id) REFERENCES meeting(id),
    CONSTRAINT fk_minutes_editor FOREIGN KEY (editor_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS meeting_todo (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    meeting_id BIGINT NOT NULL,
    minutes_id BIGINT NULL,
    title VARCHAR(255) NOT NULL,
    assignee_id BIGINT NULL,
    deadline DATETIME NULL,
    status TINYINT NOT NULL DEFAULT 0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    INDEX idx_todo_meeting (meeting_id),
    INDEX idx_todo_assignee (assignee_id),
    INDEX idx_todo_status (status),
    CONSTRAINT fk_todo_meeting FOREIGN KEY (meeting_id) REFERENCES meeting(id),
    CONSTRAINT fk_todo_minutes FOREIGN KEY (minutes_id) REFERENCES meeting_minutes(id),
    CONSTRAINT fk_todo_assignee FOREIGN KEY (assignee_id) REFERENCES user(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS operation_log (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    user_id BIGINT NULL,
    action VARCHAR(128) NOT NULL,
    target_type VARCHAR(64) DEFAULT '',
    target_id BIGINT NULL,
    ip VARCHAR(64) DEFAULT '',
    detail TEXT,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_log_user (user_id),
    INDEX idx_log_action (action),
    INDEX idx_log_time (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
