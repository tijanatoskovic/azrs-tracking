FROM alpine:latest

RUN apk add ninja cmake g++ qt6-qttools-dev libuv-dev libgit2-dev

RUN mkdir /src /build

COPY i18n /src/i18n
COPY resources /src/resources
COPY src /src/src
COPY CMakeLists.txt /src

RUN cmake -G "Ninja" -S /src -B /build
RUN cmake --build /build
