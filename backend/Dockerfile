FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
      build-essential \
      ca-certificates \
      cmake \
      git \
      libboost-dev \
      ninja-build && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN cmake -S . -B build -G Ninja && \
    cmake --build build --target orderbook_server

EXPOSE 8080

CMD ["./build/orderbook_server"]
