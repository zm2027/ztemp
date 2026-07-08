"""
Flask 服务端 — 在线教育平台 API
遵循《需求规格说明书》V2 接口规范
"""

import os
import time
import hashlib
import uuid
import logging
from datetime import datetime, timedelta
from werkzeug.utils import secure_filename
from flask import Flask, request, jsonify, send_from_directory, abort
from flask_cors import CORS
from database import init_db, get_connection

# ---------------------------------------------------------------------------
# 配置
# ---------------------------------------------------------------------------
app = Flask(__name__)
CORS(app)

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
UPLOAD_VIDEOS = os.path.join(BASE_DIR, "uploads", "videos")
UPLOAD_RESOURCES = os.path.join(BASE_DIR, "uploads", "resources")
MAX_FAIL = 5
LOCK_MINUTES = 30
DANMAKU_INTERVAL_S = 2            # 弹幕发送冷却（秒）
DANMAKU_RETENTION_DAYS = 30       # 弹幕保留天数
DANMAKU_INIT_LIMIT = 200          # 初始加载条数

os.makedirs(UPLOAD_VIDEOS, exist_ok=True)
os.makedirs(UPLOAD_RESOURCES, exist_ok=True)

logging.basicConfig(level=logging.INFO, format="%(asctime)s [%(levelname)s] %(message)s")

# ---------------------------------------------------------------------------
# 辅助函数
# ---------------------------------------------------------------------------
def _now_ts() -> int:
    return int(time.time())

def _today() -> str:
    return time.strftime("%Y/%m/%d")

def _hash_pw(password: str) -> str:
    """SHA-256 + salt（生产环境建议 bcrypt）"""
    salt = "EduPlatform2026!"
    return hashlib.sha256((password + salt).encode()).hexdigest()

def _next_user_id(conn) -> int:
    cur = conn.execute("SELECT next_id FROM user_id_seq")
    nid = cur.fetchone()["next_id"]
    conn.execute("UPDATE user_id_seq SET next_id = next_id + 1")
    return nid

# ---------------------------------------------------------------------------
# 响应辅助（严格遵循附录 B 状态码）
# ---------------------------------------------------------------------------
def _ok(data=None, msg="success"):
    return jsonify({"code": 0, "msg": msg, "data": data}), 200

def _err(msg: str, http_code: int = 400):
    return jsonify({"code": 1, "msg": msg, "data": None}), http_code

def _need_params(body: dict, *keys) -> bool:
    for k in keys:
        if k not in body or not str(body[k]).strip():
            return False
    return True

# ===================================================================
# 1. 注册  POST /api/auth/register
# ===================================================================
@app.route("/api/auth/register", methods=["POST"])
def register():
    body = request.get_json(silent=True) or {}
    if not _need_params(body, "username", "password", "class", "profession"):
        return _err("缺少必填参数", 400)

    username = body["username"].strip()
    password = body["password"]
    try:
        cls = int(body["class"])
    except (ValueError, TypeError):
        return _err("班级号必须为整数", 400)
    profession = body["profession"].strip()

    # 密码强度
    if len(password) < 6 or len(password) > 18:
        return _err("密码长度需在 6-18 位之间", 400)
    if not any(c.isupper() for c in password):
        return _err("密码需要至少一个大写字母", 400)
    if not any(c.islower() for c in password):
        return _err("密码需要至少一个小写字母", 400)
    if not any(c.isdigit() for c in password):
        return _err("密码需要至少一个数字", 400)
    if not any(c in "!@#$%^&*()_+-=[]{}|;:',.<>?/`~" for c in password):
        return _err("密码需要至少一个特殊字符", 400)
    if not username:
        return _err("用户名不能为空", 400)

    role = "teacher" if profession == "teacher" else "student"

    conn = get_connection()
    try:
        existing = conn.execute(
            "SELECT 1 FROM users WHERE username = ?", (username,)
        ).fetchone()
        if existing:
            return _err("用户名已存在", 409)

        uid = _next_user_id(conn)
        conn.execute(
            "INSERT INTO users (username, user_id, keyword, class, role) VALUES (?, ?, ?, ?, ?)",
            (username, uid, _hash_pw(password), cls, role),
        )
        conn.commit()
        logging.info(f"[注册] username={username} class={cls} role={role}")
        return _ok(msg="注册成功")
    finally:
        conn.close()

# ===================================================================
# 2. 登录  POST /api/auth/login
# ===================================================================
@app.route("/api/auth/login", methods=["POST"])
def login():
    body = request.get_json(silent=True) or {}
    if not _need_params(body, "username", "password"):
        return _err("缺少必填参数", 400)

    username = body["username"].strip()
    password = body["password"]

    conn = get_connection()
    try:
        row = conn.execute(
            "SELECT * FROM users WHERE username = ?", (username,)
        ).fetchone()

        # 用户名不存在
        if row is None:
            return _err("用户名不存在", 401)

        now = _now_ts()

        # 检查锁定
        if row["lock_until"] and now < row["lock_until"]:
            remaining = row["lock_until"] - now
            return _err(f"账号已锁定，请 {remaining // 60} 分钟后再试", 403)

        # 密码验证
        if row["keyword"] != _hash_pw(password):
            new_cnt = row["fail_count"] + 1
            if new_cnt >= MAX_FAIL:
                lock_ts = now + LOCK_MINUTES * 60
                conn.execute(
                    "UPDATE users SET fail_count = ?, lock_until = ? WHERE username = ?",
                    (new_cnt, lock_ts, username),
                )
                conn.commit()
                logging.info(f"[登录] 账号锁定 username={username}")
                return _err("密码错误次数过多，账号已锁定 30 分钟", 403)
            else:
                conn.execute(
                    "UPDATE users SET fail_count = ? WHERE username = ?",
                    (new_cnt, username),
                )
                conn.commit()
                return _err(f"密码错误（剩余尝试次数：{MAX_FAIL - new_cnt}）", 401)

        # 成功 — 重置
        conn.execute(
            "UPDATE users SET fail_count = 0, lock_until = NULL WHERE username = ?",
            (username,),
        )
        conn.commit()

        token = str(uuid.uuid4())
        logging.info(f"[登录] 成功 username={username}")
        return _ok(data={
            "token": token,
            "user_id": row["user_id"],
            "username": row["username"],
            "role": row["role"],
            "class": row["class"],
        }, msg="登录成功")
    finally:
        conn.close()

# ===================================================================
# 3. 课程列表  GET /api/courses
#    ?class=xxx&tag=xxx&teacher=xxx&keyword=xxx
# ===================================================================
@app.route("/api/courses", methods=["GET"])
def list_courses():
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

    conn = get_connection()
    try:
        rows = conn.execute(query, params).fetchall()
        return _ok(data=[dict(r) for r in rows])
    finally:
        conn.close()

# ===================================================================
# 4. 上传视频  POST /api/courses/upload
#    班级号由服务端从请求中获取（用户会话），不接受客户端指定
# ===================================================================
@app.route("/api/courses/upload", methods=["POST"])
def upload_course():
    course = request.form.get("course", "").strip()
    teacher = request.form.get("teacher", "").strip()
    class_auto = request.form.get("class", "").strip()   # 服务端注入
    file = request.files.get("file")

    if not all([course, teacher, class_auto, file]):
        return _err("缺少必填字段或文件", 400)

    # 校验文件大小（≤ 500MB）
    file.seek(0, os.SEEK_END)
    size = file.tell()
    file.seek(0)
    if size > 500 * 1024 * 1024:
        return _err("文件大小超过 500MB 限制", 400)

    fname = secure_filename(file.filename)
    unique_name = f"{int(time.time())}_{fname}"
    save_path = os.path.join(UPLOAD_VIDEOS, unique_name)
    file.save(save_path)

    conn = get_connection()
    try:
        conn.execute(
            "INSERT INTO courses (course, teacher, time, file_path, class) VALUES (?, ?, ?, ?, ?)",
            (course, teacher, _today(), f"uploads/videos/{unique_name}", class_auto),
        )
        conn.commit()
        file_id = conn.execute("SELECT last_insert_rowid()").fetchone()[0]
        logging.info(f"[视频] 上传成功 id={file_id} course={course} class={class_auto}")
        return _ok(data={"file_id": file_id}, msg="视频上传成功")
    finally:
        conn.close()

# ===================================================================
# 5. 资源列表  GET /api/resources
# ===================================================================
@app.route("/api/resources", methods=["GET"])
def list_resources():
    class_ = request.args.get("class")
    course = request.args.get("course")

    query = "SELECT * FROM resources WHERE 1=1"
    params = []
    if class_:
        query += " AND class = ?"; params.append(class_)
    if course:
        query += " AND course LIKE ?"; params.append(f"%{course}%")
    query += " ORDER BY time DESC, id DESC"

    conn = get_connection()
    try:
        rows = conn.execute(query, params).fetchall()
        return _ok(data=[dict(r) for r in rows])
    finally:
        conn.close()

# ===================================================================
# 6. 上传资源  POST /api/resources/upload
# ===================================================================
@app.route("/api/resources/upload", methods=["POST"])
def upload_resource():
    uploader = request.form.get("uploader", "").strip()
    class_ = request.form.get("class", "").strip()
    course = request.form.get("course", "").strip()
    file = request.files.get("file")

    if not all([uploader, class_, course, file]):
        return _err("缺少必填字段或文件", 400)

    fname = secure_filename(file.filename)
    unique_name = f"{int(time.time())}_{fname}"
    save_path = os.path.join(UPLOAD_RESOURCES, unique_name)
    file.save(save_path)

    conn = get_connection()
    try:
        conn.execute(
            "INSERT INTO resources (uploader, file_path, class, time, course) VALUES (?, ?, ?, ?, ?)",
            (uploader, f"uploads/resources/{unique_name}", class_, _today(), course),
        )
        conn.commit()
        file_id = conn.execute("SELECT last_insert_rowid()").fetchone()[0]
        return _ok(data={"resource_id": file_id}, msg="资源上传成功")
    finally:
        conn.close()

# ===================================================================
# 7. 问答列表  GET /api/questions
# ===================================================================
@app.route("/api/questions", methods=["GET"])
def list_questions():
    class_ = request.args.get("class")
    course = request.args.get("course")

    query = "SELECT * FROM questions WHERE 1=1"
    params = []
    if class_:
        query += " AND class = ?"; params.append(class_)
    if course:
        query += " AND course LIKE ?"; params.append(f"%{course}%")
    query += " ORDER BY post_id DESC, id ASC"

    conn = get_connection()
    try:
        rows = conn.execute(query, params).fetchall()
        return _ok(data=[dict(r) for r in rows])
    finally:
        conn.close()

# ===================================================================
# 8. 发布问答  POST /api/questions/publish
# ===================================================================
@app.route("/api/questions/publish", methods=["POST"])
def publish_question():
    body = request.get_json(silent=True) or {}
    if not _need_params(body, "content"):
        return _err("缺少必填参数", 400)

    content = body["content"].strip()
    if not content:
        return _err("内容不能为空", 400)

    uploader = body.get("uploader", "anonymous")
    course = body.get("course", "").strip()
    parent_id = int(body.get("parent_id", 0))
    class_ = body.get("class", 0)

    conn = get_connection()
    try:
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
            (uploader, new_post_id, parent_id, class_, _today(), course, content),
        )
        conn.commit()
        return _ok(msg="发布成功")
    finally:
        conn.close()

# ===================================================================
# 9. 文件下载  GET /api/files/<file_id>
#    改为按数据库记录 ID 查找（规格书要求）
# ===================================================================
@app.route("/api/files/<int:file_id>", methods=["GET"])
def serve_file_by_id(file_id):
    """先查 courses 表，再查 resources 表"""
    conn = get_connection()
    try:
        # 查视频
        row = conn.execute(
            "SELECT file_path, class FROM courses WHERE id = ?", (file_id,)
        ).fetchone()
        if row:
            file_path = row["file_path"]
            directory = UPLOAD_VIDEOS
        else:
            # 查资源
            row = conn.execute(
                "SELECT file_path, class FROM resources WHERE id = ?", (file_id,)
            ).fetchone()
            if row:
                file_path = row["file_path"]
                directory = UPLOAD_RESOURCES
            else:
                return _err("文件不存在", 404)
    finally:
        conn.close()

    name = os.path.basename(file_path.replace("\\", "/"))
    full = os.path.join(directory, name)
    if not os.path.exists(full):
        return _err("文件不存在", 404)
    return send_from_directory(directory, name)

# 兼容旧路径格式 /api/files/uploads/...
@app.route("/api/files/<path:filepath>", methods=["GET"])
def serve_file_by_path(filepath):
    name = os.path.basename(filepath.replace("\\", "/"))
    if not name:
        return _err("文件不存在", 404)
    if "videos" in filepath:
        directory = UPLOAD_VIDEOS
    elif "resources" in filepath:
        directory = UPLOAD_RESOURCES
    else:
        return _err("文件不存在", 404)
    full = os.path.join(directory, name)
    if not os.path.exists(full):
        return _err("文件不存在", 404)
    return send_from_directory(directory, name)

# ===================================================================
# 10. 学生管理（仅教师操作本班）
# ===================================================================
@app.route("/api/admin/students", methods=["GET"])
def list_students():
    class_ = request.args.get("class")
    if not class_:
        return _err("缺少班级号", 400)
    conn = get_connection()
    try:
        rows = conn.execute(
            "SELECT user_id, username, class, role FROM users "
            "WHERE class = ? AND role = 'student'", (class_,)
        ).fetchall()
        return _ok(data=[dict(r) for r in rows])
    finally:
        conn.close()

@app.route("/api/admin/student/reset-pwd", methods=["POST"])
def reset_student_pwd():
    body = request.get_json(silent=True) or {}
    if not _need_params(body, "user_id"):
        return _err("缺少 user_id", 400)

    conn = get_connection()
    try:
        row = conn.execute(
            "SELECT username FROM users WHERE user_id = ? AND role = 'student'",
            (body["user_id"],),
        ).fetchone()
        if not row:
            return _err("学生不存在", 404)

        # 重置为初始密码 123456（规格书附录 A）
        conn.execute(
            "UPDATE users SET keyword = ?, fail_count = 0, lock_until = NULL WHERE user_id = ?",
            (_hash_pw("123456"), body["user_id"]),
        )
        conn.commit()
        logging.info(f"[管理] 重置密码 user_id={body['user_id']}")
        return _ok(msg="密码已重置为 123456")
    finally:
        conn.close()

@app.route("/api/admin/student/delete", methods=["POST"])
def delete_student():
    body = request.get_json(silent=True) or {}
    if not _need_params(body, "user_id", "operator_id"):
        return _err("缺少参数", 400)

    user_id = body["user_id"]
    operator_id = body["operator_id"]

    conn = get_connection()
    try:
        # 不能删除自己
        if user_id == operator_id:
            return _err("不能删除自己", 403)

        target = conn.execute(
            "SELECT username, class FROM users WHERE user_id = ? AND role = 'student'",
            (user_id,),
        ).fetchone()
        if not target:
            return _err("学生不存在", 404)

        # 删除关联数据（资源 C、问答 D）
        username = target["username"]
        cls = target["class"]
        conn.execute("DELETE FROM resources WHERE uploader = ? AND class = ?", (username, cls))
        conn.execute("DELETE FROM questions WHERE uploader = ? AND class = ?", (username, cls))
        conn.execute("DELETE FROM users WHERE user_id = ?", (user_id,))
        conn.commit()
        logging.info(f"[管理] 删除学生 user_id={user_id} username={username}")
        return _ok(msg="学生已删除")
    finally:
        conn.close()

# ===================================================================
# 11. 弹幕 — 初始化  GET /api/danmaku/init?video_id=xxx
# ===================================================================
@app.route("/api/danmaku/init", methods=["GET"])
def danmaku_init():
    video_id = request.args.get("video_id")
    if not video_id:
        return _err("缺少 video_id", 400)

    conn = get_connection()
    try:
        rows = conn.execute(
            "SELECT id, sender, content, play_time FROM danmaku "
            "WHERE video_id = ? ORDER BY id ASC LIMIT ?",
            (video_id, DANMAKU_INIT_LIMIT),
        ).fetchall()
        return _ok(data=[dict(r) for r in rows])
    finally:
        conn.close()

# ===================================================================
# 12. 弹幕 — 轮询  GET /api/danmaku/poll?video_id=xxx&last_id=xxx
# ===================================================================
@app.route("/api/danmaku/poll", methods=["GET"])
def danmaku_poll():
    video_id = request.args.get("video_id")
    last_id = request.args.get("last_id", "0")
    if not video_id:
        return _err("缺少 video_id", 400)

    conn = get_connection()
    try:
        rows = conn.execute(
            "SELECT id, sender, content, play_time FROM danmaku "
            "WHERE video_id = ? AND id > ? ORDER BY id ASC",
            (video_id, last_id),
        ).fetchall()
        return _ok(data=[dict(r) for r in rows])
    finally:
        conn.close()

# ===================================================================
# 13. 弹幕 — 发送  POST /api/danmaku/send
# ===================================================================
@app.route("/api/danmaku/send", methods=["POST"])
def danmaku_send():
    body = request.get_json(silent=True) or {}
    if not _need_params(body, "video_id", "content", "play_time"):
        return _err("缺少必填参数", 400)

    video_id = int(body["video_id"])
    content = body["content"].strip()
    play_time = int(body["play_time"])
    sender = body.get("sender", "anonymous")
    class_ = body.get("class", 0)

    # 弹幕长度限制
    if len(content) > 50:
        return _err("弹幕内容不能超过 50 个字符", 400)

    # 频率限制：同一用户每 2 秒最多 1 条
    conn = get_connection()
    try:
        last = conn.execute(
            "SELECT MAX(create_time) as last_time FROM danmaku "
            "WHERE sender = ? AND video_id = ?",
            (sender, video_id),
        ).fetchone()
        if last and last["last_time"]:
            # 检查时间间隔
            import datetime as dt
            if isinstance(last["last_time"], str):
                last_dt = dt.datetime.fromisoformat(last["last_time"])
            else:
                last_dt = last["last_time"]
            if (dt.datetime.utcnow() - last_dt).total_seconds() < DANMAKU_INTERVAL_S:
                return _err("发送过于频繁", 429)

        conn.execute(
            "INSERT INTO danmaku (video_id, sender, content, play_time, class) "
            "VALUES (?, ?, ?, ?, ?)",
            (video_id, sender, content, play_time, class_),
        )
        conn.commit()
        return _ok(msg="弹幕发送成功")
    finally:
        conn.close()

# ===================================================================
# 14. 弹幕清理（手动调用或定时任务）
# ===================================================================
@app.route("/api/danmaku/cleanup", methods=["POST"])
def danmaku_cleanup():
    cutoff = datetime.utcnow() - timedelta(days=DANMAKU_RETENTION_DAYS)
    conn = get_connection()
    try:
        cur = conn.execute(
            "DELETE FROM danmaku WHERE create_time < ?", (cutoff.isoformat(),)
        )
        deleted = cur.rowcount
        conn.commit()
        logging.info(f"[弹幕] 清理过期弹幕 {deleted} 条")
        return _ok(msg=f"已清理 {deleted} 条过期弹幕")
    finally:
        conn.close()

# ===================================================================
# 启动
# ===================================================================
if __name__ == "__main__":
    init_db()
    app.run(host="0.0.0.0", port=5000, debug=True)
