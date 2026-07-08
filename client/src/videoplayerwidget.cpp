#include "videoplayerwidget.h"
#include <QHBoxLayout>
#include <QStyle>

VideoPlayerWidget::VideoPlayerWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_player = new QMediaPlayer(this);
    m_videoWidget = new QVideoWidget(this);
    m_player->setVideoOutput(m_videoWidget);
    layout->addWidget(m_videoWidget, 1);

    // 控制栏
    auto *ctrlLayout = new QHBoxLayout;

    m_playPauseBtn = new QPushButton;
    m_playPauseBtn->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    m_playPauseBtn->setFixedWidth(40);
    ctrlLayout->addWidget(m_playPauseBtn);

    m_stopBtn = new QPushButton;
    m_stopBtn->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
    m_stopBtn->setFixedWidth(40);
    ctrlLayout->addWidget(m_stopBtn);

    m_positionSlider = new QSlider(Qt::Horizontal);
    m_positionSlider->setRange(0, 0);
    ctrlLayout->addWidget(m_positionSlider, 1);

    m_timeLabel = new QLabel("00:00 / 00:00");
    ctrlLayout->addWidget(m_timeLabel);

    layout->addLayout(ctrlLayout);

    // 信号
    connect(m_playPauseBtn, &QPushButton::clicked, this, &VideoPlayerWidget::togglePlayPause);
    connect(m_stopBtn, &QPushButton::clicked, this, &VideoPlayerWidget::stop);
    connect(m_positionSlider, &QSlider::sliderMoved, this, &VideoPlayerWidget::onSeek);

    connect(m_player, &QMediaPlayer::playbackStateChanged, this, &VideoPlayerWidget::onStateChanged);
    connect(m_player, &QMediaPlayer::positionChanged, this, &VideoPlayerWidget::onPositionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &VideoPlayerWidget::onDurationChanged);
}

VideoPlayerWidget::~VideoPlayerWidget()
{
    m_player->stop();
}

void VideoPlayerWidget::playFile(const QString &url)
{
    m_player->setSource(QUrl(url));
    m_player->play();
}

void VideoPlayerWidget::stop()
{
    m_player->stop();
}

void VideoPlayerWidget::onStateChanged(QMediaPlayer::PlaybackState state)
{
    if (state == QMediaPlayer::PlayingState)
        m_playPauseBtn->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
    else
        m_playPauseBtn->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
}

void VideoPlayerWidget::onPositionChanged(qint64 pos)
{
    if (!m_positionSlider->isSliderDown())
        m_positionSlider->setValue(static_cast<int>(pos));

    int secs = static_cast<int>(pos / 1000);
    int mins = secs / 60; secs %= 60;

    int totalSecs = static_cast<int>(m_player->duration() / 1000);
    int totalMins = totalSecs / 60; totalSecs %= 60;

    m_timeLabel->setText(QString("%1:%2 / %3:%4")
                             .arg(mins, 2, 10, QChar('0'))
                             .arg(secs, 2, 10, QChar('0'))
                             .arg(totalMins, 2, 10, QChar('0'))
                             .arg(totalSecs, 2, 10, QChar('0')));
}

void VideoPlayerWidget::onDurationChanged(qint64 dur)
{
    m_positionSlider->setRange(0, static_cast<int>(dur));
}

void VideoPlayerWidget::onSeek(int position)
{
    m_player->setPosition(position);
}

void VideoPlayerWidget::togglePlayPause()
{
    if (m_player->playbackState() == QMediaPlayer::PlayingState)
        m_player->pause();
    else
        m_player->play();
}
