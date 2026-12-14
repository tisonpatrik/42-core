<?php
// Does what the WordPress installation page would do, then adds the second user.
// Runs on every start and creates only what is missing, so an interrupted first
// start is completed by the next one.

define('WP_INSTALLING', true);

// WordPress would e-mail the administrator here, but there is no mail server.
function wp_new_blog_notification() {}

require '/var/www/html/wp-load.php';
require_once ABSPATH . 'wp-admin/includes/upgrade.php';

// Lines WP_ADMIN_PASSWORD=... and WP_USER_PASSWORD=...
$passwords = parse_ini_file('/run/secrets/credentials', false, INI_SCANNER_RAW);

if (!is_blog_installed()) {
	wp_install(
		getenv('WP_TITLE'),
		getenv('WP_ADMIN_USER'),
		getenv('WP_ADMIN_EMAIL'),
		true,
		'',
		$passwords['WP_ADMIN_PASSWORD']
	);

	// Addresses like /hello-world/. WordPress turns them on only after it reaches
	// its own site, and NGINX is not running yet. Without them every address that
	// does not exist would show the home page instead of "404 not found".
	$wp_rewrite->set_permalink_structure('/%postname%/');
	$wp_rewrite->flush_rules(false);

	echo "WordPress installed.\n";
}

if (!username_exists(getenv('WP_USER'))) {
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
	echo "Second user created.\n";
}
