from __future__ import annotations

import json
from dataclasses import dataclass
from datetime import date, datetime
from decimal import Decimal
from typing import Any, Callable

from database import database_connection


@dataclass(frozen=True)
class UserContext:
    user_id: int
    account: str
    name: str
    role: str

    @property
    def is_admin(self) -> bool:
        return self.role.lower() == "admin"


TOOL_SCHEMAS = [
    {
        "type": "function",
        "function": {
            "name": "search_books",
            "description": "按书名、作者、ISBN 或分类检索馆藏图书，适合推荐和查找图书。",
            "parameters": {
                "type": "object",
                "properties": {
                    "keyword": {"type": "string", "description": "检索关键词，可留空"},
                    "only_available": {"type": "boolean", "description": "是否只返回当前有库存的图书"},
                    "limit": {"type": "integer", "minimum": 1, "maximum": 10},
                },
            },
        },
    },
    {
        "type": "function",
        "function": {
            "name": "get_book_detail",
            "description": "读取一本图书的详细信息。",
            "parameters": {
                "type": "object",
                "properties": {"book_id": {"type": "integer", "minimum": 1}},
                "required": ["book_id"],
            },
        },
    },
    {
        "type": "function",
        "function": {
            "name": "get_borrow_rules",
            "description": "读取平台当前借阅、续借、信用分和预约规则。",
            "parameters": {"type": "object", "properties": {}},
        },
    },
    {
        "type": "function",
        "function": {
            "name": "get_user_profile",
            "description": "读取当前登录用户的账号、信用分和会员等级。",
            "parameters": {"type": "object", "properties": {}},
        },
    },
    {
        "type": "function",
        "function": {
            "name": "get_user_borrows",
            "description": "查询当前登录读者的借阅申请、在借图书、到期时间和历史状态。",
            "parameters": {"type": "object", "properties": {}},
        },
    },
    {
        "type": "function",
        "function": {
            "name": "get_user_reservations",
            "description": "查询当前登录读者的图书预约和到书通知。",
            "parameters": {"type": "object", "properties": {}},
        },
    },
    {
        "type": "function",
        "function": {
            "name": "get_user_cart",
            "description": "查询当前登录读者购物车中的图书和会员折扣金额。",
            "parameters": {"type": "object", "properties": {}},
        },
    },
    {
        "type": "function",
        "function": {
            "name": "get_user_orders",
            "description": "查询当前登录读者最近的图书订单。",
            "parameters": {"type": "object", "properties": {}},
        },
    },
    {
        "type": "function",
        "function": {
            "name": "add_book_to_cart",
            "description": "仅当用户明确要求时，把指定图书加入当前读者的购物车。",
            "parameters": {
                "type": "object",
                "properties": {"book_id": {"type": "integer", "minimum": 1}},
                "required": ["book_id"],
            },
        },
    },
    {
        "type": "function",
        "function": {
            "name": "request_borrow",
            "description": "仅当用户明确要求时，为当前读者提交指定图书的借阅申请。",
            "parameters": {
                "type": "object",
                "properties": {"book_id": {"type": "integer", "minimum": 1}},
                "required": ["book_id"],
            },
        },
    },
    {
        "type": "function",
        "function": {
            "name": "reserve_book",
            "description": "仅当用户明确要求且图书无库存时，为当前读者提交预约。",
            "parameters": {
                "type": "object",
                "properties": {"book_id": {"type": "integer", "minimum": 1}},
                "required": ["book_id"],
            },
        },
    },
    {
        "type": "function",
        "function": {
            "name": "get_platform_overview",
            "description": "管理员工具：读取馆藏、读者、待审核借阅、预约和订单概览。",
            "parameters": {"type": "object", "properties": {}},
        },
    },
]


def _json_value(value: Any) -> Any:
    if isinstance(value, (datetime, date)):
        return value.strftime("%Y-%m-%d %H:%M:%S") if isinstance(value, datetime) else value.isoformat()
    if isinstance(value, Decimal):
        return float(value)
    return value


def _normalize_rows(rows: list[dict[str, Any]]) -> list[dict[str, Any]]:
    return [{key: _json_value(value) for key, value in row.items()} for row in rows]


def _require_reader(context: UserContext) -> None:
    if context.user_id <= 0 or context.is_admin:
        raise ValueError("该操作仅允许已登录读者使用。")


def _search_books(arguments: dict[str, Any], _: UserContext) -> dict[str, Any]:
    keyword = str(arguments.get("keyword", "")).strip()
    only_available = bool(arguments.get("only_available", False))
    limit = max(1, min(10, int(arguments.get("limit", 6))))
    conditions = ["b.is_deleted = 0", "b.status = 'available'"]
    values: list[Any] = []
    if keyword:
        conditions.append("(b.title LIKE %s OR b.author LIKE %s OR b.isbn LIKE %s OR c.name LIKE %s)")
        pattern = f"%{keyword}%"
        values.extend([pattern, pattern, pattern, pattern])
    if only_available:
        conditions.append("b.available_count > 0")
    values.append(limit)

    statement = f"""
        SELECT b.id AS book_id, b.title, b.author, b.isbn,
               COALESCE(c.name, '未分类') AS category,
               b.available_count, b.total_count, b.location,
               COALESCE(b.sale_price, 0) AS sale_price,
               COALESCE(b.sale_enabled, 0) AS sale_enabled,
               b.description
        FROM books b
        LEFT JOIN categories c ON c.id = b.category_id
        WHERE {' AND '.join(conditions)}
        ORDER BY b.available_count DESC, b.borrow_count DESC, b.id DESC
        LIMIT %s
    """
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(statement, values)
        rows = _normalize_rows(cursor.fetchall())
    return {"count": len(rows), "books": rows}


def _get_book_detail(arguments: dict[str, Any], _: UserContext) -> dict[str, Any]:
    book_id = int(arguments.get("book_id", 0))
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            """
            SELECT b.id AS book_id, b.title, b.author, b.isbn, b.publisher,
                   b.publish_date, b.description, b.location,
                   b.total_count, b.available_count, b.borrow_count,
                   COALESCE(c.name, '未分类') AS category,
                   COALESCE(b.sale_price, 0) AS sale_price,
                   COALESCE(b.sale_enabled, 0) AS sale_enabled
            FROM books b
            LEFT JOIN categories c ON c.id = b.category_id
            WHERE b.id = %s AND b.is_deleted = 0
            """,
            (book_id,),
        )
        row = cursor.fetchone()
    if not row:
        raise ValueError("没有找到这本图书。")
    return {key: _json_value(value) for key, value in row.items()}


def _get_borrow_rules(_: dict[str, Any], __: UserContext) -> dict[str, Any]:
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            """
            SELECT max_active_borrows, borrow_days, renew_days, max_renewals,
                   pickup_days, min_credit_score, updated_at
            FROM borrow_rules WHERE id = 1
            """
        )
        row = cursor.fetchone()
    if not row:
        return {
            "max_active_borrows": 5,
            "borrow_days": 30,
            "renew_days": 15,
            "max_renewals": 1,
            "pickup_days": 2,
            "min_credit_score": 60,
        }
    return {key: _json_value(value) for key, value in row.items()}


def _get_user_profile(_: dict[str, Any], context: UserContext) -> dict[str, Any]:
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            """
            SELECT id, account, name, role, status, credit_score,
                   COALESCE(member_level, 'normal') AS member_level,
                   class_name, email, phone, created_at
            FROM users WHERE id = %s
            """,
            (context.user_id,),
        )
        row = cursor.fetchone()
    if not row:
        raise ValueError("当前账号不存在或已经被删除。")
    return {key: _json_value(value) for key, value in row.items()}


def _get_user_borrows(_: dict[str, Any], context: UserContext) -> dict[str, Any]:
    _require_reader(context)
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            """
            SELECT br.id AS record_id, b.id AS book_id, b.title, b.author,
                   br.status, br.request_time, br.borrow_time, br.due_time,
                   br.return_time, br.renew_count, br.reject_reason,
                   CASE WHEN br.due_time IS NOT NULL AND br.due_time < NOW()
                             AND br.status IN ('borrowed','return_pending','renew_pending')
                        THEN 1 ELSE 0 END AS overdue
            FROM borrow_records br
            JOIN books b ON b.id = br.book_id
            WHERE br.user_id = %s
            ORDER BY br.created_at DESC
            LIMIT 20
            """,
            (context.user_id,),
        )
        rows = _normalize_rows(cursor.fetchall())
    return {"count": len(rows), "records": rows}


def _get_user_reservations(_: dict[str, Any], context: UserContext) -> dict[str, Any]:
    _require_reader(context)
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            """
            SELECT r.id AS reservation_id, b.id AS book_id, b.title, b.author,
                   r.status, r.created_at, r.notified_at, r.expires_at,
                   r.cancel_reason
            FROM book_reservations r
            JOIN books b ON b.id = r.book_id
            WHERE r.user_id = %s
            ORDER BY r.created_at DESC
            LIMIT 20
            """,
            (context.user_id,),
        )
        rows = _normalize_rows(cursor.fetchall())
    return {"count": len(rows), "reservations": rows}


def _get_user_cart(_: dict[str, Any], context: UserContext) -> dict[str, Any]:
    _require_reader(context)
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute("SELECT COALESCE(member_level, 'normal') AS member_level FROM users WHERE id = %s", (context.user_id,))
        member = cursor.fetchone() or {"member_level": "normal"}
        discount_rate = 0.9 if member["member_level"] == "vip" else 1.0
        cursor.execute(
            """
            SELECT c.id AS cart_id, b.id AS book_id, b.title, b.author,
                   c.quantity, b.sale_price,
                   ROUND(c.quantity * b.sale_price, 2) AS subtotal
            FROM shopping_cart c
            JOIN books b ON b.id = c.book_id
            WHERE c.user_id = %s
            ORDER BY c.updated_at DESC
            """,
            (context.user_id,),
        )
        rows = _normalize_rows(cursor.fetchall())
    original = round(sum(float(item["subtotal"]) for item in rows), 2)
    return {
        "member_level": member["member_level"],
        "discount_rate": discount_rate,
        "original_total": original,
        "pay_total": round(original * discount_rate, 2),
        "items": rows,
    }


def _get_user_orders(_: dict[str, Any], context: UserContext) -> dict[str, Any]:
    _require_reader(context)
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            """
            SELECT id AS order_id, order_no, original_amount, discount_amount,
                   pay_amount, status, created_at, pay_time, completed_at, cancelled_at
            FROM book_orders
            WHERE user_id = %s
            ORDER BY created_at DESC
            LIMIT 15
            """,
            (context.user_id,),
        )
        rows = _normalize_rows(cursor.fetchall())
    return {"count": len(rows), "orders": rows}


def _add_book_to_cart(arguments: dict[str, Any], context: UserContext) -> dict[str, Any]:
    _require_reader(context)
    book_id = int(arguments.get("book_id", 0))
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            "SELECT title, sale_enabled, status, is_deleted FROM books WHERE id = %s FOR UPDATE",
            (book_id,),
        )
        book = cursor.fetchone()
        if not book or book["is_deleted"] or book["status"] != "available":
            raise ValueError("该图书当前不可购买。")
        if not book["sale_enabled"]:
            raise ValueError("该图书暂未开放购买。")
        cursor.execute(
            """
            INSERT INTO shopping_cart(user_id, book_id, quantity)
            VALUES(%s, %s, 1)
            ON DUPLICATE KEY UPDATE quantity = LEAST(quantity + 1, 99), updated_at = NOW()
            """,
            (context.user_id, book_id),
        )
        connection.commit()
    return {"success": True, "message": f"《{book['title']}》已加入购物车。", "book_id": book_id}


def _request_borrow(arguments: dict[str, Any], context: UserContext) -> dict[str, Any]:
    _require_reader(context)
    book_id = int(arguments.get("book_id", 0))
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute("SELECT status, credit_score FROM users WHERE id = %s FOR UPDATE", (context.user_id,))
        user = cursor.fetchone()
        if not user or user["status"] != "active":
            raise ValueError("当前账号状态不允许提交借阅申请。")
        cursor.execute("SELECT max_active_borrows, min_credit_score FROM borrow_rules WHERE id = 1")
        rules = cursor.fetchone() or {"max_active_borrows": 5, "min_credit_score": 60}
        if int(user["credit_score"]) < int(rules["min_credit_score"]):
            raise ValueError("当前信用分低于借阅要求。")
        cursor.execute(
            """
            SELECT COUNT(*) AS count FROM borrow_records
            WHERE user_id = %s AND status IN ('pending','borrowed','return_pending','renew_pending')
            """,
            (context.user_id,),
        )
        if int(cursor.fetchone()["count"]) >= int(rules["max_active_borrows"]):
            raise ValueError("当前借阅或待审核数量已经达到上限。")
        cursor.execute(
            "SELECT title, available_count, status, is_deleted FROM books WHERE id = %s FOR UPDATE",
            (book_id,),
        )
        book = cursor.fetchone()
        if not book or book["is_deleted"] or book["status"] != "available":
            raise ValueError("该图书当前不可借阅。")
        if int(book["available_count"]) <= 0:
            raise ValueError("该图书暂无库存，可以改为提交预约。")
        cursor.execute(
            """
            SELECT COUNT(*) AS count FROM borrow_records
            WHERE user_id = %s AND book_id = %s
              AND status IN ('pending','borrowed','return_pending','renew_pending')
            """,
            (context.user_id, book_id),
        )
        if int(cursor.fetchone()["count"]) > 0:
            raise ValueError("你已经有这本图书的有效借阅记录。")
        cursor.execute(
            "INSERT INTO borrow_records(user_id, book_id, status) VALUES(%s, %s, 'pending')",
            (context.user_id, book_id),
        )
        record_id = cursor.lastrowid
        connection.commit()
    return {
        "success": True,
        "message": f"《{book['title']}》借阅申请已提交，等待管理员审核。",
        "record_id": record_id,
    }


def _reserve_book(arguments: dict[str, Any], context: UserContext) -> dict[str, Any]:
    _require_reader(context)
    book_id = int(arguments.get("book_id", 0))
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            "SELECT title, available_count, status, is_deleted FROM books WHERE id = %s FOR UPDATE",
            (book_id,),
        )
        book = cursor.fetchone()
        if not book or book["is_deleted"] or book["status"] != "available":
            raise ValueError("该图书当前不可预约。")
        if int(book["available_count"]) > 0:
            raise ValueError("该图书当前有库存，直接提交借阅申请即可。")
        cursor.execute(
            """
            SELECT COUNT(*) AS count FROM book_reservations
            WHERE user_id = %s AND book_id = %s AND status IN ('waiting','notified')
            """,
            (context.user_id, book_id),
        )
        if int(cursor.fetchone()["count"]) > 0:
            raise ValueError("你已经预约了这本图书。")
        cursor.execute(
            "INSERT INTO book_reservations(user_id, book_id, status) VALUES(%s, %s, 'waiting')",
            (context.user_id, book_id),
        )
        reservation_id = cursor.lastrowid
        connection.commit()
    return {
        "success": True,
        "message": f"《{book['title']}》预约已提交。",
        "reservation_id": reservation_id,
    }


def _get_platform_overview(_: dict[str, Any], context: UserContext) -> dict[str, Any]:
    if not context.is_admin:
        raise ValueError("该工具仅允许管理员使用。")
    with database_connection() as connection, connection.cursor() as cursor:
        cursor.execute(
            """
            SELECT
              (SELECT COUNT(*) FROM books WHERE is_deleted = 0) AS book_types,
              (SELECT COALESCE(SUM(total_count), 0) FROM books WHERE is_deleted = 0) AS total_copies,
              (SELECT COUNT(*) FROM users WHERE role = 'reader') AS readers,
              (SELECT COUNT(*) FROM users WHERE role = 'reader' AND member_level = 'vip') AS vip_readers,
              (SELECT COUNT(*) FROM borrow_records WHERE status = 'pending') AS pending_borrows,
              (SELECT COUNT(*) FROM book_reservations WHERE status = 'waiting') AS waiting_reservations,
              (SELECT COUNT(*) FROM book_orders WHERE status = 'pending') AS pending_orders
            """
        )
        row = cursor.fetchone() or {}
    return {key: _json_value(value) for key, value in row.items()}


_TOOL_HANDLERS: dict[str, Callable[[dict[str, Any], UserContext], dict[str, Any]]] = {
    "search_books": _search_books,
    "get_book_detail": _get_book_detail,
    "get_borrow_rules": _get_borrow_rules,
    "get_user_profile": _get_user_profile,
    "get_user_borrows": _get_user_borrows,
    "get_user_reservations": _get_user_reservations,
    "get_user_cart": _get_user_cart,
    "get_user_orders": _get_user_orders,
    "add_book_to_cart": _add_book_to_cart,
    "request_borrow": _request_borrow,
    "reserve_book": _reserve_book,
    "get_platform_overview": _get_platform_overview,
}


def execute_tool(name: str, arguments_json: str, context: UserContext) -> dict[str, Any]:
    handler = _TOOL_HANDLERS.get(name)
    if handler is None:
        return {"success": False, "error": f"未知工具：{name}"}
    try:
        arguments = json.loads(arguments_json or "{}")
        if not isinstance(arguments, dict):
            raise ValueError("工具参数必须是 JSON 对象。")
        result = handler(arguments, context)
        return {"success": True, "data": result}
    except Exception as error:
        return {"success": False, "error": str(error)}


def summarize_tool_result(name: str, result: dict[str, Any]) -> str:
    if not result.get("success"):
        return f"执行失败：{result.get('error', '未知错误')}"
    data = result.get("data", {})
    if isinstance(data, dict) and data.get("message"):
        return str(data["message"])
    if name == "search_books":
        return f"检索完成，找到 {data.get('count', 0)} 本匹配图书。"
    if name == "get_user_borrows":
        return f"已读取 {data.get('count', 0)} 条借阅记录。"
    if name == "get_user_reservations":
        return f"已读取 {data.get('count', 0)} 条预约记录。"
    if name == "get_user_orders":
        return f"已读取 {data.get('count', 0)} 个订单。"
    if name == "get_user_cart":
        return f"购物车读取完成，应付金额 ¥{float(data.get('pay_total', 0)):.2f}。"
    return "项目数据读取完成。"
