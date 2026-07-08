import sqlite3
import os

DB_DIR = os.path.dirname(os.path.abspath(__file__))
DB_PATH = os.path.join(DB_DIR, "now.db")


def get_db_path():
    return DB_PATH


def init_db():
    """初始化数据库，创建所有表（A~E）"""
    conn = sqlite3.connect(DB_PATH)

    # 数据库（A）——用户表
    conn.execute(
        """CREATE TABLE IF NOT EXISTS users (
            user_id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT UNIQUE NOT NULL,
            keyword TEXT NOT NULL,
            class INTEGER NOT NULL,
            role TEXT NOT NULL CHECK(role IN ('teacher', 'student')),
            fail_count INTEGER DEFAULT 0,
            lock_until INTEGER
        )"""
    )

    # 数据库（B）——课程视频表
    conn.execute(
        """CREATE TABLE IF NOT EXISTS courses (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            course TEXT NOT NULL,
            teacher TEXT NOT NULL,
            time TEXT NOT NULL,
            file_path TEXT NOT NULL,
            class INTEGER NOT NULL
        )"""
    )

    # 数据库（C）——资源表
    conn.execute(
        """CREATE TABLE IF NOT EXISTS resources (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            uploader TEXT NOT NULL,
            file_path TEXT NOT NULL,
            class INTEGER NOT NULL,
            time TEXT NOT NULL,
            course TEXT NOT NULL
        )"""
    )

    # 数据库（D）——问答表
    conn.execute(
        """CREATE TABLE IF NOT EXISTS questions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            uploader TEXT NOT NULL,
            post_id INTEGER NOT NULL,
            parent_id INTEGER NOT NULL DEFAULT 0,
            class INTEGER NOT NULL,
            time TEXT NOT NULL,
            course TEXT NOT NULL,
            content TEXT NOT NULL
        )"""
    )

    # 数据库（E）——弹幕表
    conn.execute(
        """CREATE TABLE IF NOT EXISTS danmaku (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            video_id INTEGER NOT NULL,
            sender TEXT NOT NULL,
            content TEXT NOT NULL CHECK(length(content) <= 50),
            play_time INTEGER NOT NULL,
            class INTEGER NOT NULL,
            create_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )"""
    )

    # 弹幕表索引
    conn.execute("CREATE INDEX IF NOT EXISTS idx_danmaku_video ON danmaku(video_id, id)")
    conn.execute("CREATE INDEX IF NOT EXISTS idx_danmaku_class ON danmaku(class)")
    conn.execute("CREATE INDEX IF NOT EXISTS idx_danmaku_create ON danmaku(create_time)")

    conn.commit()
    conn.close()


if __name__ == "__main__":
    init_db()
    print(f"数据库已初始化: {DB_PATH}")
