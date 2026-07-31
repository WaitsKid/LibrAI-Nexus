-- 增加图书软删除字段和索引，供管理员图书管理使用。可重复执行。

USE librai_nexus;

SET @has_is_deleted = (
    SELECT COUNT(*)
    FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE()
      AND TABLE_NAME = 'books'
      AND COLUMN_NAME = 'is_deleted'
);
SET @add_is_deleted_sql = IF(
    @has_is_deleted = 0,
    'ALTER TABLE books ADD COLUMN is_deleted TINYINT(1) NOT NULL DEFAULT 0 AFTER status',
    'SELECT 1'
);
PREPARE add_is_deleted_stmt FROM @add_is_deleted_sql;
EXECUTE add_is_deleted_stmt;
DEALLOCATE PREPARE add_is_deleted_stmt;

SET @has_deleted_index = (
    SELECT COUNT(*)
    FROM information_schema.STATISTICS
    WHERE TABLE_SCHEMA = DATABASE()
      AND TABLE_NAME = 'books'
      AND INDEX_NAME = 'idx_books_deleted_status'
);
SET @add_deleted_index_sql = IF(
    @has_deleted_index = 0,
    'ALTER TABLE books ADD INDEX idx_books_deleted_status (is_deleted, status)',
    'SELECT 1'
);
PREPARE add_deleted_index_stmt FROM @add_deleted_index_sql;
EXECUTE add_deleted_index_stmt;
DEALLOCATE PREPARE add_deleted_index_stmt;

UPDATE books
SET cover_path = REPLACE(cover_path, 'qrc:/Resources/', 'qrc:/Resource/')
WHERE cover_path LIKE 'qrc:/Resources/%';
