FROM charlessherk/cs4120-vm
USER root

# Add PPA and install g++-13
RUN apt-get update && \
    apt-get install -y software-properties-common && \
    add-apt-repository ppa:ubuntu-toolchain-r/test -y && \
    apt-get update && \
    apt-get install -y g++-13 && \
    rm -rf /var/lib/apt/lists/*