FROM ubuntu:14.04

# Update package lists and install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    autoconf \
    automake \
    autotools-dev \
    git \
    wget \
    curl \
    flex \
    bison \
    gnat \
    libncurses5-dev \
    m4 \
    zlib1g-dev \
    python \
    python-dev \
    iasl \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /workspace

# Set environment variables
ENV DEBIAN_FRONTEND=noninteractive
ENV LC_ALL=C

# Create a non-root user for building
RUN useradd -m -s /bin/bash builder
USER builder
WORKDIR /home/builder