project('wode-shell', ['c', 'cpp'],
  version: '0.1.0',
  default_options: [
    'cpp_std=c++23',
    'warning_level=3',
    'werror=false'
  ]
)

glib          = dependency('glib-2.0')
wayland_client   = dependency('wayland-client')
wayland_protocols   = dependency('wayland-protocols')
gtk4_layer_shell        = dependency('gtk4-layer-shell-0')
gtk4        = dependency('gtk4')


wl_scanner = find_program('wayland-scanner', native: true)
wlr_output_management_xml = 'protocols/wlr-output-management-unstable-v1.xml'

output_management_h = custom_target(
  'output-management-client-h',
  output: 'wlr-output-management-unstable-v1-client-protocol.h',
  input: wlr_output_management_xml,
  command: [wl_scanner, 'client-header', '@INPUT@', '@OUTPUT@']
)

output_mgmt_client_c = custom_target(
  'output-mgmt-client-c',
  output: 'wlr-output-management-unstable-v1-client-protocol.c',
  input: wlr_output_management_xml,
  command: [wl_scanner, 'private-code', '@INPUT@', '@OUTPUT@']
)

add_project_arguments('-Wno-unused-parameter', language: ['c', 'cpp'])

wode_inc = include_directories('include')
proto_inc = include_directories('.')


xdg_shell_files = [output_management_h]

subdir('panel')
