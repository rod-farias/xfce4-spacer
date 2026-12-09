# xfce4-spacer

A separator plugin for the Xfce panel whose length you can configure.

The stock Xfce separator is either 8 px wide or expands to fill all the
free space. This one can also be:

- **Fixed length**: always exactly *N* px, e.g. 30 px.
- **Fill free space within limits**: grows into the panel's free space,
  with a **minimum** and an optional **maximum** length.

It draws like the stock separator: transparent (the default), a line,
a handle or dots.

> **⚠ Early development stage.** Only tested on a single
> machine/configuration (Ubuntu 26.04, Xfce 4.20).

## Installation

- There is a [.deb package](https://github.com/rod-farias/xfce4-spacer/releases)
  for Xfce 4.20 on Ubuntu 26.04. Download the latest release and install it
  with:

  ```bash
  sudo apt install ./xfce4-spacer-plugin_<version>_amd64.deb
  ```

- For other distributions, build it from source (see below).

### After installing

Restart the panel:

```bash
xfce4-panel -r
```

Then right-click the panel → **Panel** → **Add New Items…** and add
**Spacer**. Right-click it → **Properties** to set its style and length.

## Screenshots

The spacer sits between the status icons and the clock, with the
transparent style.

- Fixed length of 30 px

![Fixed length of 30 px](docs/images/xfce4-spacer-fixed-30px.png)

- Fixed length of 240 px

![Fixed length of 240 px](docs/images/xfce4-spacer-fixed-240px.png)

- Filling the free space, with no maximum

![Filling the free space](docs/images/xfce4-spacer-fill.png)

- Filling the free space, up to a maximum of 300 px

![Filling the free space up to 300 px](docs/images/xfce4-spacer-fill-max-300px.png)

## How the limits behave

- **Fill free space** with no maximum works like the stock separator's
  "Expand" option: the free space is shared between all expanding items.
- With a maximum, the spacer takes that maximum whenever the panel has
  room, and shrinks toward the minimum when the panel is full. It never
  grows past the maximum: any space left over stays at the end of the
  panel, or goes to other expanding items.
- On a vertical panel, "length" is the height.

The bounded mode requires the plugin to run inside the panel process
(`X-XFCE-Internal=TRUE` in `spacer.desktop`). Run out of process, it
would never shrink.

## Building from source

Dependencies (Debian/Ubuntu package names): `build-essential`, `autoconf`,
`automake`, `libtool`, `pkgconf`, `libgtk-3-dev`, `libxfce4panel-2.0-dev`,
`libxfce4ui-2-dev`.

```bash
./autogen.sh
./configure --prefix=/usr --libdir=/usr/lib/x86_64-linux-gnu
make
sudo make install
xfce4-panel -r
```

`--libdir` must be the directory where your distribution keeps
xfce4-panel's own plugins (`/usr/lib/x86_64-linux-gnu` on Debian/Ubuntu
amd64); the panel does not look anywhere else.

To build the `.deb` instead (also needs `debhelper` and `xfce4-dev-tools`):

```bash
dpkg-buildpackage -us -uc -b
```

## License

GPL-2.0-or-later; see [COPYING](COPYING). The drawing code is adapted
from the separator plugin in
[xfce4-panel](https://gitlab.xfce.org/xfce/xfce4-panel).
