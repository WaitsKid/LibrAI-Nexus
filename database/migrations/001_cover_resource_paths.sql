-- 修正旧数据库中的封面资源路径。可重复执行。

USE librai_nexus;

UPDATE books
SET cover_path = REPLACE(cover_path, 'qrc:/Resources/', 'qrc:/Resource/')
WHERE cover_path LIKE 'qrc:/Resources/%';
