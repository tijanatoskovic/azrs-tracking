FROM localhost/git_mosaic/build AS build
FROM alpine:latest AS runtime

RUN apk add font-noto qt6-qtwayland libuv libgit2

RUN mkdir /app
COPY --from=build /build/src/GitMosaic /app

CMD ["/app/GitMosaic"]
