FROM alpine:3.24

ARG WP_VERSION=7.2
ARG WP_SHA1=c637150bf7f49be7027514ba96cc3ff5389caf40

RUN apk add --no-cache su-exec php85 php85-fpm php85-ctype php85-curl \
		php85-dom php85-exif php85-fileinfo php85-gd php85-iconv php85-intl \
		php85-mbstring php85-mysqli php85-openssl php85-session php85-simplexml \
		php85-tokenizer php85-xml php85-xmlreader php85-xmlwriter php85-zip \
	&& adduser -S -D -H -u 82 -G www-data www-data

# WordPress sources wait in the image; the entrypoint copies them to the volume.
RUN wget -qO /tmp/wp.tar.gz "https://wordpress.org/wordpress-$WP_VERSION.tar.gz" \
	&& echo "$WP_SHA1  /tmp/wp.tar.gz" | sha1sum -c - \
	&& mkdir -p /usr/src /var/www/html \
	&& tar -xzf /tmp/wp.tar.gz -C /usr/src \
	&& rm /tmp/wp.tar.gz

COPY conf/www.conf /etc/php85/php-fpm.d/www.conf
COPY conf/php.ini /etc/php85/conf.d/99-inception.ini
COPY conf/wp-config.php /usr/src/wp-config.php
COPY tools/install.php /usr/src/install.php
COPY tools/entrypoint.sh /entrypoint.sh

WORKDIR /var/www/html

EXPOSE 9000

ENTRYPOINT ["/entrypoint.sh"]
