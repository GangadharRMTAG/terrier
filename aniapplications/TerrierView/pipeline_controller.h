#pragma once

#include <QObject>
#include <QString>
#include <gst/gst.h>

class PipelineController : public QObject {
    Q_OBJECT
    Q_PROPERTY(int topCrop READ topCrop WRITE setTopCrop NOTIFY topCropChanged)
    Q_PROPERTY(int bottomCrop READ bottomCrop WRITE setBottomCrop NOTIFY bottomCropChanged)
    Q_PROPERTY(int leftCrop READ leftCrop WRITE setLeftCrop NOTIFY leftCropChanged)
    Q_PROPERTY(int rightCrop READ rightCrop WRITE setRightCrop NOTIFY rightCropChanged)

    Q_PROPERTY(bool hflip READ hflip WRITE setHflip NOTIFY hflipChanged)
    Q_PROPERTY(bool vflip READ vflip WRITE setVflip NOTIFY vflipChanged)

public:
    explicit PipelineController(QString bayerFormat, QObject *parent = nullptr);
    ~PipelineController();

    Q_INVOKABLE void initializePipeline(QObject *sinkItem);
    Q_INVOKABLE void stopAndQuit();

    Q_INVOKABLE void restartCamera(QObject *sinkItem);

    Q_INVOKABLE void injectFakeCameraError();

    // Getters and Setters for Crop Properties
    int topCrop() const { return m_topCrop; }
    void setTopCrop(int val);

    int bottomCrop() const { return m_bottomCrop; }
    void setBottomCrop(int val);

    int leftCrop() const { return m_leftCrop; }
    void setLeftCrop(int val);

    int rightCrop() const { return m_rightCrop; }
    void setRightCrop(int val);

    bool hflip() const { return m_hflip; }
    void setHflip(bool val);

    bool vflip() const { return m_vflip; }
    void setVflip(bool val);

signals:
    void cameraError(const QString &errorMessage);
    void topCropChanged();
    void bottomCropChanged();
    void leftCropChanged();
    void rightCropChanged();
    void hflipChanged();
    void vflipChanged();

private:
    // Helper to build the pipeline manually
    void buildPipeline();
    void stopPipelineOnly();

    // Static callback function that GStreamer's bus invokes
    static GstBusSyncReply busSyncHandler(GstBus *bus, GstMessage *message, gpointer userData);

    // Internal helper to parse the message safely on the Qt thread
    void handleBusMessage(GstMessage *message);

    // Pipeline elements
    GstElement *m_pipeline   = nullptr;
    GstElement *m_source     = nullptr;
    GstElement *m_capsfilter = nullptr;
    GstElement *m_superpixel = nullptr;
    GstElement *m_queue      = nullptr;
    GstElement *m_capsfilter_out = nullptr;
    GstElement *m_convert    = nullptr;
    GstElement *m_sink       = nullptr;
    GstElement *m_glupload   = nullptr;

    QString m_bayerFormat;
    int m_topCrop = 0;
    int m_bottomCrop = 0;
    int m_leftCrop = 0;
    int m_rightCrop = 0;
    bool m_hflip = false;
    bool m_vflip = false;
};
