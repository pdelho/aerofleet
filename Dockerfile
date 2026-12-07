# syntax=docker/dockerfile:1

# ---------- Stage 1: build + test ----------------------------------------------------
FROM ubuntu:24.04 AS build
RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential cmake git ca-certificates \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DAEROFLEET_BUILD_TESTS=ON \
 && cmake --build build --parallel \
 && ctest --test-dir build --output-on-failure   # the image is only produced if tests pass

# ---------- Stage 2: small runtime image -------------------------------------------------
FROM ubuntu:24.04 AS runtime
RUN useradd --system --create-home --uid 10001 aerofleet
WORKDIR /app
COPY --from=build /src/build/aerofleet_app /app/aerofleet_app
COPY config ./config
COPY data ./data
RUN mkdir -p logs && chown -R aerofleet:aerofleet /app
USER aerofleet

# Configuration through environment variables (see Config: log.level -> AEROFLEET_LOG_LEVEL).
# 0.0.0.0 is required so the port is reachable from OUTSIDE the container.
ENV AEROFLEET_SERVER_HOST=0.0.0.0 \
    AEROFLEET_SERVER_PORT=8080 \
    AEROFLEET_LOG_LEVEL=info

EXPOSE 8080
HEALTHCHECK --interval=30s --timeout=3s --start-period=5s --retries=3 \
  CMD ["bash", "-c", "exec 3<>/dev/tcp/127.0.0.1/8080"]

ENTRYPOINT ["/app/aerofleet_app"]
CMD ["--serve"]
