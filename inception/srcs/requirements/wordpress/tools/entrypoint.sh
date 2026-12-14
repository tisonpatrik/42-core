#!/bin/sh
set -eu

# First start: the volume is empty, fill it. wp-config.php goes last, so an
# interrupted copy is started again next time.
if [ ! -f wp-config.php ]; then
	cp -R /usr/src/wordpress/. .
	chown -R www-data:www-data .
fi
cp /usr/src/wp-config.php .

su-exec www-data php85 /usr/src/install.php

# Bonus: must never stop the site from starting, so a failure is only reported.
su-exec www-data php85 /usr/src/enable-redis.php || echo "Redis cache is not enabled." >&2

# exec: php-fpm replaces this shell and becomes PID 1; -F keeps it in foreground.
exec php-fpm85 -F
