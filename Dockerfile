# Application image for the SIS C++ CLI.
# Skeleton: the build steps are completed once the C++ sources exist.

# ---------- Stage 1: build ----------
FROM ubuntu:24.04 AS builder

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      build-essential cmake libpqxx-dev libpq-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /src
# TODO(#10): copy CMakeLists.txt, include/, src/ and build the binary.

# ---------- Stage 2: runtime ----------
FROM ubuntu:24.04 AS runtime

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# Run as an unprivileged user.
RUN useradd --system --create-home --uid 10001 sis
USER sis
WORKDIR /home/sis

# TODO(#10): copy the binary from the builder stage and set the entrypoint.
CMD ["echo", "SIS image skeleton - application not built yet"]
