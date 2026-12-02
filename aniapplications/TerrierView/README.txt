# Architecture

    [ QML UI Layout ] <--- Data Binding & Signals ---> [ QPipelineController (QObject) ]

           |                                                      |
    (GstGLVideoItem)                                       (Invokes methods/sets)
           ^                                                      v
           +======= [ qml6glsink Video Texture ] ======= [ GstPipeline (C++ Engine) ]


# Building

rm -rf build-wabtec-ochsa10/
mkdir build-wabtec-ochsa10/
cd build-wabtec-ochsa10/
#source /opt/ampliphy-wabtec/BSP-Yocto-Ampliphy-AM62x-PD25.1.1-devel/environment-setup-aarch64-phytec-linux
source /opt/ampliphy-wabtec/BSP-Yocto-Ampliphy-AM62x-PD26.1.0-devel/environment-setup-aarch64-phytec-linux
qmake ../TerrierView.pro -r -spec linux-oe-g++ CONFIG-=qml_debug CONFIG+=qtquickcompiler CONFIG+=force_debug_info CONFIG+=separate_debug_info
echo "You may now run make"
make

# Deploying
scp new_ochsa10_preview_TerrierView.sh root@<AM62X_IP>:/usr/bin/.
scp TerrierView root@<AM62X_IP>:/usr/bin/.
scp enable_mouse_cursor.json root@<AM62X_IP>:/usr/bin/.


# Running

new_ochsa10_preview_TerrierView.sh


# Troubleshooting

If EGLFS application doesn't run:

```
rm -rf /root/.cache/ on the device
```

and add:

```
int main(int argc, char *argv[])
{
    // Add this before QGuiApplication to completely disable the buggy disk cache
    QCoreApplication::setAttribute(Qt::AA_DisableShaderDiskCache);
```

to the main.cpp
