FROM alpine:3.24

RUN apk add --no-cache goaccess su-exec \
	&& adduser -S -D -H goaccess

COPY tools/entrypoint.sh /entrypoint.sh

WORKDIR /srv/stats

EXPOSE 7890

ENTRYPOINT ["/entrypoint.sh"]
