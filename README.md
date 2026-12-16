# vdd

A lightweight and portable graphics library with support for both desktop and embedded systems

Inspired a lot from Cairo and Skia

- **Small footprint**: plain C, no heavyweight dependencies
- **Portable**: the same drawing API on desktop and on embedded targets, anyone can write a backend by implementing a few functions and OPs
- **Flat, struct-driven API**: every draw call is an operation described by a plain struct

## Concepts

### Surface
A `surface` is the drawable target you draw into, it can be anywhere, controlled by a `backend` which could be OpenGL, a framebuffer, or anything custom

### Backend
A `backend` handles the rendering passed via it's callbacks, it's meant to render the OPs on a system (i.e. the OpenGL backend)

### Operations
Instructions are expressed as a `VDD_Op`, with a void* argument that is supposed to be the argument struct of the op you used
They are pushed to the list as `VDD_PushOp` and drawn upon `VDD_CommitSurface`, which removes unnecessary frame draws (inspired from Skia)
`VDD_DirectOp` executes an operation on a surface immediately rather than stacking, not recommended though

## Building

```sh
make -j$(nproc)
# make tests/glfw/glfw for the glfw test, etc..
```

## Installing

```sh
sudo make install
# it really is that simple aint it
```

## Contributing

Issues and pull requests are welcome

## License
Lesser GPL v2.1

## What does the name mean?
Video Direct Draw, though it's also a pun at the electronics term for the positive rail of an MCU