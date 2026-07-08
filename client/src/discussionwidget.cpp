#include "discussionwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QHeaderView>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>

DiscussionWidget::DiscussionWidget(NetworkManager *net, bool isStudent,
                                   QWidget *parent)
    : QWidget(parent), m_net(net), m_isStudent(isStudent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(4, 4, 4, 4);

    // ======================== 上下分割 ========================
    m_splitter = new QSplitter(Qt::Vertical, this);
    outer->addWidget(m_splitter);

    // ======================== 上半：资源区 ========================
    auto *resPanel = new QWidget;
    auto *resLayout = new QVBoxLayout(resPanel);
    resLayout->setContentsMargins(0, 0, 0, 0);

    // -- 上传表单 --
    auto *upGroup = new QGroupBox("上传资源");
    auto *upForm = new QHBoxLayout(upGroup);

    upForm->addWidget(new QLabel("课程："));
    m_resCourseEdit = new QLineEdit;
    m_resCourseEdit->setPlaceholderText("课程名称");
    upForm->addWidget(m_resCourseEdit);

    m_resFileEdit = new QLineEdit;
    m_resFileEdit->setReadOnly(true);
    m_resFileEdit->setPlaceholderText("选择文件...");
    upForm->addWidget(m_resFileEdit, 1);

    m_browseResBtn = new QPushButton("浏览");
    upForm->addWidget(m_browseResBtn);
    m_uploadResBtn = new QPushButton("上传");
    upForm->addWidget(m_uploadResBtn);

    m_resStatus = new QLabel;
    m_resStatus->setStyleSheet("color: #0078D4; font-size: 13px;");
    upForm->addWidget(m_resStatus);

    resLayout->addWidget(upGroup);

    connect(m_browseResBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "选择资源文件");
        if (!path.isEmpty()) m_resFileEdit->setText(path);
    });
    connect(m_uploadResBtn, &QPushButton::clicked, this, &DiscussionWidget::uploadResource);

    // -- 资源列表 --
    auto *listGroup = new QGroupBox("资源列表");
    auto *listLayout = new QVBoxLayout(listGroup);

    auto *listBar = new QHBoxLayout;
    m_resRefreshBtn = new QPushButton("刷新");
    m_resDownloadBtn = new QPushButton("下载选中");
    listBar->addWidget(m_resRefreshBtn);
    listBar->addWidget(m_resDownloadBtn);
    listBar->addStretch();
    listLayout->addLayout(listBar);

    m_resTable = new QTableWidget;
    m_resTable->setColumnCount(4);
    m_resTable->setHorizontalHeaderLabels({"上传者", "课程", "时间", "文件路径"});
    m_resTable->horizontalHeader()->setStretchLastSection(true);
    m_resTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_resTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resTable->setAlternatingRowColors(true);
    m_resTable->verticalHeader()->setVisible(false);
    listLayout->addWidget(m_resTable, 1);

    resLayout->addWidget(listGroup, 1);

    connect(m_resRefreshBtn, &QPushButton::clicked, this, &DiscussionWidget::refreshResources);
    connect(m_resDownloadBtn, &QPushButton::clicked, this, &DiscussionWidget::downloadResource);

    m_splitter->addWidget(resPanel);

    // ======================== 下半：问答区（重做）====================
    auto *qaPanel = new QWidget;
    auto *qaLayout = new QVBoxLayout(qaPanel);
    qaLayout->setContentsMargins(0, 0, 0, 0);

    auto *qaGroup = new QGroupBox("问答区");
    auto *qaInner = new QVBoxLayout(qaGroup);
    qaInner->setSpacing(6);

    // -- 顶栏：标题 + 筛选 + 刷新 --
    auto *qaTop = new QHBoxLayout;

    m_qaTitleLabel = new QLabel("<b>问答区</b>");
    m_qaTitleLabel->setStyleSheet("color: #0078D4; font-size: 15px;");
    qaTop->addWidget(m_qaTitleLabel);

    qaTop->addSpacing(12);
    qaTop->addWidget(new QLabel("课程："));
    m_qaCourseCombo = new QComboBox;
    m_qaCourseCombo->setEditable(true);
    m_qaCourseCombo->setPlaceholderText("全部课程");
    m_qaCourseCombo->setMinimumWidth(140);
    qaTop->addWidget(m_qaCourseCombo);

    m_qaRefreshBtn = new QPushButton("刷新");
    qaTop->addWidget(m_qaRefreshBtn);
    qaTop->addStretch();
    qaInner->addLayout(qaTop);

    // -- 问答树 --
    m_qaTree = new QTreeWidget;
    m_qaTree->setHeaderLabels({"  ", "内容", "作者", "时间"});
    m_qaTree->setColumnWidth(0, 24);
    m_qaTree->setColumnWidth(2, 100);
    m_qaTree->setColumnWidth(3, 100);
    m_qaTree->header()->setStretchLastSection(false);
    m_qaTree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_qaTree->setAlternatingRowColors(true);
    m_qaTree->setRootIsDecorated(true);
    m_qaTree->setAnimated(true);
    m_qaTree->header()->setDefaultAlignment(Qt::AlignLeft);
    qaInner->addWidget(m_qaTree, 1);

    // -- 选中提示 --
    m_qaSelectedLabel = new QLabel;
    m_qaSelectedLabel->setStyleSheet("color: #0078D4; font-size: 13px; padding: 2px 0;");
    m_qaSelectedLabel->setVisible(false);
    qaInner->addWidget(m_qaSelectedLabel);

    // -- 发布 / 回复 输入栏 --
    auto *qaInputBar = new QHBoxLayout;
    m_qaInputEdit = new QLineEdit;
    m_qaInputEdit->setPlaceholderText("输入问题内容… (按 Enter 发布)");
    qaInputBar->addWidget(m_qaInputEdit, 1);

    m_qaSubmitBtn = new QPushButton("发布问题");
    qaInputBar->addWidget(m_qaSubmitBtn);
    qaInner->addLayout(qaInputBar);

    qaLayout->addWidget(qaGroup);

    m_splitter->addWidget(qaPanel);

    // -- 默认分割比例：资源 35% / 问答 65% --
    m_splitter->setStretchFactor(0, 35);
    m_splitter->setStretchFactor(1, 65);

    // -- 问答信号 --
    connect(m_qaRefreshBtn, &QPushButton::clicked, this, &DiscussionWidget::refreshQuestions);
    connect(m_qaSubmitBtn,  &QPushButton::clicked, this, &DiscussionWidget::publishQuestion);
    connect(m_qaInputEdit,  &QLineEdit::returnPressed, this, &DiscussionWidget::publishQuestion);
    connect(m_qaTree, &QTreeWidget::itemClicked, this, &DiscussionWidget::onTreeItemClicked);
    connect(m_qaTree, &QTreeWidget::itemDoubleClicked, this, &DiscussionWidget::onTreeItemDoubleClicked);
}

// ---------------------------------------------------------------------------
// 设置用户信息
// ---------------------------------------------------------------------------
void DiscussionWidget::setUserInfo(int userId, const QString &username, int cls)
{
    m_userId = userId;
    m_username = username;
    m_class = cls;
    refreshResources();
    refreshQuestions();
}

// ===========================================================================
// 资源
// ===========================================================================
void DiscussionWidget::uploadResource()
{
    QString course = m_resCourseEdit->text().trimmed();
    QString filePath = m_resFileEdit->text().trimmed();
    if (course.isEmpty() || filePath.isEmpty()) {
        m_resStatus->setText("请填写课程名称并选择文件");
        return;
    }
    m_uploadResBtn->setEnabled(false);
    m_resStatus->setText("上传中…");
    m_net->uploadResource(m_username, m_class, course, filePath,
                          [this](int code, const QString &msg, const QJsonObject &) {
        m_uploadResBtn->setEnabled(true);
        if (code == 0) {
            m_resStatus->setText("上传成功 ✓");
            m_resCourseEdit->clear();
            m_resFileEdit->clear();
            refreshResources();
        } else {
            m_resStatus->setText("✗ " + msg);
        }
    });
}

void DiscussionWidget::refreshResources()
{
    if (m_class == 0) return;
    QVariantMap p;
    p["class"] = m_class;
    m_net->fetchResources(p, [this](int code, const QString &, const QJsonObject &d) {
        if (code != 0) return;
        QJsonArray items = d["items"].toArray();
        m_resTable->setRowCount(items.size());
        for (int i = 0; i < items.size(); ++i) {
            auto o = items[i].toObject();
            m_resTable->setItem(i, 0, new QTableWidgetItem(o["uploader"].toString()));
            m_resTable->setItem(i, 1, new QTableWidgetItem(o["course"].toString()));
            m_resTable->setItem(i, 2, new QTableWidgetItem(o["time"].toString()));
            m_resTable->setItem(i, 3, new QTableWidgetItem(o["file_path"].toString()));
        }
    });
}

void DiscussionWidget::downloadResource()
{
    int row = m_resTable->currentRow();
    if (row < 0) { QMessageBox::warning(this, "提示", "请先选择一个资源"); return; }
    QString fp = m_resTable->item(row, 3)->text();
    QDesktopServices::openUrl(QUrl(m_net->baseUrl() + "/api/files/" + fp));
}

// ===========================================================================
// 问答（重做）
// ===========================================================================
void DiscussionWidget::publishQuestion()
{
    QString text = m_qaInputEdit->text().trimmed();
    if (text.isEmpty()) return;

    QString course = m_qaCourseCombo->currentText().trimmed();
    int parentId = m_selectedPostId;

    m_qaSubmitBtn->setEnabled(false);
    m_net->publishQuestion(m_username, course, text, parentId, m_class,
                           [this](int code, const QString &msg, const QJsonObject &) {
        m_qaSubmitBtn->setEnabled(true);
        if (code == 0) {
            m_qaInputEdit->clear();
            // 如果之前是回复模式，清除选中回到发布模式
            if (m_selectedPostId > 0) {
                m_selectedPostId = 0;
                m_qaInputEdit->setPlaceholderText("输入问题内容… (按 Enter 发布)");
                m_qaSubmitBtn->setText("发布问题");
                m_qaSelectedLabel->setVisible(false);
                // 取消树选中
                m_qaTree->clearSelection();
            }
            refreshQuestions();
        } else {
            QMessageBox::warning(this, "操作失败", msg);
        }
    });
}

void DiscussionWidget::replyToQuestion()
{
    // 由 publishQuestion 统一处理（parentId > 0 即为回复）
    publishQuestion();
}

void DiscussionWidget::refreshQuestions()
{
    if (m_class == 0) return;

    QVariantMap p;
    p["class"] = m_class;
    QString course = m_qaCourseCombo->currentText().trimmed();
    if (!course.isEmpty()) p["course"] = course;

    m_net->fetchQuestions(p, [this](int code, const QString &, const QJsonObject &d) {
        if (code != 0) return;
        m_qaTree->clear();

        QJsonArray items = d["items"].toArray();
        QMap<int, QTreeWidgetItem *> postMap;
        int rootCount = 0;

        for (const auto &v : items) {
            auto o = v.toObject();
            int postId   = o["post_id"].toInt();
            int parentId = o["parent_id"].toInt();
            QString author  = o["uploader"].toString();
            QString content = o["content"].toString();
            QString time    = o["time"].toString();

            auto *item = new QTreeWidgetItem;
            // 列0：图标标记（主贴用 · ，回复用 ↳）
            item->setText(0, parentId == 0 ? "·" : "↳");
            item->setText(1, content);
            item->setText(2, author);
            item->setText(3, time);
            item->setData(0, Qt::UserRole, postId);

            if (parentId == 0) {
                postMap[postId] = item;
                m_qaTree->addTopLevelItem(item);
                ++rootCount;
            } else {
                auto *parent = postMap.value(postId, nullptr);
                if (parent) parent->addChild(item);
                else        m_qaTree->addTopLevelItem(item);
            }
        }

        m_qaTree->expandAll();
        m_qaTitleLabel->setText(QString("<b>问答区</b>  (%1 个问题)").arg(rootCount));
    });
}

void DiscussionWidget::onTreeItemClicked(QTreeWidgetItem *item, int)
{
    int postId = item->data(0, Qt::UserRole).toInt();
    if (postId == 0) return;

    m_selectedPostId = postId;
    QString preview = item->text(1);
    if (preview.length() > 30) preview = preview.left(30) + "…";
    m_qaSelectedLabel->setText(QString("↩ 正在回复: \"%1\"").arg(preview));
    m_qaSelectedLabel->setVisible(true);
    m_qaInputEdit->setPlaceholderText("输入回复内容… (按 Enter 回复)");
    m_qaInputEdit->setFocus();
    m_qaSubmitBtn->setText("回复");
}

void DiscussionWidget::onTreeItemDoubleClicked(QTreeWidgetItem *item, int)
{
    // 双击取消选中 / 切回发布模式
    Q_UNUSED(item);
    m_selectedPostId = 0;
    m_qaSelectedLabel->setVisible(false);
    m_qaInputEdit->setPlaceholderText("输入问题内容… (按 Enter 发布)");
    m_qaSubmitBtn->setText("发布问题");
    m_qaTree->clearSelection();
}
