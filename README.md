# SceneGraph as FUSE Filesystem

*A virtual filesystem that exposes a live scenegraph as directories and files, allowing you to inspect, edit, and manipulate a scene using standard Unix tools like `ls`, `cat`, `echo`, and `mkdir`.*

## Overview

**SceneGraph as FUSE Filesystem** is an experimental project that mounts a scenegraph as a virtual filesystem using **FUSE**.
Once mounted, nodes in the scene become directories, and their properties become editable files.
You can interact with the scene **directly from the shell**, making it easy to:

* Inspect node properties (`cat`)
* Edit attributes (`echo`)
* Create new nodes (`mkdir`)
* Explore the scene with `ls` and `find`
* Integrate with scripts, pipelines, or dev tools

This project currently includes a minimal proof-of-concept implemented in C++.
It uses an in-memory mock scenegraph, but is designed to be extended to **VulkanSceneGraph**, **Blender**, **USD**, **game engines**, or any live scene representation.

## Features (PoC)

* Expose a `/nodes/` directory with one folder per node
* Every node exposes simple attributes as files (`name`, `type`, etc.)
* Nodes can be modified with `echo`
* Create new nodes using `mkdir /nodes/<id>`
* Fully interactive read/write via standard Unix tools
* macOS support via macFUSE
* C++17 and FUSE API (compatible with Linux with minimal changes)

Upcoming ideas:

* Transform files (e.g., `transform` → 4×4 matrix or JSON)
* Live VulkanSceneGraph integration
* Child graph structure (`children`)
* Instancing via symlinks
* Scenes as transactions (atomic updates)
* GPU asset files (`mesh`, `material`, `texture`)
* Watchers (`inotify` equivalent)
* GUI event back-propagation (select node in viewer → updates filesystem)

## Example

Once mounted:

```bash
$ ls /tmp/vsgmnt
nodes

$ ls /tmp/vsgmnt/nodes
root  cube

$ ls /tmp/vsgmnt/nodes/cube
name  type

$ cat /tmp/vsgmnt/nodes/cube/type
mesh

# Modify node attribute
$ echo "MegaCube" > /tmp/vsgmnt/nodes/cube/name
$ cat /tmp/vsgmnt/nodes/cube/name
MegaCube

# Create a new node
$ mkdir /tmp/vsgmnt/nodes/teapot
$ ls /tmp/vsgmnt/nodes
root  cube  teapot
```

## Requirements

### macOS

* **macFUSE**
  [https://osxfuse.github.io](https://osxfuse.github.io)

* Xcode or CLang toolchain

* C++17 compatible compiler

### Linux (optional)

* libfuse
* g++ or clang++

## Building

Clone the repo:

```bash
git clone https://github.com/pjorquera/scenegraph-fs.git
cd scenegraph-fs
```

Compile:

```bash
clang++ -std=c++17 vsg_fs.cpp -o vsgfs \
  -I/usr/local/include/osxfuse \
  -L/usr/local/lib -losxfuse
```

> Include and library paths may vary depending on your macFUSE installation.
> Adjust as needed, or use `pkg-config --cflags --libs fuse` if available.

## Running

Create a mountpoint:

```bash
mkdir /tmp/vsgmnt
```

Run the filesystem (requires FUSE permissions):

```bash
sudo ./vsgfs /tmp/vsgmnt
```

In another terminal:

```bash
ls /tmp/vsgmnt
```

To unmount:

```bash
sudo umount /tmp/vsgmnt
# or
diskutil unmount /tmp/vsgmnt
```

## Why expose a scenegraph as a filesystem?

Because Unix tools are **fast, expressive, scriptable**, and deeply familiar.

This approach lets you:

* Explore the scene with `ls`, `grep`, `find`
* Pipe scene queries into tools
* Integrate with shell automation, Makefiles, build tools
* Use standard text editing tools (`sed`, `awk`, `nano`, etc.)
* Perform batch edits simply (`for f in nodes/*/name; do ...`)
* Attach external tools like `watch`, GUI browsers, or IDEs
* Diff scene states using standard VCS tools

## Contributions

PRs, issues, and feature ideas are welcome!
This project is experimental and exploratory — feel free to hack on it.

## License

```
MIT License

Copyright (c) 2025 Pedro Jorquera

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

