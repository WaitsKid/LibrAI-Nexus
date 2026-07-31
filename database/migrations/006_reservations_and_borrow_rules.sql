-- 增加预约队列和借阅规则配置。可重复执行。

USE librai_nexus;

CREATE TABLE IF NOT EXISTS borrow_rules (
    id TINYINT UNSIGNED NOT NULL DEFAULT 1,
    max_active_borrows TINYINT UNSIGNED NOT NULL DEFAULT 5,
    borrow_days SMALLINT UNSIGNED NOT NULL DEFAULT 30,
    renew_days SMALLINT UNSIGNED NOT NULL DEFAULT 15,
    max_renewals TINYINT UNSIGNED NOT NULL DEFAULT 1,
    pickup_days TINYINT UNSIGNED NOT NULL DEFAULT 2,
    min_credit_score TINYINT UNSIGNED NOT NULL DEFAULT 60,
    updated_by BIGINT UNSIGNED NULL,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    CONSTRAINT fk_borrow_rules_operator
        FOREIGN KEY (updated_by) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE SET NULL
) ENGINE=InnoDB;

INSERT INTO borrow_rules
(id, max_active_borrows, borrow_days, renew_days, max_renewals, pickup_days, min_credit_score)
VALUES (1, 5, 30, 15, 1, 2, 60)
ON DUPLICATE KEY UPDATE id = VALUES(id);

CREATE TABLE IF NOT EXISTS book_reservations (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id BIGINT UNSIGNED NOT NULL,
    book_id BIGINT UNSIGNED NOT NULL,
    status ENUM('waiting','notified','completed','cancelled','expired') NOT NULL DEFAULT 'waiting',
    notified_at DATETIME NULL,
    expires_at DATETIME NULL,
    completed_at DATETIME NULL,
    cancelled_at DATETIME NULL,
    cancel_reason VARCHAR(255) NULL,
    borrow_record_id BIGINT UNSIGNED NULL,
    operator_id BIGINT UNSIGNED NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_reservation_user_status_created (user_id, status, created_at),
    KEY idx_reservation_book_status_created (book_id, status, created_at),
    KEY idx_reservation_expiry (status, expires_at),
    CONSTRAINT fk_reservation_user
        FOREIGN KEY (user_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE CASCADE,
    CONSTRAINT fk_reservation_book
        FOREIGN KEY (book_id) REFERENCES books(id)
        ON UPDATE CASCADE ON DELETE CASCADE,
    CONSTRAINT fk_reservation_borrow_record
        FOREIGN KEY (borrow_record_id) REFERENCES borrow_records(id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    CONSTRAINT fk_reservation_operator
        FOREIGN KEY (operator_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE SET NULL
) ENGINE=InnoDB;
