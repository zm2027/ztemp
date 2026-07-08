from flask import Blueprint, request, jsonify
import hashlib
import os
import logging

admin_bp = Blueprint("admin", __name__)


def get_db():
    """获取数据库连接（自动初始化）"""
    from database.init import get_db_path, init_db
    import sqlite3
    db_path = get_db_path()
    init_db()
    conn = sqlite3.connect(db_path)
    conn.row_factory = sqlite3.Row
    return conn


def hash_password(password):
    """哈希密码（SHA-256 + salt）"""
    salt = os.urandom(16).hex()
    hashed = hashlib.sha256((salt + password).encode()).hexdigest()
    return f"{salt}${hashed}"


@admin_bp.route("/admin/students", methods=["GET"])
def list_students():
    """
    学生列表
    参数: ?class=xxx
    """
    class_ = request.args.get("class")
    if not class_:
        return jsonify({"success": False, "message": "缺少班级号"}), 400

    conn = get_db()
    rows = conn.execute(
        "SELECT user_id, username, class, role FROM users "
        "WHERE class = ? AND role = 'student'", (class_,)
    ).fetchall()
    conn.close()
    return jsonify({
        "success": True,
        "message": "获取成功",
        "data": [dict(r) for r in rows],
    }), 200


@admin_bp.route("/admin/student/reset-pwd", methods=["POST"])
def reset_student_pwd():
    """
    重置学生密码（初始密码 123456）
    请求体: {user_id}
    """
    data = request.get_json(silent=True)
    if not data or "user_id" not in data:
        return jsonify({"success": False, "message": "缺少 user_id"}), 400

    conn = get_db()
    row = conn.execute(
        "SELECT username FROM users WHERE user_id = ? AND role = 'student'",
        (data["user_id"],),
    ).fetchone()
    if not row:
        conn.close()
        return jsonify({"success": False, "message": "学生不存在"}), 404

    hashed = hash_password("123456")
    conn.execute(
        "UPDATE users SET keyword = ?, fail_count = 0, lock_until = NULL WHERE user_id = ?",
        (hashed, data["user_id"]),
    )
    conn.commit()
    conn.close()
    logging.info(f"[管理] 重置密码 user_id={data['user_id']}")

    return jsonify({"success": True, "message": "密码已重置为 123456"}), 200


@admin_bp.route("/admin/student/delete", methods=["POST"])
def delete_student():
    """
    删除学生（含关联数据）
    请求体: {user_id, operator_id}
    """
    data = request.get_json(silent=True)
    if not data or "user_id" not in data or "operator_id" not in data:
        return jsonify({"success": False, "message": "缺少参数"}), 400

    user_id = data["user_id"]
    operator_id = data["operator_id"]

    # 不能删除自己
    if user_id == operator_id:
        return jsonify({"success": False, "message": "不能删除自己"}), 403

    conn = get_db()
    target = conn.execute(
        "SELECT username, class FROM users WHERE user_id = ? AND role = 'student'",
        (user_id,),
    ).fetchone()
    if not target:
        conn.close()
        return jsonify({"success": False, "message": "学生不存在"}), 404

    username = target["username"]
    cls = target["class"]
    conn.execute("DELETE FROM resources WHERE uploader = ? AND class = ?", (username, cls))
    conn.execute("DELETE FROM questions WHERE uploader = ? AND class = ?", (username, cls))
    conn.execute("DELETE FROM users WHERE user_id = ?", (user_id,))
    conn.commit()
    conn.close()
    logging.info(f"[管理] 删除学生 user_id={user_id} username={username}")

    return jsonify({"success": True, "message": "学生已删除"}), 200
