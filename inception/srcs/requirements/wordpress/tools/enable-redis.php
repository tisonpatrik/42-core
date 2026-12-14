<?php
// Bonus: activates the Redis cache plugin, unless it is active already.

// Constants, because WordPress overwrites global variables while it loads.
const PLUGIN = 'redis-cache/redis-cache.php';
const CACHE = '/var/www/html/wp-content/plugins/redis-cache/includes/object-cache.php';
const DROPIN = '/var/www/html/wp-content/object-cache.php';

require '/var/www/html/wp-load.php';
require_once ABSPATH . 'wp-admin/includes/plugin.php';

$error = activate_plugin(PLUGIN);
if (is_wp_error($error)) {
	fwrite(STDERR, $error->get_error_message() . "\n");
	exit(1);
}

// WordPress replaces its built-in object cache with this file when it exists.
if (!file_exists(DROPIN) && !copy(CACHE, DROPIN)) {
	exit(1);
}
