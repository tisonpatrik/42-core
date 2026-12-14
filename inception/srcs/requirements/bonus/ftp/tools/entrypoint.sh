#!/bin/sh
set -eu

# Same uid as www-data in the wordpress container (82), so that WordPress can
# read and change the uploaded files.
if ! id "$FTP_USER" >/dev/null 2>&1; then
	adduser -D -H -u 82 -G www-data -h /var/www/html -s /sbin/nologin "$FTP_USER"
fi
echo "$FTP_USER:$(cat /run/secrets/ftp_password)" | chpasswd 2>/dev/null

exec vsftpd /etc/vsftpd/vsftpd.conf
