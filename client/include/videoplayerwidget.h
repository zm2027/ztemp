#ifndef VIDEOPLAYERWIDGET_H
#define VIDEOPLAYERWIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QSlider>
#include <QPushButton>
#include <QLabel>

/**
 * @brief 视频播放器控件（嵌入模式）
 */
class VideoPlayerWidget : public QWidget
{
    Q_OBJECT
public:
    explicit VideoPlayerWidget(QWidget *parent = nullptr);
    ~VideoPlayerWidget();

    void playFile(const QString &url);
    void stop();

private slots:
    void onStateChanged(QMediaPlayer::PlaybackState state);
    void onPositionChanged(qint64 pos);
    void onDurationChanged(qint64 dur);
    void onSeek(int position);
    void togglePlayPause();

private:
    QMediaPlayer  *m_player;
    QVideoWidget  *m_videoWidget;
    QSlider       *m_positionSlider;
    QLabel        *m_timeLabel;
    QPushButton   *m_playPauseBtn;
    QPushButton   *m_stopBtn;
};

#endif // VIDEOPLAYERWIDGET_H
