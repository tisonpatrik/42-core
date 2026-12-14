<?php
// No values are stored here: settings come from the environment (srcs/.env)
// and the password from a Docker secret.
define('DB_NAME', getenv('MYSQL_DATABASE'));
define('DB_USER', getenv('MYSQL_USER'));
define('DB_PASSWORD', trim(file_get_contents('/run/secrets/db_password')));
define('DB_HOST', getenv('MYSQL_HOST'));
define('DB_CHARSET', 'utf8mb4');
define('DB_COLLATE', '');

define('WP_HOME', 'https://' . getenv('DOMAIN_NAME'));
define('WP_SITEURL', WP_HOME);

// The AUTH_KEY/SALT constants are left out on purpose: WordPress then generates
// random ones itself and keeps them in the database.

$table_prefix = 'wp_';

define('WP_DEBUG', false);

if (!defined('ABSPATH')) {
	define('ABSPATH', __DIR__ . '/');
}
require_once ABSPATH . 'wp-settings.php';
