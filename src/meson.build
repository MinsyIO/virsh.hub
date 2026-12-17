core_sources = files(
  'core/models/virshhub-domain.c',
  'core/connections/virshhub-connection-manager.c',
  'telemetry/history/virshhub-ring-buffer.c',
  'virtualization/configuration/virshhub-xml-parser.c',
  'virtualization/configuration/virshhub-domain-config.c',
  'virtualization/capabilities/virshhub-capabilities.c',
  'virtualization/libvirt/virshhub-libvirt-events.c',
  'virtualization/libvirt/virshhub-libvirt-client.c',
)

virshhub_core = static_library(
  'virshhub-core',
  core_sources,
  include_directories: virshhub_inc,
  dependencies: [glib_dep, gio_dep, libvirt_dep, libxml_dep],
)

app_sources = files(
  'main.c',
  'application/virshhub-application.c',
  'ui/shell/virshhub-navigation.c',
  'ui/shell/virshhub-sidebar.c',
  'ui/shell/virshhub-workspace.c',
  'ui/shell/virshhub-window.c',
)

executable(
  'virsh.hub',
  app_sources,
  include_directories: virshhub_inc,
  link_with: [virshhub_core],
  dependencies: [
    glib_dep,
    gio_dep,
    gtk_dep,
    adw_dep,
    libvirt_dep,
    libxml_dep,
    cairo_dep,
  ],
  install: true,
)
