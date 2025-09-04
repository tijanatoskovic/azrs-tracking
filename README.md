# GitMosaic

**GitMosaic** is an application for visualization and interactive work with Git.

<p align="center">
  <img src="docs/git1.jpg" alt="Dark theme" width="45%">
  <img src="docs/git2.jpg" alt="Pink theme" width="45%">
</p>

## Setup and Build Instructions

Follow these steps to set up and build the project:

### Install Prerequisites

Make sure you have the following installed on your system:

- Required libraries:
    - `libgit2`
    - `libuv`
    - `qt6`

You can install them in different ways:
```sh
# Ubuntu
$ sudo apt install libgit2-dev libuv-dev

# Fedora
$ sudo dnf install libgit2-devel libuv-devel

# Conan
$ ./scripts/setup_conan.sh
```

### Clone repository
```sh
$ git clone https://gitlab.com/matf-bg-ac-rs/course-rs/projects-2024-2025/GitMosaic.git
$ cd GitMosaic
```

### Build the project
```sh
$ mkdir build
$ cmake . -Bbuild
$ cmake --build build
```

### Run the project
```sh
$ ./build/src/GitMosaic
```

### Install
```sh
$ sudo cmake --install build
```

## Alternative ways of running the app

### Using a Docker or Podman container
```sh
$ ENGINE=docker ./scripts/create_container.sh
$ docker run git_mosaic
```
or
```sh
$ ./scripts/create_container.sh
$ podman run git_mosaic
```

## DEMO
https://youtu.be/QQQs_bON4Dc?si=RGFaEE0cidJQRdO0

## Team members
- [Petar Radojević 156/2021](https://gitlab.com/gloopsies)
- [Đurđa Milošević 84/2021](https://gitlab.com/djurdja_m94)
- [Nikolina Šobić 93/2021](https://gitlab.com/nikolinasobic)
- [Teodora Ivanović 90/2021](https://gitlab.com/teodoraivanovic)
- [Tijana Tošković 102/2021](https://gitlab.com/tijanatoskovic)
- [Milica Šuka 293/2021](https://gitlab.com/mishukami)