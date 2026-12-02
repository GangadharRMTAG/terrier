#include "pipeline_controller.h"
#include <QDebug>
#include <QCoreApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QRunnable>
#include <gst/video/video.h>

class RenderJobHelper : public QRunnable {
public:
    RenderJobHelper(GstElement* sink) : m_sink(sink) {}
    void run() override {
        // Executes strictly on the Qt Render Thread, before the synchronization stage
        // Perfect for allocating, binding, or resolving deep EGL/Driver context details safely
        qDebug() << "Executing pre-sync render job tasks";
    }
private:
    GstElement* m_sink;
};

// Inside your initialization framework or window setup
void setupRenderJob(QQuickWindow *window, GstElement *sink) {
    window->scheduleRenderJob(new RenderJobHelper(sink), QQuickWindow::BeforeSynchronizingStage);
}

PipelineController::PipelineController(QString bayerFormat, QObject *parent)
    : QObject(parent)
    , m_bayerFormat(bayerFormat)
{
    gst_init(nullptr, nullptr);

    buildPipeline();
}

PipelineController::~PipelineController() {
    // Safety fallback if stopAndQuit wasn't called explicitly
    if (m_pipeline) {
        gst_element_set_state(m_pipeline, GST_STATE_NULL);
        gst_object_unref(m_pipeline);
    }
}

void PipelineController::restartCamera(QObject *sinkItem) {
    qDebug() << "Re-initializing camera hardware tracking stack...";

    // 1. Rebuild all your elements and re-hook the bus sync handler safely
    buildPipeline();

    // 2. Map the active visual item window pointer back into the new sink element
    initializePipeline(sinkItem);
}

// Inside your constructor or a dedicated buildPipeline() method
void PipelineController::buildPipeline() {
    // 1. Create each element individually
    m_pipeline = gst_pipeline_new("pipeline");
    m_source   = gst_element_factory_make("v4l2src", "v4l2src");
    m_capsfilter = gst_element_factory_make("capsfilter", "src-caps");
    m_superpixel = gst_element_factory_make("superpixel_demosaic_800_800", "superpixel_demosaic_800_800");
    m_queue = gst_element_factory_make("queue", "queue");
    m_capsfilter_out = gst_element_factory_make("capsfilter", "capsfilter_out");
    m_convert  = gst_element_factory_make("videoconvert", "converter");
    m_glupload = gst_element_factory_make("glupload", "glupload");
    m_sink     = gst_element_factory_make("qml6glsink", "video-sink");

    if (!m_pipeline || !m_source || !m_capsfilter || !m_superpixel || !m_queue || !m_capsfilter_out || !m_convert || !m_glupload || !m_sink) {
        qCritical() << "Failed to create one or more GStreamer elements!";
        return;
    }

    // 2. Configure immutable element settings (like V4L2 device and Caps)
    g_object_set(m_source, "device", "/dev/video0", nullptr);

    GstCaps *caps_in = gst_caps_from_string(qUtf8Printable(QString("video/x-bayer,format=%1,width=800,height=800,framerate=30/1").arg(m_bayerFormat)));
    g_object_set(m_capsfilter, "caps", caps_in, nullptr);
    gst_caps_unref(caps_in);

    // Apply the initial or cached crop properties directly onto your demosaic plugin
    g_object_set(m_superpixel, "hflip", m_hflip, "vflip", m_vflip, "top", m_topCrop, "bottom", m_bottomCrop, "left", m_leftCrop, "right", m_rightCrop, nullptr);

    g_object_set(m_queue, "max-size-buffers", 3, nullptr);

    GstCaps *caps_out = gst_caps_from_string("video/x-raw,format=RGB");
    g_object_set(m_capsfilter_out, "caps", caps_out, nullptr);
    gst_caps_unref(caps_out);

    // 3. Add to bin
    gst_bin_add_many(GST_BIN(m_pipeline), m_source, m_capsfilter, m_superpixel, m_queue, m_convert, m_capsfilter_out, m_glupload, m_sink, nullptr);

    // 4. Link everything up completely
    if (!gst_element_link_many(m_source, m_capsfilter, m_superpixel, m_queue, m_convert, m_capsfilter_out, m_glupload, m_sink, nullptr)) {
        qCritical() << "Failed to link elements sequentially!";
        return;
    }

    // Get the pipeline's bus
    GstBus *bus = gst_pipeline_get_bus(GST_PIPELINE(m_pipeline));

    // Set a synchronous handler. This captures errors instantly across threads.
    gst_bus_set_sync_handler(bus, PipelineController::busSyncHandler, this, nullptr);

    gst_object_unref(bus);
}

// This runs on whichever background thread GStreamer posted the message from
GstBusSyncReply PipelineController::busSyncHandler(GstBus *bus, GstMessage *message, gpointer userData) {
    Q_UNUSED(bus);
    auto *controller = static_cast<PipelineController*>(userData);

    // Filter for critical issues (Errors or End-of-Stream)
    if (GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR || GST_MESSAGE_TYPE(message) == GST_MESSAGE_EOS) {
        gst_message_ref(message);   // keep it alive across the thread hop
        // Use a thread-safe invoke to pass processing over to the Qt Main Loop thread
        QMetaObject::invokeMethod(controller, [controller, message]() {
            controller->handleBusMessage(message);
            gst_message_unref(message);
        }, Qt::QueuedConnection);
    }
    // Nobody polls this bus (no bus watch), so drop everything here
    // instead of letting messages pile up on it.
    gst_message_unref(message);
    return GST_BUS_DROP;
}

// This executes strictly on the safe Qt Main Thread
void PipelineController::handleBusMessage(GstMessage *message) {
    if (!m_pipeline) return;   // already torn down by an earlier error

    if (GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR) {
        GError *err = nullptr;
        gchar *debug_info = nullptr;
        gst_message_parse_error(message, &err, &debug_info);

        QString errorStr = QString("GStreamer Error from %1: %2")
                               .arg(GST_OBJECT_NAME(message->src))
                               .arg(err->message);

        qCritical() << errorStr;
        emit cameraError(errorStr); // Let QML show the overlay banner

        g_error_free(err);
        g_free(debug_info);

        // Teardown ONLY GStreamer to free the hardware resources safely
        stopPipelineOnly();
    }
    else if (GST_MESSAGE_TYPE(message) == GST_MESSAGE_EOS) {
        qInfo() << "Video stream hit End-Of-Stream. Freeing camera nodes.";

        // Notify QML that the stream has stopped naturally
        emit cameraError("Video stream ended. Please click reconnect to try again.");

        stopPipelineOnly();
    }
}

// Split your original teardown logic into a GStreamer-only method
void PipelineController::stopPipelineOnly() {
    if (m_pipeline) {
        qDebug() << "Flushing and stopping GStreamer pipeline...";

        // Inject flush events and force the state back to NULL
        GstEvent *flush_start = gst_event_new_flush_start();
        gst_element_send_event(m_pipeline, flush_start);

        if (m_sink) {
            g_object_set(m_sink, "widget", nullptr, nullptr);
        }

        gst_element_set_state(m_pipeline, GST_STATE_NULL);

        // Destroy the old pipeline elements so we can rebuild them fresh next time
        gst_object_unref(m_pipeline);
        m_pipeline = nullptr;
        m_source = nullptr;
        m_capsfilter = nullptr;
        m_superpixel = nullptr;
        m_queue = nullptr;
        m_convert = nullptr;
        m_glupload = nullptr;
        m_sink = nullptr;
    }
}


void PipelineController::initializePipeline(QObject *sinkItem) {
    if (!m_sink || !sinkItem) return;

    // 1. Link the qml6glsink element with the QML visual item
    g_object_set(m_sink, "widget", sinkItem, nullptr);

    // 2. Cast the QObject to a QQuickItem to access the render window pointer
    QQuickItem *item = qobject_cast<QQuickItem*>(sinkItem);
    if (item && item->window()) {
        // Schedule the helper class to execute on the Qt Render Thread
        // strictly before the synchronization phase happens.
        item->window()->scheduleRenderJob(new RenderJobHelper(m_sink), QQuickWindow::BeforeSynchronizingStage);
    } else {
        qWarning() << "Could not find a valid QQuickWindow for the video item!";
    }

    // 3. Start your pipeline safely
    gst_element_set_state(m_pipeline, GST_STATE_PLAYING);
}

void PipelineController::injectFakeCameraError() {
    if (!m_pipeline) {
        qWarning() << "Cannot inject error: Pipeline is not running.";
        return;
    }

    qDebug() << "Injecting synthetic hardware fault onto the GStreamer bus...";

    // 1. Get the active pipeline bus
    GstBus *bus = gst_pipeline_get_bus(GST_PIPELINE(m_pipeline));
    if (bus) {
        // 2. Create a structural GStreamer Error structure
        GError *error = g_error_new(GST_CORE_ERROR, GST_CORE_ERROR_FAILED,
                                    "Simulated hardware failure: V4L2 device timeout on /dev/video0");

        // 3. Wrap it inside a standard GstMessage originating from your source element
        GstMessage *msg = gst_message_new_error(GST_OBJECT(m_source), error, "Debug: Triggered by user test button");

        // 4. Post it to the bus. This instantly fires your synchronous busSyncHandler!
        gst_bus_post(bus, msg);

        // 5. Clean up local handles
        g_error_free(error);
        gst_object_unref(bus);
    }
}

void PipelineController::stopAndQuit() {
    qDebug() << "Initiating clean, bulletproof embedded hardware teardown...";

    if (m_pipeline) {
        // 1. Send an explicit FLUSH_START event down the pipeline.
        // This violently unblocks the V4L2 source and forces every downstream element
        // (like videoconvert, glupload, and qml6glsink) to release their held graphics buffers.
        GstEvent *flush_start = gst_event_new_flush_start();
        gst_element_send_event(m_pipeline, flush_start);
        qDebug() << "Flush event injected into pipeline.";

        // 2. Sever the reference link to the QML component immediately.
        // This forces qml6glsink to unbind its internal EGL context from the QML scene graph
        // *while the graphics thread is still alive and healthy*.
        if (m_sink) {
            g_object_set(m_sink, "widget", nullptr, nullptr);
        }

        // 3. Move the pipeline state to READY first, then NULL.
        // Doing this in distinct steps ensures the streaming thread stops before driver unmapping.
        gst_element_set_state(m_pipeline, GST_STATE_READY);

        GstStateChangeReturn ret = gst_element_set_state(m_pipeline, GST_STATE_NULL);
        if (ret == GST_STATE_CHANGE_ASYNC) {
            GstState current, pending;
            ret = gst_element_get_state(m_pipeline, &current, &pending, 2 * GST_SECOND);
            if (ret == GST_STATE_CHANGE_SUCCESS) {
                qDebug() << "Pipeline cleanly reached GST_STATE_NULL.";
            } else {
                qWarning() << "Pipeline state change failed or timed out. State status:" << ret;
            }
        }

        // 4. Manually clear out the bus and unref elements
        GstBus *bus = gst_pipeline_get_bus(GST_PIPELINE(m_pipeline));
        if (bus) {
            gst_bus_set_sync_handler(bus, nullptr, nullptr, nullptr); // Remove our handler
            gst_object_unref(bus);
        }

        // 5. Clean up pointers safely
        gst_object_unref(m_pipeline);
        m_pipeline   = nullptr;
        m_source     = nullptr;
        m_capsfilter = nullptr;
        m_superpixel = nullptr;
        m_queue      = nullptr;
        m_convert    = nullptr;
        m_glupload   = nullptr;
        m_sink       = nullptr;
    }

    qDebug() << "GPU/EGL allocations successfully freed. Safely closing application loop.";
    QCoreApplication::quit();
}

void PipelineController::setTopCrop(int val) {
    if (m_topCrop == val) return;
    m_topCrop = val;

    if (m_superpixel) {
        g_object_set(m_superpixel, "top", m_topCrop, nullptr);
    }

    emit topCropChanged();
}

void PipelineController::setBottomCrop(int val) {
    if (m_bottomCrop == val) return;
    m_bottomCrop = val;

    if (m_superpixel) {
        g_object_set(m_superpixel, "bottom", m_bottomCrop, nullptr);
    }

    emit bottomCropChanged();
}

void PipelineController::setLeftCrop(int val) {
    if (m_leftCrop == val) return;
    m_leftCrop = val;

    if (m_superpixel) {
        g_object_set(m_superpixel, "left", m_leftCrop, nullptr);
    }

    emit leftCropChanged();
}

void PipelineController::setRightCrop(int val) {
    if (m_rightCrop == val) return;
    m_rightCrop = val;

    if (m_superpixel) {
        g_object_set(m_superpixel, "right", m_rightCrop, nullptr);
    }

    emit rightCropChanged();
}

void PipelineController::setHflip(bool val) {
    if (m_hflip == val) return;
    m_hflip = val;

    if (m_superpixel) {
        g_object_set(m_superpixel, "hflip", m_hflip, nullptr);
    }

    emit hflipChanged();
}

void PipelineController::setVflip(bool val) {
    if (m_vflip == val) return;
    m_vflip = val;

    if (m_superpixel) {
        g_object_set(m_superpixel, "vflip", m_vflip, nullptr);
    }

    emit vflipChanged();
}
