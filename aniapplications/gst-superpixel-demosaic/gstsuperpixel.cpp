#include <gst/gst.h>
#include <gst/base/gstbasetransform.h>
#include <arm_neon.h>

#define GST_TYPE_SUPERPIXEL_DEMOSAIC (gst_superpixel_demosaic_get_type())
G_DECLARE_FINAL_TYPE(GstSuperpixelDemosaic, gst_superpixel_demosaic, GST, SUPERPIXEL_DEMOSAIC, GstBaseTransform)

enum BayerFormat {
    BAYER_BGGR = 0,
    BAYER_GBRG = 1,
    BAYER_RGGB = 2,
    BAYER_GRBG = 3
};

struct _GstSuperpixelDemosaic {
    GstBaseTransform parent;
    BayerFormat bayer_format;
    gboolean hflip;
    gboolean vflip;
    guint top;
    guint left;
    guint bottom;
    guint right;
};

G_DEFINE_TYPE(GstSuperpixelDemosaic, gst_superpixel_demosaic, GST_TYPE_BASE_TRANSFORM);

enum {
    PROP_0,
    PROP_HFLIP,
    PROP_VFLIP,
    PROP_TOP,
    PROP_LEFT,
    PROP_BOTTOM,
    PROP_RIGHT
};

static GstStaticPadTemplate sink_template = GST_STATIC_PAD_TEMPLATE("sink",
    GST_PAD_SINK,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-bayer, format=(string){bggr, gbrg, rggb, grbg}, width=(int)800, height=(int)800, framerate=(fraction)[0/1, max]")
);

static GstStaticPadTemplate src_template = GST_STATIC_PAD_TEMPLATE("src",
    GST_PAD_SRC,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw, format=(string)RGB, width=(int)400, height=(int)400, framerate=(fraction)[0/1, max]")
);

static GstCaps *gst_superpixel_demosaic_transform_caps(GstBaseTransform *trans G_GNUC_UNUSED, GstPadDirection direction, GstCaps *caps G_GNUC_UNUSED, GstCaps *filter) {
    GstCaps *transformed = NULL;
    if (direction == GST_PAD_SINK) {
        transformed = gst_static_pad_template_get_caps(&src_template);
    } else {
        transformed = gst_static_pad_template_get_caps(&sink_template);
    }
    if (filter) {
        GstCaps *intersection = gst_caps_intersect_full(filter, transformed, GST_CAPS_INTERSECT_FIRST);
        gst_caps_unref(transformed);
        transformed = intersection;
    }
    return transformed;
}

static gboolean gst_superpixel_demosaic_set_caps(GstBaseTransform *trans, GstCaps *incaps, GstCaps *outcaps G_GNUC_UNUSED) {
    GstSuperpixelDemosaic *self = GST_SUPERPIXEL_DEMOSAIC(trans);
    GstStructure *structure = gst_caps_get_structure(incaps, 0);
    const gchar *format = gst_structure_get_string(structure, "format");

    if (g_strcmp0(format, "bggr") == 0) self->bayer_format = BAYER_BGGR;
    else if (g_strcmp0(format, "gbrg") == 0) self->bayer_format = BAYER_GBRG;
    else if (g_strcmp0(format, "rggb") == 0) self->bayer_format = BAYER_RGGB;
    else if (g_strcmp0(format, "grbg") == 0) self->bayer_format = BAYER_GRBG;

    return TRUE;
}

template <BayerFormat Format, gboolean HFlip, gboolean VFlip>
static inline void process_image_neon(const uint8_t * __restrict__ src, uint8_t * __restrict__ dst, guint top, guint left, guint bottom, guint right) {
    int out_end_y = 400 - top - bottom;
    int out_end_x = 400 - left - right;
    const uint8x8_t rev_mask = {7, 6, 5, 4, 3, 2, 1, 0};

    for (int out_y = 0; out_y < out_end_y; ++out_y) {
        int in_y = (top + out_y) * 2;
        const uint8_t *row0 = src + (in_y * 800);
        const uint8_t *row1 = src + ((in_y + 1) * 800);
        //int dst_out_y = VFlip ? (out_end_y - 1 - out_y) : out_y;
        int dst_out_y = VFlip ? (top + out_end_y - 1 - out_y) : (top + out_y);
        uint8_t *row_dst = dst + (dst_out_y * 400 * 3);

        for (int out_x = 0; out_x < out_end_x; out_x += 8) {
            int in_x = (left + out_x) * 2;
            __builtin_prefetch(row0 + in_x + 64, 0, 3);
            __builtin_prefetch(row1 + in_x + 64, 0, 3);

            uint8x16_t r0 = vld1q_u8(row0 + in_x);
            uint8x16_t r1 = vld1q_u8(row1 + in_x);

            uint8x8_t r0_even = vmovn_u16(vreinterpretq_u16_u8(r0));
            uint8x8_t r0_odd  = vmovn_u16(vshrq_n_u16(vreinterpretq_u16_u8(r0), 8));
            uint8x8_t r1_even = vmovn_u16(vreinterpretq_u16_u8(r1));
            uint8x8_t r1_odd  = vmovn_u16(vshrq_n_u16(vreinterpretq_u16_u8(r1), 8));

            uint8x8_t r, g, b;

            if constexpr (Format == BAYER_BGGR) {
                b = r0_even; g = vhadd_u8(r0_odd, r1_even); r = r1_odd;
            } else if constexpr (Format == BAYER_GBRG) {
                b = r0_odd;  g = vhadd_u8(r0_even, r1_odd); r = r1_even;
            } else if constexpr (Format == BAYER_RGGB) {
                r = r0_even; g = vhadd_u8(r0_odd, r1_even); b = r1_odd;
            } else if constexpr (Format == BAYER_GRBG) {
                r = r0_odd;  g = vhadd_u8(r0_even, r1_odd); b = r1_even;
            }

            if constexpr (HFlip) {
                r = vtbl1_u8(r, rev_mask);
                g = vtbl1_u8(g, rev_mask);
                b = vtbl1_u8(b, rev_mask);
            }

            int dst_out_x = HFlip ? (left + out_end_x - 8 - out_x) : (left + out_x);
            uint8x8x3_t rgb_out = { r, g, b };
            vst3_u8(row_dst + (dst_out_x * 3), rgb_out);
        }
    }
}

typedef void (*NeonProcessFunc)(const uint8_t*, uint8_t*, guint, guint, guint, guint);

static const NeonProcessFunc neon_dispatch_matrix[4][2][2] = {
    {
        { process_image_neon<BAYER_BGGR, false, false>, process_image_neon<BAYER_BGGR, false, true> },
        { process_image_neon<BAYER_BGGR, true, false>,  process_image_neon<BAYER_BGGR, true, true> }
    },
    {
        { process_image_neon<BAYER_GBRG, false, false>, process_image_neon<BAYER_GBRG, false, true> },
        { process_image_neon<BAYER_GBRG, true, false>,  process_image_neon<BAYER_GBRG, true, true> }
    },
    {
        { process_image_neon<BAYER_RGGB, false, false>, process_image_neon<BAYER_RGGB, false, true> },
        { process_image_neon<BAYER_RGGB, true, false>,  process_image_neon<BAYER_RGGB, true, true> }
    },
    {
        { process_image_neon<BAYER_GRBG, false, false>, process_image_neon<BAYER_GRBG, false, true> },
        { process_image_neon<BAYER_GRBG, true, false>,  process_image_neon<BAYER_GRBG, true, true> }
    }
};

static GstFlowReturn gst_superpixel_demosaic_transform(GstBaseTransform *trans, GstBuffer *inbuf, GstBuffer *outbuf) {
    GstSuperpixelDemosaic *self = GST_SUPERPIXEL_DEMOSAIC(trans);
    GstMapInfo in_map, out_map;

    if (!gst_buffer_map(inbuf, &in_map, GST_MAP_READ)) return GST_FLOW_ERROR;
    if (!gst_buffer_map(outbuf, &out_map, GST_MAP_WRITE)) {
        gst_buffer_unmap(inbuf, &in_map);
        return GST_FLOW_ERROR;
    }

    memset(out_map.data, 0, out_map.size);

    int h_idx = self->hflip ? 1 : 0;
    int v_idx = self->vflip ? 1 : 0;

    guint c_top    = self->top;
    guint c_left   = self->left;
    guint c_bottom = self->bottom;
    guint c_right  = self->right;

    if ((c_top + c_bottom) >= 400) { c_top = 0; c_bottom = 0; }
    if ((c_left + c_right) >= 400) { c_left = 0; c_right = 0; }

    neon_dispatch_matrix[self->bayer_format][h_idx][v_idx](in_map.data, out_map.data, c_top, c_left, c_bottom, c_right);

    gst_buffer_unmap(outbuf, &out_map);
    gst_buffer_unmap(inbuf, &in_map);
    return GST_FLOW_OK;
}

static void gst_superpixel_demosaic_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec) {
    GstSuperpixelDemosaic *self = GST_SUPERPIXEL_DEMOSAIC(object);
    switch (prop_id) {
        case PROP_HFLIP:  self->hflip = g_value_get_boolean(value); break;
        case PROP_VFLIP:  self->vflip = g_value_get_boolean(value); break;
        case PROP_TOP:    self->top    = g_value_get_uint(value); break;
        case PROP_BOTTOM: self->bottom = g_value_get_uint(value); break;

        // Snap Left and Right crops to the nearest lower multiple of 8 output pixels
        // Example: If user sets left=11, it smoothly snaps to 8. If 7, it snaps to 0.
        case PROP_LEFT:   self->left   = g_value_get_uint(value) & ~7; break;
        case PROP_RIGHT:  self->right  = g_value_get_uint(value) & ~7; break;

        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec); break;
    }
}


static void gst_superpixel_demosaic_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec) {
    GstSuperpixelDemosaic *self = GST_SUPERPIXEL_DEMOSAIC(object);
    switch (prop_id) {
        case PROP_HFLIP:  g_value_set_boolean(value, self->hflip); break;
        case PROP_VFLIP:  g_value_set_boolean(value, self->vflip); break;
        case PROP_TOP:    g_value_set_uint(value, self->top); break;
        case PROP_LEFT:   g_value_set_uint(value, self->left); break;
        case PROP_BOTTOM: g_value_set_uint(value, self->bottom); break;
        case PROP_RIGHT:  g_value_set_uint(value, self->right); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec); break;
    }
}

static void gst_superpixel_demosaic_class_init(GstSuperpixelDemosaicClass *klass) {
    GObjectClass *gobject_class = G_OBJECT_CLASS(klass);
    GstElementClass *element_class = GST_ELEMENT_CLASS(klass);
    GstBaseTransformClass *transform_class = GST_BASE_TRANSFORM_CLASS(klass);

    gobject_class->set_property = gst_superpixel_demosaic_set_property;
    gobject_class->get_property = gst_superpixel_demosaic_get_property;

    g_object_class_install_property(gobject_class, PROP_HFLIP,
        g_param_spec_boolean("hflip", "Horizontal Flip", "Flip video horizontally", FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(gobject_class, PROP_VFLIP,
        g_param_spec_boolean("vflip", "Vertical Flip", "Flip video vertically", FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(gobject_class, PROP_TOP,
        g_param_spec_uint("top", "Crop Top", "Top crop offset (in output pixels, 0-399)", 0, 399, 0, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(gobject_class, PROP_LEFT,
        g_param_spec_uint("left", "Crop Left", "Left crop offset (in output pixels, 0-399)", 0, 399, 0, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(gobject_class, PROP_BOTTOM,
        g_param_spec_uint("bottom", "Crop Bottom", "Bottom crop offset (in output pixels, 0-399)", 0, 399, 0, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(gobject_class, PROP_RIGHT,
        g_param_spec_uint("right", "Crop Right", "Right crop offset (in output pixels, 0-399)", 0, 399, 0, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    gst_element_class_set_metadata(element_class,
        "Superpixel Demosaic 800x800", "Filter/Effect/Video",
        "Demosaic 800x800 Bayer to 400x400 RGB via template-hoisted NEON SIMD with Output Crop Space Processing",
        "Developer");

    gst_element_class_add_pad_template(element_class, gst_static_pad_template_get(&sink_template));
    gst_element_class_add_pad_template(element_class, gst_static_pad_template_get(&src_template));

    transform_class->transform_caps = GST_DEBUG_FUNCPTR(gst_superpixel_demosaic_transform_caps);
    transform_class->set_caps = GST_DEBUG_FUNCPTR(gst_superpixel_demosaic_set_caps);
    transform_class->transform = GST_DEBUG_FUNCPTR(gst_superpixel_demosaic_transform);
}

static void gst_superpixel_demosaic_init(GstSuperpixelDemosaic *self) {
    self->bayer_format = BAYER_BGGR;
    self->hflip  = FALSE;
    self->vflip  = FALSE;
    self->top    = 0;
    self->left   = 0;
    self->bottom = 0;
    self->right  = 0;
}

static gboolean plugin_init(GstPlugin *plugin) {
    return gst_element_register(plugin, "superpixel_demosaic_800_800", GST_RANK_NONE, GST_TYPE_SUPERPIXEL_DEMOSAIC);
}

GST_PLUGIN_DEFINE(
    GST_VERSION_MAJOR,
    GST_VERSION_MINOR,
    superpixel_demosaic_800_800,
    "Superpixel Debayer and Downsample plugin",
    plugin_init,
    "1.20.5",
    "LGPL",
    "GStreamer",
    "https://freedesktop.org"
)
