# http-server

A small static file server written in C++26. It uses Boost.Asio coroutines.

It serves the current directory by default, or a path you give it. This is a learning project, not a production server.

## Features

- Serves files with the correct `Content-Type`
- Directory browser with an HTML listing
- Gzip compression for text-like files (when the client sends `Accept-Encoding: gzip`)
- Async I/O with C++ coroutines
- Listens on IPv4 and IPv6

## Requirements

- A C++26 compiler with `#embed` support (GCC 15+ or Clang 19+)
- CMake 4.0+
- [Conan 2](https://conan.io/)

Dependencies:

- Boost 1.91.0, CLI11 and zlib, installed by Conan
- [MimeTypes](https://github.com/lasselukkari/MimeTypes), fetched by CMake

## Build

```sh
conan install . --build=missing
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE="Release/generators/conan_toolchain.cmake" -DCMAKE_BUILD_TYPE="release"
cmake --build .
```

The binary is at `build/http-server`.

### macOS

On macOS, Boost must be built without Boost.Cobalt. Add this to your Conan profile:

```ini
[options]
boost/*:without_cobalt=True
```

Or pass it on the command line:

```sh
conan install . --build=missing -o "boost/*:without_cobalt=True"
```

## Usage

```sh
http-server [OPTIONS] [path]
```

| Argument       | Default           | Meaning                |
|----------------|-------------------|------------------------|
| `path`         | current directory | Directory to serve     |
| `-p`, `--port` | `8080`            | Port to listen on      |
| `-h`, `--help` |                   | Print help and exit    |

Examples:

```sh
# serve the current directory on port 8080
http-server

# serve another directory on port 3000
http-server -p 3000 /path/to/files
```

Then open <http://localhost:8080> (or the port you chose).

## Docker

The examples use `podman`. They work the same with `docker`.

Build the image:

```sh
podman build -t http-server .

# use more threads for a faster build
podman build -t http-server --build-arg BUILD_THREADS=8 .
```

The container serves `/opt` on port `8080`. Mount your files there:

```sh
podman run -d --name http-server -p 8080:8080 -v /path/to/files:/opt:ro http-server
```

To use another port, change the host side of `-p`, for example `-p 3000:8080`.

### SELinux

On hosts with SELinux (Fedora, RHEL), the container cannot read the mount by default. Add `Z` to the mount so it gets relabeled:

```sh
podman run -d --name http-server -p 8080:8080 -v /path/to/files:/opt:ro,Z http-server
```

Notes:

- With rootless podman, the directory must be owned by your user. Otherwise the relabel fails.
- Do not use `Z` on your home directory itself. Use a subdirectory like `~/www`.
- If you cannot relabel the directory, use `--security-opt label=disable` instead of `Z`.

## Configuration

Other settings are compile-time constants in `include/http_server.hpp`:

| Constant               | Default | Meaning                               |
|------------------------|---------|---------------------------------------|
| `DEFAULT_SERVER_PORT`  | `8080`  | Port used when `--port` is not given  |
| `BUFFER_SIZE`          | `4096`  | Read/write buffer size in bytes       |
| `MIN_COMPRESSION_SIZE` | `1024`  | Smaller responses are not compressed  |

## Project structure

```
include/            headers
src/                sources
  compression/      compressor interface and gzip implementation
  models/           HTTP request and response types
directory.html      template for the directory listing (embedded at compile time)
```

## License

[MIT](LICENSE)
