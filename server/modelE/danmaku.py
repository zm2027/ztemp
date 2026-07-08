from flask import Blueprint, request, jsonify
import datetime as dt

danmaku_bp = Blueprint("danmaku", __name__)

DANMAKU_INTERVAL_S = 2
DANMAKU_INIT_LIMIT = 200


def get_db():
    """获取数据库连接（自动初始化）"""
    from database.init import get_db_path, init_db
    import sqlite3
    db_path = get_db_path()
    init_db()
    conn = sqlite3.connect(db_path)
    conn.row_factory = sqlite3.Row
    return conn


@danmaku_bp.route("/danmaku/init", methods=["GET"])
def danmaku_init():
    """
    弹幕初始化
    参数: ?video_id=xxx
    返回: {success, message, data: [...]}
    """
    video_id = request.args.get("video_id")
    if not video_id:
        return jsonify({"success": False, "message": "缺少 video_id"}), 400

    conn = get_db()
    rows = conn.execute(
        "SELECT id, sender, content, play_time FROM danmaku "
        "WHERE video_id = ? ORDER BY id ASC LIMIT ?",
        (video_id, DANMAKU_INIT_LIMIT),
    ).fetchall()
    conn.close()
    return jsonify({
        "success": True,
        "message": "获取成功",
        "data": [dict(r) for r in rows],
    }), 200


@danmaku_bp.route("/danmaku/poll", methods=["GET"])
def danmaku_poll():
    """
    弹幕轮询
    参数: ?video_id=xxx&last_id=xxx
    返回: {success, message, data: [...]}
    """
    video_id = request.args.get("video_id")
    last_id = request.args.get("last_id", "0")
    if not video_id:
        return jsonify({"success": False, "message": "缺少 video_id"}), 400

    conn = get_db()
    rows = conn.execute(
        "SELECT id, sender, content, play_time FROM danmaku "
        "WHERE video_id = ? AND id > ? ORDER BY id ASC",
        (video_id, last_id),
    ).fetchall()
    conn.close()
    return jsonify({
        "success": True,
        "message": "获取成功",
        "data": [dict(r) for r in rows],
    }), 200


@danmaku_bp.route("/danmaku/send", methods=["POST"])
def danmaku_send():
    """
    发送弹幕
    请求体: {video_id, content, play_time, sender, class}
    返回: {success, message}
    """
    data = request.get_json(silent=True)
    if not data:
        return jsonify({"success": False, "message": "请求体为空"}), 400

    video_id = int(data.get("video_id", 0))
    content = data.get("content", "").strip()
    play_time = int(data.get("play_time", 0))
    sender = data.get("sender", "anonymous")
    class_ = data.get("class", 0)

    if not video_id or not content:
        return jsonify({"success": False, "message": "缺少必填参数"}), 400

    if len(content) > 50:
        return jsonify({"success": False, "message": "弹幕内容不能超过 50 个字符"}), 400

    # 频率限制：同一用户每 2 秒最多 1 条
    conn = get_db()
    last = conn.execute(
        "SELECT create_time as last_time FROM danmaku "
        "WHERE sender = ? AND video_id = ? ORDER BY id DESC LIMIT 1",
        (sender, video_id),
    ).fetchone()
    if last and last["last_time"]:
        last_dt = dt.datetime.fromisoformat(last["last_time"])
        if (dt.datetime.utcnow() - last_dt).total_seconds() < DANMAKU_INTERVAL_S:
            conn.close()
            return jsonify({"success": False, "message": "发送过于频繁"}), 429

    conn.execute(
        "INSERT INTO danmaku (video_id, sender, content, play_time, class) "
        "VALUES (?, ?, ?, ?, ?)",
        (video_id, sender, content, play_time, class_),
    )
    conn.commit()
    conn.close()

    return jsonify({"success": True, "message": "弹幕发送成功"}), 201
