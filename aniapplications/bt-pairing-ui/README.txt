Building:

mkdir build && cd build
cmake ..
make

Testing:

scp build/EmbeddedBluetoothConsole root@<AM62X_IP>:/usr/bin/.
scp cursor.json root@<AM62X_IP>:/usr/bin/cursor.json

QT_QPA_EGLFS_KMS_CONFIG=/usr/bin/cursor.json ./EmbeddedBluetoothConsole -platform eglfs
