# fragpack

> Attributions:
> - claude.ai wrote most of the shaders (except [wave.glsl](./shader/wave.glsl)).
> - claude.ai helped with process spawning.

> Note: I was using more cpp features before I noticed raylib's helpers (`iostream, fstream, ifstream`). 
> 
> Feel free to ask me for git logs.

> Warning: Currently requires mingw for windows builds!

<p align="center">
	<img src="./src/assets/screenshot.webp" />
<p>

<p align="center">
	<b>OpenGL-v1.0 shader viewing / rendering.</b>
<p>

I use webgl shaders for my personal website. 

Most browsers have supported webgl **(opengl-1.0)** for years, but some devices aren't quite ready.  Low-end phones can struggle to render simple shaders, and it could be beneficial to pre-render video for these devices.

Sorry it's a bit complex, it's made to be easily portable in the future. I've been wanting to write this tool for a while, but was scared off by emascripten. 

\- Ash

## Usage:
```
fragpack: glsl-1.0 shader viewer
Usage:
  fragpack [OPTION...]

      --frag arg    fragment shader path (default: "")
      --vert arg    vertex shader path (default: "")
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
```glsl
uniform sampler2D noise_texture;
```

## Building:

Requires:
- [cxxopts](https://github.com/jarro2783/cxxopts)
- [raylib](https://www.raylib.com)
- [mingw](https://www.mingw-w64.org) / [msys2](https://www.msys2.org) *(Windows only)*
- cmake & [vcpkg](https://vcpkg.io)
- vim

```bash
$ cmake --preset vcpkg-{os_name}

$ cmake --build {build_folder}
```
