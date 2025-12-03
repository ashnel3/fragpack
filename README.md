# fragpack

> Attributions:
> - claude.ai wrote most of the shaders (except [wave.glsl](./shader/wave.glsl)).
> - claude.ai helped with process forking.

> Note: Currently requires mingw for windows builds.

> Note: I was using more cpp features before I noticed raylib's helpers (`iostream, fstream, ifstream`). Feel free to ask me for git logs.

I use webgl shaders for my personal website. 

Most browsers have supported webgl **(opengl-1.0)** for years, but some devices aren't ready. Low-end phones can stuggle to render simple shaders, and it would be benificial to prerender video for these devices.

I've been wanting to write this tool for a while, but was scared off by emascripten.

Sorry it's a bit complex.

## Usage:
```
FragPack fragment shader viewer
Usage:
  FragPack [OPTION...]

      --frag arg    fragment shader path (default: "")
      --vert arg    fragment shader path (default: "")
  -H, --height arg  window height (default: 480)
  -W, --width arg   window width (default: 640)
  -l, --length arg  video length (default: 5.0)
      --loop        video enable looping
      --fps arg     window target frame-rate (default: 30.0)
  -h, --help        display this message
  -v, --version     display the version
```

### Features:
- pretty gui
- ffmpeg video rendering
- hot-reloading
- custom vertex & fragment shaders

### Road-Map:
- [ ] emascripten wasm port *(see: [fragpack-web.cc](./src/fragpack-web.cc))*
- [ ] misc resource loading `--sample2d noise_texture.png`
```
uniform sampler2D noise_texture;
```

## Building:

Requires:
- [raylib](https://www.raylib.com)
- [vcpkg](https://vcpkg.io) *(optional)*

I personally prefer to use vcpkg for package management.
```bash
$ cmake --preset vcpkg

$ cmake --build {build_folder}
```
