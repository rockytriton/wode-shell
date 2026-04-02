wode_sources = files(
  'main.cpp',
  
)

executable('wode-shell-panel',
  wode_sources,
  xdg_shell_files,
  output_mgmt_client_c,
  include_directories: [wode_inc, proto_inc],
  dependencies: [
    glib,
    wayland_client,
    gtk4_layer_shell,
    gtk4,
    wayland_protocols
  ],
  install: true
)
