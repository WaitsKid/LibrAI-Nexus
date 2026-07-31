-- LibrAI Nexus database schema
-- MySQL 8.0+。首次运行前执行本文件，再按 migrations 目录中的编号顺序完成升级。

CREATE DATABASE IF NOT EXISTS librai_nexus
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE librai_nexus;

SET FOREIGN_KEY_CHECKS = 0;
DROP TABLE IF EXISTS post_likes;
DROP TABLE IF EXISTS notifications;
DROP TABLE IF EXISTS community_posts;
DROP TABLE IF EXISTS borrow_records;
DROP TABLE IF EXISTS books;
DROP TABLE IF EXISTS categories;
DROP TABLE IF EXISTS users;
SET FOREIGN_KEY_CHECKS = 1;

CREATE TABLE users (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    account VARCHAR(32) NOT NULL,
    password_hash CHAR(64) NOT NULL,
    password_salt VARCHAR(64) NOT NULL,
    name VARCHAR(40) NOT NULL,
    class_name VARCHAR(60) NULL,
    email VARCHAR(120) NULL,
    phone VARCHAR(20) NULL,
    avatar VARCHAR(512) NULL,
    role ENUM('reader', 'admin') NOT NULL DEFAULT 'reader',
    status ENUM('active', 'disabled') NOT NULL DEFAULT 'active',
    credit_score INT NOT NULL DEFAULT 100,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uk_users_account (account),
    UNIQUE KEY uk_users_email (email),
    KEY idx_users_role_status (role, status)
) ENGINE=InnoDB;

CREATE TABLE categories (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    name VARCHAR(50) NOT NULL,
    description VARCHAR(255) NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uk_categories_name (name)
) ENGINE=InnoDB;

CREATE TABLE books (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    isbn VARCHAR(32) NOT NULL,
    title VARCHAR(160) NOT NULL,
    author VARCHAR(120) NOT NULL,
    publisher VARCHAR(120) NULL,
    publish_date DATE NULL,
    category_id BIGINT UNSIGNED NULL,
    description TEXT NULL,
    cover_path VARCHAR(512) NULL,
    location VARCHAR(80) NULL,
    total_count INT UNSIGNED NOT NULL DEFAULT 0,
    available_count INT UNSIGNED NOT NULL DEFAULT 0,
    borrow_count INT UNSIGNED NOT NULL DEFAULT 0,
    status ENUM('available', 'offline') NOT NULL DEFAULT 'available',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uk_books_isbn (isbn),
    KEY idx_books_title (title),
    KEY idx_books_author (author),
    KEY idx_books_category_status (category_id, status),
    CONSTRAINT fk_books_category
        FOREIGN KEY (category_id) REFERENCES categories(id)
        ON UPDATE CASCADE ON DELETE SET NULL
) ENGINE=InnoDB;

CREATE TABLE borrow_records (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id BIGINT UNSIGNED NOT NULL,
    book_id BIGINT UNSIGNED NOT NULL,
    request_time DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    approve_time DATETIME NULL,
    borrow_time DATETIME NULL,
    due_time DATETIME NULL,
    return_time DATETIME NULL,
    status ENUM(
        'pending',
        'borrowed',
        'returned',
        'rejected',
        'return_pending',
        'renew_pending'
    ) NOT NULL DEFAULT 'pending',
    renew_count TINYINT UNSIGNED NOT NULL DEFAULT 0,
    reject_reason VARCHAR(255) NULL,
    operator_id BIGINT UNSIGNED NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_borrow_user_status (user_id, status),
    KEY idx_borrow_book_status (book_id, status),
    KEY idx_borrow_due_time (due_time),
    CONSTRAINT fk_borrow_user
        FOREIGN KEY (user_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_borrow_book
        FOREIGN KEY (book_id) REFERENCES books(id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_borrow_operator
        FOREIGN KEY (operator_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE SET NULL
) ENGINE=InnoDB;

CREATE TABLE community_posts (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id BIGINT UNSIGNED NOT NULL,
    book_id BIGINT UNSIGNED NOT NULL,
    title VARCHAR(120) NOT NULL,
    content TEXT NOT NULL,
    rating TINYINT UNSIGNED NOT NULL DEFAULT 5,
    like_count INT UNSIGNED NOT NULL DEFAULT 0,
    status ENUM('published', 'hidden') NOT NULL DEFAULT 'published',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_posts_book_status (book_id, status),
    KEY idx_posts_user_created (user_id, created_at),
    CONSTRAINT fk_posts_user
        FOREIGN KEY (user_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE CASCADE,
    CONSTRAINT fk_posts_book
        FOREIGN KEY (book_id) REFERENCES books(id)
        ON UPDATE CASCADE ON DELETE CASCADE
) ENGINE=InnoDB;

CREATE TABLE post_likes (
    post_id BIGINT UNSIGNED NOT NULL,
    user_id BIGINT UNSIGNED NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (post_id, user_id),
    CONSTRAINT fk_likes_post
        FOREIGN KEY (post_id) REFERENCES community_posts(id)
        ON UPDATE CASCADE ON DELETE CASCADE,
    CONSTRAINT fk_likes_user
        FOREIGN KEY (user_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE CASCADE
) ENGINE=InnoDB;

CREATE TABLE notifications (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id BIGINT UNSIGNED NOT NULL,
    type VARCHAR(40) NOT NULL,
    title VARCHAR(120) NOT NULL,
    content VARCHAR(500) NOT NULL,
    related_id BIGINT UNSIGNED NULL,
    is_read TINYINT(1) NOT NULL DEFAULT 0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_notifications_user_read (user_id, is_read, created_at),
    CONSTRAINT fk_notifications_user
        FOREIGN KEY (user_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE CASCADE
) ENGINE=InnoDB;

INSERT INTO users
(account, password_hash, password_salt, name, class_name, email, phone, role, status, credit_score)
VALUES
('admin',
 '73e1130bc2dc4eb5b8734676a1a6000ae00ed9aad7f1423ea3273be39cbfcf0e',
 'librai_admin_salt_2026',
 '系统管理员', NULL, 'admin@librai.local', NULL, 'admin', 'active', 100),
('reader',
 '2dc72ef32ca847511296d06b006d389bed3d6524ab60b90942b3ae68e96351ae',
 'librai_reader_salt_2026',
 '测试读者', '软件工程 2301', 'reader@librai.local', '13800000000', 'reader', 'active', 100);

INSERT INTO categories (name, description) VALUES
('编程开发', 'C++、Qt 与通用软件开发'),
('计算机基础', '数据结构、操作系统与计算机基础'),
('数据库', '数据库原理、设计与工程实践'),
('软件工程', '软件过程、架构与项目管理'),
('人工智能', '机器学习与人工智能技术'),
('文学阅读', '现代文学与人文阅读');

INSERT INTO books
(isbn, title, author, publisher, publish_date, category_id, description, cover_path, location, total_count, available_count, borrow_count)
VALUES
('9787300000001', 'Qt Quick 开发实战', '技术编辑组', '电子工业出版社', '2025-03-01', 1,
 '从 QML 声明式界面到 C++ 后端集成，系统介绍 Qt Quick 桌面应用开发。',
 'qrc:/Resource/Covers/cover_qt_quick_start.jpg', 'A区-01-01', 5, 5, 0),
('9787300000002', 'C++ 程序设计', 'Bjarne Stroustrup', '机械工业出版社', '2023-06-01', 1,
 '面向现代 C++ 的程序设计与工程实践参考书。',
 'qrc:/Resource/Covers/cover_cpp_programming.jpg', 'A区-01-02', 5, 5, 0),
('9787300000003', '数据结构', '严蔚敏', '清华大学出版社', '2022-08-01', 2,
 '系统讲解线性表、树、图、查找和排序等经典数据结构。',
 'qrc:/Resource/Covers/cover_data_structure.jpg', 'A区-02-01', 5, 5, 0),
('9787300000004', '数据库系统概论', '王珊', '高等教育出版社', '2023-02-01', 3,
 '关系数据库、SQL、设计理论、事务与数据库安全基础。',
 'qrc:/Resource/Covers/cover_database_system.jpg', 'B区-01-01', 5, 5, 0),
('9787300000005', '操作系统原理', '课程编写组', '清华大学出版社', '2022-09-01', 2,
 '进程、内存、文件系统和设备管理的系统性介绍。',
 'qrc:/Resource/Covers/cover_operating_system.jpg', 'A区-02-02', 5, 5, 0),
('9787300000006', '软件工程导论', '项目编写组', '高等教育出版社', '2024-01-01', 4,
 '软件过程、需求分析、设计、测试与项目管理基础。',
 'qrc:/Resource/Covers/cover_software_engineering.jpg', 'B区-02-01', 5, 5, 0),
('9787300000007', '机器学习基础', '技术编写组', '人民邮电出版社', '2024-05-01', 5,
 '覆盖监督学习、无监督学习、模型评估和常用算法。',
 'qrc:/Resource/Covers/cover_machine_learning.jpg', 'C区-01-01', 5, 5, 0),
('9787300000008', '现代文学选读', '文学教研组', '人民文学出版社', '2021-10-01', 6,
 '精选现代文学作品并提供阅读导引。',
 'qrc:/Resource/Covers/cover_modern_literature.jpg', 'D区-01-01', 5, 5, 0);
