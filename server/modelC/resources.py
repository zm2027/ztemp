from flask import Blueprint, request, jsonify
import time
import os
from werkzeug.utils import secure_filename

resources_bp = Blueprint("resources", __name__)

UPLOAD_RESOURCES = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "uploads", "resources")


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


@resources_bp.route("/resources", methods=["GET"])
def list_resources():
    """
    资源列表
    参数: ?class=xxx&course=xxx
    返回: {success, message, data: [...]}
    """
    class_ = request.args.get("class")
    course = request.args.get("course")

    query = "SELECT * FROM resources WHERE 1=1"
    params = []
    if class_:
        query += " AND class = ?"; params.append(class_)
    if course:
        query += " AND course LIKE ?"; params.append(f"%{course}%")
    query += " ORDER BY time DESC, id DESC"

    conn = get_db()
    rows = conn.execute(query, params).fetchall()
    conn.close()
    return jsonify({
        "success": True,
        "message": "获取成功",
        "data": [dict(r) for r in rows],
    }), 200


@resources_bp.route("/resources/upload", methods=["POST"])
def upload_resource():
    """
    上传资源文件
    请求体: multipart/form-data (uploader, class, course, file)
    返回: {success, message, resource_id?}
    """
    uploader = request.form.get("uploader", "").strip()
    class_ = request.form.get("class", "").strip()
    course = request.form.get("course", "").strip()
    file = request.files.get("file")

    if not all([uploader, class_, course, file]):
        return jsonify({"success": False, "message": "缺少必填字段或文件"}), 400

    os.makedirs(UPLOAD_RESOURCES, exist_ok=True)
    fname = secure_filename(file.filename)
    unique_name = f"{int(time.time())}_{fname}"
    save_path = os.path.join(UPLOAD_RESOURCES, unique_name)
    file.save(save_path)

    conn = get_db()
    conn.execute(
        "INSERT INTO resources (uploader, file_path, class, time, course) VALUES (?, ?, ?, ?, ?)",
        (uploader, f"uploads/resources/{unique_name}", class_, today(), course),
    )
    conn.commit()
    last_id = conn.execute("SELECT last_insert_rowid()").fetchone()[0]
    conn.close()

    return jsonify({
        "success": True,
        "message": "资源上传成功",
        "resource_id": last_id,
    }), 201
