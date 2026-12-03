FROM alpine AS BUILDER

ARG BUILD_THREADS=1

RUN apk add --no-cache \
    python3 \
    cmake \
    ninja \
    build-base \
    linux-headers \
    git

WORKDIR /server/

RUN python3 -m venv .venv
RUN .venv/bin/pip install conan

COPY docker/conan-profile /root/.conan2/profiles/default
COPY docker/CMakeLists.txt CMakeLists.txt
COPY conanfile.txt .

# the prebuilt b2 from Conan Center is linked against glibc and cannot run on musl
RUN .venv/bin/conan install --build=missing --build="b2/*"

COPY include/ ./include/
COPY src/ ./src/
COPY directory.html .

WORKDIR /server/build/

RUN cmake .. -DCMAKE_TOOLCHAIN_FILE="Release/generators/conan_toolchain.cmake" -DCMAKE_BUILD_TYPE="release"
RUN cmake --build . -j${BUILD_THREADS}

FROM alpine AS RUNNER

COPY --from=BUILDER /server/build/http-server /
COPY docker/placeholder.html /opt/index.html

CMD ["/http-server", "/opt/"]
