FROM alpine:3.24

RUN apk add --no-cache redis

COPY conf/redis.conf /etc/redis.conf

USER redis

EXPOSE 6379

ENTRYPOINT ["redis-server", "/etc/redis.conf"]
