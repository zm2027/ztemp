from flask import Blueprint, request, jsonify
import time
import os
from werkzeug.utils import secure_filename

courses_bp = Blueprint("courses", __name__)

UPLOAD_VIDEOS = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "uploads", "videos")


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
    """返回 Y/M/D 格式日期"""
    return time.strftime("%Y/%m/%d")


@courses_bp.route("/courses", methods=["GET"])
def list_courses():
    """
    课程列表
    参数: ?class=xxx&tag=xxx&teacher=xxx&keyword=xxx
    返回: {success, message, data: [...]}
    """
    class_ = request.args.get("class")
    tag = request.args.get("tag")
    teacher = request.args.get("teacher")
    keyword = request.args.get("keyword")

    query = "SELECT * FROM courses WHERE 1=1"
    params = []
    if class_:
        query += " AND class = ?"; params.append(class_)
    if tag:
        query += " AND course LIKE ?"; params.append(f"%{tag}%")
    if teacher:
        query += " AND teacher LIKE ?"; params.append(f"%{teacher}%")
    if keyword:
        query += " AND file_path LIKE ?"; params.append(f"%{keyword}%")
    query += " ORDER BY time DESC, id DESC"

    conn = get_db()
    rows = conn.execute(query, params).fetchall()
    conn.close()
    return jsonify({
        "success": True,
        "message": "获取成功",
        "data": [dict(r) for r in rows],
    }), 200


@courses_bp.route("/courses/upload", methods=["POST"])
def upload_course():
    """
    上传课程视频
    请求体: multipart/form-data (course, teacher, class, file)
    返回: {success, message, file_id?}
    """
    course = request.form.get("course", "").strip()
    teacher = request.form.get("teacher", "").strip()
    class_auto = request.form.get("class", "").strip()
    file = request.files.get("file")

    if not all([course, teacher, class_auto, file]):
        return jsonify({"success": False, "message": "缺少必填字段或文件"}), 400

    # 校验文件大小（≤ 500MB）
    file.seek(0, os.SEEK_END)
    size = file.tell()
    file.seek(0)
    if size > 500 * 1024 * 1024:
        return jsonify({"success": False, "message": "文件大小超过 500MB 限制"}), 400

    os.makedirs(UPLOAD_VIDEOS, exist_ok=True)
    fname = secure_filename(file.filename)
    unique_name = f"{int(time.time())}_{fname}"
    save_path = os.path.join(UPLOAD_VIDEOS, unique_name)
    file.save(save_path)

    conn = get_db()
    conn.execute(
        "INSERT INTO courses (course, teacher, time, file_path, class) VALUES (?, ?, ?, ?, ?)",
        (course, teacher, today(), f"uploads/videos/{unique_name}", class_auto),
    )
    conn.commit()
    last_id = conn.execute("SELECT last_insert_rowid()").fetchone()[0]
    conn.close()

    return jsonify({
        "success": True,
        "message": "视频上传成功",
        "file_id": last_id,
    }), 201
