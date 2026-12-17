# virsh.hub

Native GTK4 / Libadwaita virtualization workstation and hardware inspector written in C17.

## Build

```sh
meson setup build --buildtype=release
ninja -C build
./build/src/virsh.hub
```

## Dependencies

- `glib-2.0 >= 2.76`, `gio-2.0 >= 2.76`
- `gtk4 >= 4.12`, `libadwaita-1 >= 1.4`, `cairo >= 1.16`
- `libvirt >= 8.0`, `libxml-2.0 >= 2.9`
