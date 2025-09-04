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

Install them with
```bash
sudo apt install libgit2-dev libuv-dev
```
and then build the project:

#### clone repository
```bash
git clone https://gitlab.com/matf-bg-ac-rs/course-rs/projects-2024-2025/GitMosaic.git
cd GitMosaic
```
#### build project
```bash
mkdir build
cd build
cmake ..
cmake --build .
```
#### install project
```bash
sudo cmake --install .
```
### DEMO
https://youtu.be/QQQs_bON4Dc?si=RGFaEE0cidJQRdO0

### Team members
- <a href="https://gitlab.com/gloopsies">Petar Radojević 156/2021</a>
- <a href="https://gitlab.com/djurdja_m94">Đurđa Milošević 84/2021</a>
- <a href="https://gitlab.com/nikolinasobic">Nikolina Šobić 93/2021</a>
- <a href="https://gitlab.com/teodoraivanovic">Teodora Ivanović 90/2021</a>
- <a href="https://gitlab.com/tijanatoskovic">Tijana Tošković 102/2021</a>
- <a href="https://gitlab.com/mishukami">Milica Šuka 293/2021</a>