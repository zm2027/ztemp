from flask import Blueprint, jsonify
import datetime as dt
import logging

cleanup_bp = Blueprint("cleanup", __name__)

DANMAKU_RETENTION_DAYS = 30


def get_db():
    """获取数据库连接（自动初始化）"""
    from database.init import get_db_path, init_db
    import sqlite3
    db_path = get_db_path()
    init_db()
    conn = sqlite3.connect(db_path)
    conn.row_factory = sqlite3.Row
    return conn


@cleanup_bp.route("/danmaku/cleanup", methods=["POST"])
def danmaku_cleanup():
    """
    清理过期弹幕（保留最近 30 天）
    返回: {success, message, deleted_count?}
    """
    cutoff = dt.datetime.utcnow() - dt.timedelta(days=DANMAKU_RETENTION_DAYS)
    conn = get_db()
    cur = conn.execute(
        "DELETE FROM danmaku WHERE create_time < ?", (cutoff.isoformat(),)
    )
    deleted = cur.rowcount
    conn.commit()
    conn.close()
    logging.info(f"[弹幕] 清理过期弹幕 {deleted} 条")

    return jsonify({
        "success": True,
        "message": f"已清理 {deleted} 条过期弹幕",
        "deleted_count": deleted,
    }), 200
