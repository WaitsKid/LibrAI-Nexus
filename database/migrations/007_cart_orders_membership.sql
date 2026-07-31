-- 增加购物车、订单和会员折扣相关结构。可重复执行。

USE librai_nexus;

SET @has_member_level = (
    SELECT COUNT(*) FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'users' AND COLUMN_NAME = 'member_level'
);
SET @add_member_level_sql = IF(
    @has_member_level = 0,
    "ALTER TABLE users ADD COLUMN member_level ENUM('normal','vip') NOT NULL DEFAULT 'normal' AFTER credit_score",
    'SELECT 1'
);
PREPARE stmt FROM @add_member_level_sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @has_sale_price = (
    SELECT COUNT(*) FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'books' AND COLUMN_NAME = 'sale_price'
);
SET @add_sale_price_sql = IF(
    @has_sale_price = 0,
    'ALTER TABLE books ADD COLUMN sale_price DECIMAL(10,2) NOT NULL DEFAULT 49.00 AFTER borrow_count',
    'SELECT 1'
);
PREPARE stmt FROM @add_sale_price_sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @has_sale_enabled = (
    SELECT COUNT(*) FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'books' AND COLUMN_NAME = 'sale_enabled'
);
SET @add_sale_enabled_sql = IF(
    @has_sale_enabled = 0,
    'ALTER TABLE books ADD COLUMN sale_enabled TINYINT(1) NOT NULL DEFAULT 1 AFTER sale_price',
    'SELECT 1'
);
PREPARE stmt FROM @add_sale_enabled_sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

CREATE TABLE IF NOT EXISTS shopping_cart (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id BIGINT UNSIGNED NOT NULL,
    book_id BIGINT UNSIGNED NOT NULL,
    quantity INT UNSIGNED NOT NULL DEFAULT 1,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uk_cart_user_book (user_id, book_id),
    KEY idx_cart_user_updated (user_id, updated_at),
    CONSTRAINT fk_cart_user FOREIGN KEY (user_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE CASCADE,
    CONSTRAINT fk_cart_book FOREIGN KEY (book_id) REFERENCES books(id)
        ON UPDATE CASCADE ON DELETE CASCADE
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS book_orders (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    order_no VARCHAR(40) NOT NULL,
    user_id BIGINT UNSIGNED NOT NULL,
    original_amount DECIMAL(10,2) NOT NULL DEFAULT 0,
    discount_amount DECIMAL(10,2) NOT NULL DEFAULT 0,
    pay_amount DECIMAL(10,2) NOT NULL DEFAULT 0,
    status ENUM('pending','paid','completed','cancelled') NOT NULL DEFAULT 'pending',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    pay_time DATETIME NULL,
    completed_at DATETIME NULL,
    cancelled_at DATETIME NULL,
    PRIMARY KEY (id),
    UNIQUE KEY uk_book_orders_no (order_no),
    KEY idx_book_orders_user_status (user_id, status, created_at),
    CONSTRAINT fk_book_orders_user FOREIGN KEY (user_id) REFERENCES users(id)
        ON UPDATE CASCADE ON DELETE RESTRICT
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS book_order_items (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    order_id BIGINT UNSIGNED NOT NULL,
    book_id BIGINT UNSIGNED NOT NULL,
    title_snapshot VARCHAR(160) NOT NULL,
    author_snapshot VARCHAR(120) NULL,
    cover_snapshot VARCHAR(512) NULL,
    unit_price DECIMAL(10,2) NOT NULL,
    quantity INT UNSIGNED NOT NULL DEFAULT 1,
    subtotal DECIMAL(10,2) NOT NULL,
    PRIMARY KEY (id),
    KEY idx_order_items_order (order_id),
    CONSTRAINT fk_order_items_order FOREIGN KEY (order_id) REFERENCES book_orders(id)
        ON UPDATE CASCADE ON DELETE CASCADE,
    CONSTRAINT fk_order_items_book FOREIGN KEY (book_id) REFERENCES books(id)
        ON UPDATE CASCADE ON DELETE RESTRICT
) ENGINE=InnoDB;

UPDATE books SET sale_price = CASE id
    WHEN 1 THEN 68.00
    WHEN 2 THEN 79.00
    WHEN 3 THEN 52.00
    WHEN 4 THEN 59.00
    WHEN 5 THEN 56.00
    WHEN 6 THEN 48.00
    WHEN 7 THEN 72.00
    WHEN 8 THEN 45.00
    ELSE sale_price
END;

UPDATE users SET member_level = 'vip' WHERE account = 'reader';
