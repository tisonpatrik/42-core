<?php
// Does what the WordPress installation page would do, then adds the second user.
// Runs on every start and does nothing when the site is already installed.

define('WP_INSTALLING', true);

// WordPress would e-mail the administrator here, but there is no mail server.
function wp_new_blog_notification() {}

require '/var/www/html/wp-load.php';
require_once ABSPATH . 'wp-admin/includes/upgrade.php';

if (is_blog_installed()) {
	exit(0);
}

// Lines WP_ADMIN_PASSWORD=... and WP_USER_PASSWORD=...
$passwords = parse_ini_file('/run/secrets/credentials', false, INI_SCANNER_RAW);

wp_install(
	getenv('WP_TITLE'),
	getenv('WP_ADMIN_USER'),
	getenv('WP_ADMIN_EMAIL'),
	true,
	'',
	$passwords['WP_ADMIN_PASSWORD']
);

$user = wp_insert_user([
	'user_login' => getenv('WP_USER'),
	'user_email' => getenv('WP_USER_EMAIL'),
	'user_pass' => $passwords['WP_USER_PASSWORD'],
	'role' => 'editor',
]);
if (is_wp_error($user)) {
	fwrite(STDERR, 'Second user: ' . $user->get_error_message() . "\n");
	exit(1);
}

echo "WordPress installed.\n";
