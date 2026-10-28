# Stage 1: Build C++17 binary
FROM ubuntu:22.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

RUN cmake -B build -S . -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --config Release -j$(nproc)

# Stage 2: Minimal runtime container
FROM ubuntu:22.04 AS runner

WORKDIR /app

# Copy binary and web assets
COPY --from=builder /app/build/civicfix /app/civicfix
COPY --from=builder /app/public /app/public
COPY --from=builder /app/data /app/data
COPY --from=builder /app/config.json /app/config.json
RUN mkdir -p /app/uploads

ENV PORT=8080
EXPOSE 8080

CMD ["/app/civicfix"]
