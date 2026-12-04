# Packaging

PastelKeys needs permission to create a virtual keyboard through
`/dev/uinput`. The packaged udev rule grants that through a per-session ACL
(`uaccess`) for the logged-in user; it does not add the user to the `input`
group and does not make the device world-writable.

## Arch / CachyOS

```bash
cd packaging
makepkg -si
```

The PKGBUILD installs:

- `/usr/bin/pastelkeys`
- `/usr/share/applications/pastelkeys.desktop`
- `/usr/share/icons/hicolor/...`
- `/usr/lib/udev/rules.d/99-pastelkeys.rules`
- `/usr/lib/modules-load.d/uinput.conf`

After installing, reload udev once if `/dev/uinput` is not accessible:

```bash
sudo udevadm control --reload-rules
sudo udevadm trigger --subsystem-match=misc --sysname-match=uinput
```

Log out and back in only if your distribution does not apply `uaccess` ACLs to
already-present device nodes.

## Other distributions

Install the CMake project and then copy the two support files to the paths the
distribution uses:

| File | Typical destination |
|---|---|
| `packaging/99-pastelkeys.rules` | `/usr/lib/udev/rules.d/` |
| `packaging/modules-load.d/uinput.conf` | `/usr/lib/modules-load.d/` |

Do not ship a setuid helper. The application must fail closed with a clear
error if it cannot open `/dev/uinput`.
