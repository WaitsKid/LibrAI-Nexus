-- 扩展读者状态、黑名单和最近登录信息。可重复执行。

USE librai_nexus;

-- 扩展账号状态，保留原有 active / disabled 数据。
ALTER TABLE users
    MODIFY COLUMN status ENUM('active', 'disabled', 'blacklisted')
    NOT NULL DEFAULT 'active';

SET @has_blacklist_reason = (
    SELECT COUNT(*) FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'users' AND COLUMN_NAME = 'blacklist_reason'
);
SET @sql = IF(@has_blacklist_reason = 0,
              'ALTER TABLE users ADD COLUMN blacklist_reason VARCHAR(255) NULL AFTER credit_score',
              'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @has_blacklisted_at = (
    SELECT COUNT(*) FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'users' AND COLUMN_NAME = 'blacklisted_at'
);
SET @sql = IF(@has_blacklisted_at = 0,
              'ALTER TABLE users ADD COLUMN blacklisted_at DATETIME NULL AFTER blacklist_reason',
              'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @has_last_login_at = (
    SELECT COUNT(*) FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'users' AND COLUMN_NAME = 'last_login_at'
);
SET @sql = IF(@has_last_login_at = 0,
              'ALTER TABLE users ADD COLUMN last_login_at DATETIME NULL AFTER blacklisted_at',
              'SELECT 1');
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;
