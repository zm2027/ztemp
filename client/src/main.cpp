#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("课程教育平台");
    app.setApplicationVersion("1.0.0");

    // ===== 全局样式：白底 + 蓝色主题 =====
    app.setStyleSheet(R"(
        /* ---------- 全局 ---------- */
        QWidget {
            background-color: #FFFFFF;
            color: #1E1E1E;
            font-size: 14px;
        }
        QMainWindow {
            background-color: #FFFFFF;
        }

        /* ---------- 标签 ---------- */
        QLabel {
            background: transparent;
            color: #333333;
        }

        /* ---------- 按钮 ---------- */
        QPushButton {
            background-color: #0078D4;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 8px 20px;
            font-weight: bold;
            min-height: 20px;
        }
        QPushButton:hover {
            background-color: #1A8CE8;
        }
        QPushButton:pressed {
            background-color: #005A9E;
        }
        QPushButton:disabled {
            background-color: #B0D0F0;
            color: #E0E0E0;
        }
        /* 扁平/链接按钮 */
        QPushButton[flat="true"] {
            background: transparent;
            color: #0078D4;
            border: none;
            font-weight: normal;
            padding: 4px 8px;
        }
        QPushButton[flat="true"]:hover {
            color: #1A8CE8;
            text-decoration: underline;
        }

        /* ---------- 输入框 ---------- */
        QLineEdit {
            background-color: #FAFAFA;
            border: 1px solid #D0D0D0;
            border-radius: 5px;
            padding: 6px 10px;
            color: #1E1E1E;
            selection-background-color: #0078D4;
        }
        QLineEdit:focus {
            border: 1px solid #0078D4;
            background-color: #FFFFFF;
        }
        QLineEdit:disabled {
            background-color: #F0F0F0;
            color: #999999;
        }

        /* ---------- 下拉框 ---------- */
        QComboBox {
            background-color: #FAFAFA;
            border: 1px solid #D0D0D0;
            border-radius: 5px;
            padding: 6px 10px;
            color: #1E1E1E;
        }
        QComboBox:focus {
            border: 1px solid #0078D4;
        }
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 24px;
            border-left: 1px solid #D0D0D0;
            border-top-right-radius: 5px;
            border-bottom-right-radius: 5px;
        }
        QComboBox QAbstractItemView {
            background-color: #FFFFFF;
            border: 1px solid #0078D4;
            selection-background-color: #E8F0FE;
            selection-color: #1E1E1E;
        }

        /* ---------- 数字调节框 ---------- */
        QSpinBox {
            background-color: #FAFAFA;
            border: 1px solid #D0D0D0;
            border-radius: 5px;
            padding: 6px 10px;
            color: #1E1E1E;
        }
        QSpinBox:focus {
            border: 1px solid #0078D4;
        }

        /* ---------- 选项卡 ---------- */
        QTabWidget::pane {
            background-color: #FFFFFF;
            border: 1px solid #E0E0E0;
            border-top: none;
            border-radius: 0 0 6px 6px;
        }
        QTabBar::tab {
            background-color: #F0F4F8;
            color: #555555;
            border: 1px solid #E0E0E0;
            border-bottom: none;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            padding: 8px 22px;
            margin-right: 2px;
            font-weight: bold;
        }
        QTabBar::tab:selected {
            background-color: #FFFFFF;
            color: #0078D4;
            border-bottom: 2px solid #0078D4;
        }
        QTabBar::tab:hover:!selected {
            background-color: #E8F0FE;
            color: #0078D4;
        }

        /* ---------- 表格 ---------- */
        QTableWidget {
            background-color: #FFFFFF;
            border: 1px solid #D0D0D0;
            border-radius: 5px;
            gridline-color: #D0D0D0;
            selection-background-color: #E8F0FE;
            selection-color: #1E1E1E;
            outline: none;
        }
        QTableWidget::item {
            padding: 6px 8px;
            border-bottom: 1px solid #E8E8E8;
        }
        QTableWidget::item:selected {
            background-color: #D0E8FF;
            color: #1E1E1E;
        }
        QHeaderView::section {
            background-color: #F0F4F8;
            color: #333333;
            border: none;
            border-bottom: 2px solid #0078D4;
            padding: 8px 8px;
            font-weight: bold;
        }

        /* ---------- 树形控件（问答区） ---------- */
        QTreeWidget {
            background-color: #FFFFFF;
            border: 1px solid #D0D0D0;
            border-radius: 5px;
            outline: none;
            alternate-background-color: #FAFAFA;
        }
        QTreeWidget::item {
            padding: 6px 4px;
            border-bottom: 1px solid #E8E8E8;
            min-height: 28px;
        }
        QTreeWidget::item:selected {
            background-color: #D0E8FF;
            color: #1E1E1E;
        }
        QTreeWidget::branch:has-children:closed {
            border-bottom: 1px solid #E8E8E8;
        }

        /* ---------- 分组框 ---------- */
        QGroupBox {
            background-color: #F8FAFC;
            border: 1px solid #E0E0E0;
            border-radius: 8px;
            margin-top: 16px;
            padding: 16px 12px 12px 12px;
            font-weight: bold;
            color: #0078D4;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 2px 10px;
            color: #0078D4;
        }

        /* ---------- 滚动条 ---------- */
        QScrollBar:vertical {
            background: #F5F5F5;
            width: 10px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background: #C0C0C0;
            border-radius: 5px;
            min-height: 30px;
        }
        QScrollBar::handle:vertical:hover {
            background: #0078D4;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            background: #F5F5F5;
            height: 10px;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal {
            background: #C0C0C0;
            border-radius: 5px;
            min-width: 30px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #0078D4;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }

        /* ---------- 滑动条（视频播放器） ---------- */
        QSlider::groove:horizontal {
            background: #E0E0E0;
            height: 6px;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #0078D4;
            width: 16px;
            height: 16px;
            margin: -5px 0;
            border-radius: 8px;
        }
        QSlider::sub-page:horizontal {
            background: #0078D4;
            border-radius: 3px;
        }

        /* ---------- 分割器 ---------- */
        QSplitter::handle {
            background: #E0E0E0;
            height: 2px;
        }

        /* ---------- 消息弹窗 ---------- */
        QMessageBox {
            background-color: #FFFFFF;
        }
        QMessageBox QLabel {
            color: #333333;
        }
        QMessageBox QPushButton {
            min-width: 80px;
        }
    )");

    MainWindow w;
    w.show();

    return app.exec();
}
