FROM alpine:3.24

ARG ADMINER_VERSION=6.3.2
ARG ADMINER_SHA256=38da38c5f5ecd44416c94a254f2120f89e97fec35510992fe69b13ee7e640ba9

RUN apk add --no-cache php85 php85-fpm php85-mbstring php85-mysqli php85-session

# Adminer is a single PHP file.
RUN mkdir /srv/adminer \
	&& wget -qO /srv/adminer/index.php "https://github.com/vrana/adminer/releases/download/v$ADMINER_VERSION/adminer-$ADMINER_VERSION-mysql-en.php" \
	&& echo "$ADMINER_SHA256  /srv/adminer/index.php" | sha256sum -c -

COPY conf/www.conf /etc/php85/php-fpm.d/www.conf

EXPOSE 9000

ENTRYPOINT ["php-fpm85", "-F"]
