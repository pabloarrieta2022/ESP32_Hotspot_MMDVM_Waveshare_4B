FROM node:22-bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ git ca-certificates libcodec2-dev && rm -rf /var/lib/apt/lists/*
# Separate codec project, retrieved by the operator's Docker build. Specify a reviewed commit if desired.
ARG IMBE_REF=master
RUN git clone https://github.com/nostar/imbe_vocoder.git /tmp/imbe && cd /tmp/imbe && git checkout "$IMBE_REF" && git rev-parse HEAD > /tmp/imbe-version
WORKDIR /build
COPY codec_helper.cpp .
RUN g++ -O2 -std=c++17 -DWITH_IMBE -I/tmp/imbe codec_helper.cpp /tmp/imbe/*.cc -lcodec2 -o codec_helper
FROM node:22-bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends libcodec2-1.0 ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /build/codec_helper /app/codec_helper
COPY --from=build /tmp/imbe-version /app/imbe-version
COPY relay.cjs test-codec.cjs /app/
USER node
CMD ["node","/app/relay.cjs"]
