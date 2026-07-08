from flask import Blueprint, send_from_directory, jsonify
import os

files_bp = Blueprint("files", __name__)

BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UPLOAD_VIDEOS = os.path.join(BASE_DIR, "uploads", "videos")
UPLOAD_RESOURCES = os.path.join(BASE_DIR, "uploads", "resources")


def get_db():
    """获取数据库连接（自动初始化）"""
    from database.init import get_db_path, init_db
    import sqlite3
    db_path = get_db_path()
    init_db()
    conn = sqlite3.connect(db_path)
    conn.row_factory = sqlite3.Row
    return conn


@files_bp.route("/files/<int:file_id>", methods=["GET"])
def serve_file_by_id(file_id):
    """
    按 ID 下载文件（先查视频表，再查资源表）
    返回: 文件流
    """
    conn = get_db()
    row = conn.execute(
        "SELECT file_path FROM courses WHERE id = ?", (file_id,)
    ).fetchone()
    if row:
        file_path = row["file_path"]
        directory = UPLOAD_VIDEOS
    else:
        row = conn.execute(
            "SELECT file_path FROM resources WHERE id = ?", (file_id,)
        ).fetchone()
        if row:
            file_path = row["file_path"]
            directory = UPLOAD_RESOURCES
        else:
            conn.close()
            return jsonify({"success": False, "message": "文件不存在"}), 404

    conn.close()
    name = os.path.basename(file_path.replace("\\", "/"))
    full = os.path.join(directory, name)
    if not os.path.exists(full):
        return jsonify({"success": False, "message": "文件不存在"}), 404
    return send_from_directory(directory, name)


@files_bp.route("/files/<path:filepath>", methods=["GET"])
def serve_file_by_path(filepath):
    """
    按路径下载文件（兼容旧版）
    返回: 文件流
    """
    name = os.path.basename(filepath.replace("\\", "/"))
    if not name:
        return jsonify({"success": False, "message": "文件不存在"}), 404
    if "videos" in filepath:
        directory = UPLOAD_VIDEOS
    elif "resources" in filepath:
        directory = UPLOAD_RESOURCES
    else:
        return jsonify({"success": False, "message": "文件不存在"}), 404
    full = os.path.join(directory, name)
    if not os.path.exists(full):
        return jsonify({"success": False, "message": "文件不存在"}), 404
    return send_from_directory(directory, name)
