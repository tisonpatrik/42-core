#!/bin/sh
set -eu

# First start: the volume is empty, fill it. wp-config.php goes last, so an
# interrupted copy is started again next time.
if [ ! -f wp-config.php ]; then
	cp -R /usr/src/wordpress/. .
	chown -R www-data:www-data .
	cp /usr/src/wp-config.php .
fi

su-exec www-data php85 /usr/src/install.php

# exec: php-fpm replaces this shell and becomes PID 1; -F keeps it in foreground.
exec php-fpm85 -F
