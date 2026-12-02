# To compile this out-of-tree plugin using your Linux SDK (e.g.,
# Yocto/Processor SDK Linux AM62x), follow these steps:

source /opt/ampliphy-wabtec/BSP-Yocto-Ampliphy-AM62x-PD26.1.0-devel/environment-setup-aarch64-phytec-linux 

meson setup build
ninja -C build

# Deploy the plugin to your target AM62x platform inside
# /usr/lib/gstreamer-1.0/libgstsuperpixel_demosaic_800_800.so

scp build/libgstsuperpixel_demosaic_800_800.so root@<AM62X_IP>:/usr/lib/gstreamer-1.0/.
