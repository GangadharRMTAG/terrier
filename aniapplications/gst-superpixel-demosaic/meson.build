project('gst-superpixel-demosaic', 'cpp',
  version : '1.20.5',
  default_options : ['warning_level=2', 'cpp_std=c++17']
)

gst_dep = dependency('gstreamer-1.0', version : '>= 1.20.5')
gst_base_dep = dependency('gstreamer-base-1.0', version : '>= 1.20.5')

# The only compiler token strictly required by GStreamer's internal macro expansion
project_args = [
  '-march=armv8-a',
  '-O3',
  '-DPACKAGE="superpixel_demosaic_800_800"'
]

add_project_arguments(project_args, language : 'cpp')

shared_library('gstsuperpixel_demosaic_800_800',
  'gstsuperpixel.cpp',
  dependencies : [gst_dep, gst_base_dep],
  install : true,
  install_dir : get_option('libdir') / 'gstreamer-1.0'
)
