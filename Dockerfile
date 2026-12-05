# Application image for the SIS C++ CLI.
#
# Stages:
#   builder  compiles the release binary
#   runtime  small final image: only the shared libraries and the binary (default)

ARG UBUNTU_VERSION=24.04

# ---------- Stage 1: build ----------
FROM ubuntu:${UBUNTU_VERSION} AS builder

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      build-essential cmake pkg-config libpqxx-dev libpq-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /src
# Copy build files first so the dependency layer above stays cached.
COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSIS_BUILD_TESTS=OFF \
 && cmake --build build -j"$(nproc)" \
 && strip build/sis

# ---------- Stage 2: runtime ----------
FROM ubuntu:${UBUNTU_VERSION} AS runtime

LABEL org.opencontainers.image.title="sis-project-app" \
      org.opencontainers.image.description="Student Information System CLI (C++ / libpqxx / PostgreSQL)" \
      org.opencontainers.image.licenses="MIT"

ARG DEBIAN_FRONTEND=noninteractive
# Only the runtime library (libpq5 comes with it); no compiler in the final image.
RUN apt-get update \
 && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
 && rm -rf /var/lib/apt/lists/*

# Unprivileged user; the log directory must exist so a named volume mounted
# there inherits this ownership.
RUN useradd --system --uid 10001 --no-create-home --shell /usr/sbin/nologin sis \
 && mkdir -p /var/log/sis \
 && chown sis:sis /var/log/sis

COPY --from=builder /src/build/sis /usr/local/bin/sis

USER sis
WORKDIR /tmp
ENV SIS_LOG_FILE=/var/log/sis/sis.log

ENTRYPOINT ["sis"]
CMD ["help"]
