# 数据库初始化

项目使用 MySQL 8.x。第一次运行时，先执行 `schema.sql` 创建基础表和演示数据，再按文件名编号依次执行 `migrations/` 中的脚本。

```text
schema.sql
migrations/001_cover_resource_paths.sql
migrations/002_admin_catalog.sql
migrations/003_reader_management.sql
migrations/004_community_notifications.sql
migrations/005_personal_library.sql
migrations/006_reservations_and_borrow_rules.sql
migrations/007_cart_orders_membership.sql
```

这些迁移脚本主要为已有数据库补充字段和业务表，均按可重复执行的方式编写。数据库连接信息放在 `Config/database.json`，该文件只保留在本地，不提交到仓库。
