from flask import Flask

from modelA.register import auth_bp
from modelA.login import login_bp
from modelA.admin import admin_bp
from modelB.courses import courses_bp
from modelB.files import files_bp
from modelC.resources import resources_bp
from modelD.questions import questions_bp
from modelE.danmaku import danmaku_bp
from modelE.cleanup import cleanup_bp

app = Flask(__name__)

app.register_blueprint(auth_bp, url_prefix="/api/auth")
app.register_blueprint(login_bp, url_prefix="/api/auth")
app.register_blueprint(admin_bp, url_prefix="/api")
app.register_blueprint(courses_bp, url_prefix="/api")
app.register_blueprint(files_bp, url_prefix="/api")
app.register_blueprint(resources_bp, url_prefix="/api")
app.register_blueprint(questions_bp, url_prefix="/api")
app.register_blueprint(danmaku_bp, url_prefix="/api")
app.register_blueprint(cleanup_bp, url_prefix="/api")


@app.route('/')
def index():
    return 'Hello, World!'


if __name__ == '__main__':
    from database.init import init_db
    init_db()
    app.run(host='127.0.0.1', port=5000, debug=True)
