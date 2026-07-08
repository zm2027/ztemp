from flask import Blueprint, request, jsonify
import time

questions_bp = Blueprint("questions", __name__)


def get_db():
    """获取数据库连接（自动初始化）"""
    from database.init import get_db_path, init_db
    import sqlite3
    db_path = get_db_path()
    init_db()
    conn = sqlite3.connect(db_path)
    conn.row_factory = sqlite3.Row
    return conn


def today():
    return time.strftime("%Y/%m/%d")


@questions_bp.route("/questions", methods=["GET"])
def list_questions():
    """
    问答列表
    参数: ?class=xxx&course=xxx
    返回: {success, message, data: [...]}
    """
    class_ = request.args.get("class")
    course = request.args.get("course")

    query = "SELECT * FROM questions WHERE 1=1"
    params = []
    if class_:
        query += " AND class = ?"; params.append(class_)
    if course:
        query += " AND course LIKE ?"; params.append(f"%{course}%")
    query += " ORDER BY post_id DESC, id ASC"

    conn = get_db()
    rows = conn.execute(query, params).fetchall()
    conn.close()
    return jsonify({
        "success": True,
        "message": "获取成功",
        "data": [dict(r) for r in rows],
    }), 200


@questions_bp.route("/questions/publish", methods=["POST"])
def publish_question():
    """
    发布问答（新问题或回复）
    请求体: {course, content, parent_id, uploader, class}
    返回: {success, message}
    """
    data = request.get_json(silent=True)
    if not data:
        return jsonify({"success": False, "message": "请求体为空"}), 400

    content = data.get("content", "").strip()
    if not content:
        return jsonify({"success": False, "message": "内容不能为空"}), 400

    uploader = data.get("uploader", "anonymous")
    course = data.get("course", "").strip()
    parent_id = int(data.get("parent_id", 0))
    class_ = data.get("class", 0)

    conn = get_db()
    if parent_id == 0:
        max_row = conn.execute(
            "SELECT MAX(post_id) as mx FROM questions"
        ).fetchone()
        new_post_id = (max_row["mx"] or 0) + 1
    else:
        new_post_id = parent_id

    conn.execute(
        "INSERT INTO questions (uploader, post_id, parent_id, class, time, course, content) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)",
        (uploader, new_post_id, parent_id, class_, today(), course, content),
    )
    conn.commit()
    conn.close()

    return jsonify({"success": True, "message": "发布成功"}), 201
