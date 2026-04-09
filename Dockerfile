ARG PLATFORM=linux/amd64
FROM --platform=$PLATFORM sileiren/cs4120-env-x86:v3

USER root

RUN apt-get update && apt-get install -y \
      gcc-14 g++-14 ccache ninja-build \
    && update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-14 100 \
         --slave /usr/bin/g++ g++ /usr/bin/g++-14 \
         --slave /usr/bin/gcov gcov /usr/bin/gcov-14 \
    && rm -rf /var/lib/apt/lists/*