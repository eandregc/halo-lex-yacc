# ---------- compilacion ----------
FROM alpine:3.20 AS builder
RUN apk add --no-cache build-base flex bison
WORKDIR /build
COPY Makefile ./
COPY src ./src
RUN make LDFLAGS=-static
COPY ejemplos ./ejemplos
COPY tests ./tests
RUN make test LDFLAGS=-static

# ---------- ejecucion ----------
FROM alpine:3.20
RUN adduser -D -u 1000 spartan
WORKDIR /app
COPY --from=builder /build/spartan /usr/local/bin/spartan
COPY ejemplos ./ejemplos
USER spartan
ENTRYPOINT ["spartan"]
CMD ["ejemplos/slayer.halo"]
