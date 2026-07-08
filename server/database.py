"""
数据库初始化模块 — SQLite
根据《需求规格说明书》创建 5 张表：
  A: 用户表 (users)
  B: 课程视频表 (courses)
  C: 讨论区资源表 (resources)
  D: 问答表 (questions)
  E: 弹幕表 (danmaku)  —— 新增
"""

import sqlite3
import os

DB_DIR = os.path.dirname(os.path.abspath(__file__))
DB_PATH = os.path.join(DB_DIR, "eduplatform.db")


def get_connection() -> sqlite3.Connection:
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row
    conn.execute("PRAGMA journal_mode=WAL")
    conn.execute("PRAGMA foreign_keys=ON")
    return conn


def init_db():
    """创建所有表（幂等）"""
    conn = get_connection()
    cur = conn.cursor()

    # ---- 数据库 A：用户 ----
    cur.execute("""
        CREATE TABLE IF NOT EXISTS users (
            username   TEXT    PRIMARY KEY,
            user_id    INTEGER NOT NULL,
            keyword    TEXT    NOT NULL,
            class      INTEGER NOT NULL DEFAULT 0,
            role       TEXT    NOT NULL DEFAULT 'student'
                       CHECK(role IN ('teacher','student')),
            fail_count INTEGER NOT NULL DEFAULT 0,
            lock_until INTEGER          DEFAULT NULL
        )
    """)
    # user_id 自增：用单独序列管理
    cur.execute("""
        CREATE TABLE IF NOT EXISTS user_id_seq (
            next_id INTEGER NOT NULL DEFAULT 1
        )
    """)
    cur.execute("INSERT OR IGNORE INTO user_id_seq (next_id) VALUES (1)")

    # ---- 数据库 B：课程视频 ----
    cur.execute("""
        CREATE TABLE IF NOT EXISTS courses (
            id        INTEGER PRIMARY KEY AUTOINCREMENT,
            course    TEXT    NOT NULL,
            teacher   TEXT    NOT NULL,
            time      TEXT    NOT NULL,
            file_path TEXT    NOT NULL,
            class     INTEGER NOT NULL
        )
    """)

    # ---- 数据库 C：讨论区资源 ----
    cur.execute("""
        CREATE TABLE IF NOT EXISTS resources (
            id        INTEGER PRIMARY KEY AUTOINCREMENT,
            uploader  TEXT    NOT NULL,
            file_path TEXT    NOT NULL,
            class     INTEGER NOT NULL,
            time      TEXT    NOT NULL,
            course    TEXT    NOT NULL
        )
    """)

    # ---- 数据库 D：问答 ----
    cur.execute("""
        CREATE TABLE IF NOT EXISTS questions (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            uploader   TEXT    NOT NULL,
            post_id    INTEGER NOT NULL,
            parent_id  INTEGER NOT NULL DEFAULT 0,
            class      INTEGER NOT NULL,
            time       TEXT    NOT NULL,
            course     TEXT    NOT NULL,
            content    TEXT    NOT NULL
        )
    """)

    # ---- 数据库 E：弹幕（新增） ----
    cur.execute("""
        CREATE TABLE IF NOT EXISTS danmaku (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            video_id    INTEGER NOT NULL,
            sender      TEXT    NOT NULL,
            content     TEXT    NOT NULL,
            play_time   INTEGER NOT NULL,
            class       INTEGER NOT NULL,
            create_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    """)
    # 弹幕索引
    cur.execute("""
        CREATE INDEX IF NOT EXISTS idx_danmaku_video
            ON danmaku(video_id, id)
    """)
    cur.execute("""
        CREATE INDEX IF NOT EXISTS idx_danmaku_class
            ON danmaku(class)
    """)
    cur.execute("""
        CREATE INDEX IF NOT EXISTS idx_danmaku_create
            ON danmaku(create_time)
    """)

    conn.commit()
    conn.close()
    print("[DB] 数据库初始化完成 —", DB_PATH)


if __name__ == "__main__":
    init_db()
