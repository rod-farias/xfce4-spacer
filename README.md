# xfce4-spacer-plugin

A separator plugin for the Xfce panel whose length you can configure.

- **Fixed length**: always exactly *N* px (e.g. 30 px).
- **Fill free space**: grows into the panel's free space, like the stock
  separator's "Expand" option, but with a **minimum** and an optional
  **maximum** length.

It draws like the stock separator: transparent, a line, a handle or dots.

## How the limits behave

- *Fill free space* with no maximum works like the stock "Expand":
  the free space is shared between all expanding items.
- With a maximum, the spacer takes that maximum whenever the panel has
  room, and shrinks toward the minimum when the panel is full. It
  never takes more than the maximum: any space left over stays at the
  end of the panel, or goes to other expanding items.

The bounded mode requires the plugin to run inside the panel process
(`X-XFCE-Internal=TRUE` in `spacer.desktop`). Run out of process, it
would never shrink.

## Build

```bash
./autogen.sh
./configure --prefix=/usr --libdir=/usr/lib/x86_64-linux-gnu
make
sudo make install
xfce4-panel -r
```

Then right-click the panel → **Panel** → **Add New Items…** → **Spacer**.
