project(
  'virshhub',
  'c', 'cpp',
  version: '0.1.0',
  meson_version: '>= 0.62.0',
  default_options: [
    'c_std=c17',
    'cpp_std=c++20',
    'warning_level=2',
  ],
)

cc = meson.get_compiler('c')
add_project_arguments(
  cc.get_supported_arguments([
    '-Werror=implicit-function-declaration',
    '-Wno-unused-parameter',
  ]),
  language: 'c',
)

glib_dep = dependency('glib-2.0', version: '>= 2.76')
gio_dep = dependency('gio-2.0', version: '>= 2.76')
gtk_dep = dependency('gtk4', version: '>= 4.12')
adw_dep = dependency('libadwaita-1', version: '>= 1.4')
libvirt_dep = dependency('libvirt', version: '>= 8.0')
libxml_dep = dependency('libxml-2.0', version: '>= 2.9')
cairo_dep = dependency('cairo', version: '>= 1.16')

virshhub_inc = include_directories('src')

subdir('src')
