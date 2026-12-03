FROM debian:forky AS BUILDER

ARG BUILD_THREADS=1

RUN apt update &&  \
    apt upgrade -y &&  \
    apt install -y  \
    python3  \
    python3-venv  \
    cmake  \
    ninja-build  \
    build-essential \
    git

WORKDIR /server/

RUN python3 -m venv .venv
RUN .venv/bin/pip install conan

COPY docker/conan-profile /root/.conan2/profiles/default
COPY docker/CMakeLists.txt CMakeLists.txt
COPY conanfile.txt .

RUN .venv/bin/conan install --build=missing

COPY include/ ./include/
COPY src/ ./src/
COPY directory.html .

WORKDIR /server/build/

RUN cmake .. -DCMAKE_TOOLCHAIN_FILE="Release/generators/conan_toolchain.cmake" -DCMAKE_BUILD_TYPE="release"
RUN cmake --build . -j${BUILD_THREADS}

FROM gcr.io/distroless/base-debian13 AS RUNNER

COPY --from=BUILDER /server/build/http-server /
COPY docker/placeholder.html /opt/index.html

CMD ["/http-server", "/opt/"]
